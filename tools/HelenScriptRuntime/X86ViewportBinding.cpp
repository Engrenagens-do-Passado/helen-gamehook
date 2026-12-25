#include "X86ViewportBinding.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <bit>
#include <set>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86ViewportBinding::X86ViewportBinding(const X86WindowObjectBinding& window, X86VtableBinding secondaryType,
    std::size_t secondaryOffset, std::uint32_t widthField, std::uint32_t heightField,
    std::uint32_t flagsField, std::uint32_t fullscreenMask, std::uint32_t childField, std::uint32_t busyField)
    : Window(window), SecondaryType(std::move(secondaryType)), SecondaryOffset(secondaryOffset), WidthField(widthField),
      HeightField(heightField), FlagsField(flagsField), FullscreenMask(fullscreenMask), ChildField(childField), BusyField(busyField) {
    if (SecondaryOffset % 4 != 0 || SecondaryOffset > Window.Layout.ByteSize || Window.Layout.ByteSize-SecondaryOffset < 4 ||
        !std::has_single_bit(FullscreenMask)) {
        throw std::invalid_argument("Viewport requires an aligned complete secondary header and one fullscreen bit");
    }
    std::set<std::uint32_t> fields;
    for (std::uint32_t field : {WidthField,HeightField,FlagsField,ChildField,BusyField}) {
        if (!fields.insert(field).second || Window.Layout.RequireField(field).Writable) {
            throw std::invalid_argument("Viewport observation roles require distinct read-only fields");
        }
    }
}
X86ViewportBinding X86ViewportBinding::Parse(const X86WindowObjectBinding& window, X86VtableBinding secondaryType, std::string_view json) {
    if (json.empty() || json.size() > 4096) { throw std::invalid_argument("Viewport role document exceeds bound"); }
    const auto root = JsonParser::Parse(json);
    if (!root) { throw std::invalid_argument("Viewport roles require valid JSON"); }
    LiveProfileReader::Object(*root,7);
    return X86ViewportBinding(window,std::move(secondaryType),
        static_cast<std::size_t>(LiveProfileReader::Integer(*root,"secondaryOffset",0,65532)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"widthField",0,63)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"heightField",0,63)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"flagsField",0,63)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"fullscreenMask",1,4294967295.0)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"childField",0,63)),
        static_cast<std::uint32_t>(LiveProfileReader::Integer(*root,"busyField",0,63)));
}
ViewportSnapshot X86ViewportBinding::Capture() const {
    auto object = Window.Capture();
    Window.RequireSubobject(object,SecondaryType,SecondaryOffset);
    const std::int32_t width = Window.Layout.Read(object.Bytes,WidthField);
    const std::int32_t height = Window.Layout.Read(object.Bytes,HeightField);
    if (width <= 0 || height <= 0 || Window.Layout.Read(object.Bytes,ChildField) != 0 || Window.Layout.Read(object.Bytes,BusyField) != 0) {
        throw std::runtime_error("Viewport requires positive dimensions and an idle top-level owner");
    }
    const std::uint32_t flags = std::bit_cast<std::uint32_t>(Window.Layout.Read(object.Bytes,FlagsField));
    return ViewportSnapshot(*this,std::move(object),static_cast<std::uint32_t>(width),static_cast<std::uint32_t>(height),
        (flags & FullscreenMask) != 0);
}
void X86ViewportBinding::RequireSameDisplay(const ViewportSnapshot& snapshot) const {
    if (&snapshot.Binding != this) { throw std::invalid_argument("Viewport snapshot belongs to another binding"); }
    Window.RequireIdentity(snapshot.Object);
    const auto current = Capture();
    if (current.Width != snapshot.Width || current.Height != snapshot.Height || current.Fullscreen != snapshot.Fullscreen) {
        throw std::runtime_error("Viewport display changed from its required baseline");
    }
    Window.RequireIdentity(snapshot.Object);
}
void X86ViewportBinding::RequireIdentity(const ViewportSnapshot& snapshot) const {
    if (&snapshot.Binding != this) { throw std::invalid_argument("Viewport snapshot belongs to another binding"); }
    Window.RequireIdentity(snapshot.Object);
    (void)Capture();
    Window.RequireIdentity(snapshot.Object);
}
}
