#include "X86WindowObjectBinding.h"
#include <bit>
#include <stdexcept>
#include <utility>

namespace helen::script {
X86WindowObjectBinding::X86WindowObjectBinding(X86SingleObjectBinding owner, X86VtableBinding type,
    Int32PayloadLayout layout, std::uint32_t windowField)
    : Owner(std::move(owner)), Type(std::move(type)), WindowField(windowField), Layout(std::move(layout)) {
    (void)Layout.RequireField(WindowField);
}
WindowObjectSnapshot X86WindowObjectBinding::Capture() const {
    void* const object = Owner.Capture();
    std::vector<std::byte> bytes = Type.Capture(object,Layout.ByteSize);
    const auto bits = std::bit_cast<std::uint32_t>(Layout.Read(bytes,WindowField));
    const auto window = NativeWindowIdentity::Capture(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(bits)));
    Owner.RequireSame(object);
    window.RequireCurrent();
    return WindowObjectSnapshot(*this,object,std::move(bytes),window);
}
void X86WindowObjectBinding::RequireIdentity(const WindowObjectSnapshot& snapshot) const {
    if (&snapshot.Binding != this) { throw std::invalid_argument("Window object snapshot belongs to another binding"); }
    const auto current = Capture();
    if (current.Object != snapshot.Object || current.Window.Window != snapshot.Window.Window) {
        throw std::runtime_error("Native window object identity changed from the required baseline");
    }
    snapshot.Window.RequireCurrent();
}
void X86WindowObjectBinding::RequireSubobject(const WindowObjectSnapshot& snapshot, const X86VtableBinding& type, std::size_t offset) const {
    if (&snapshot.Binding != this) { throw std::invalid_argument("Window object snapshot belongs to another binding"); }
    if (offset % 4 != 0 || offset > Layout.ByteSize || Layout.ByteSize-offset < sizeof(std::uint32_t)) {
        throw std::invalid_argument("Subobject vtable must fit inside the approved aligned object extent");
    }
    RequireIdentity(snapshot);
    type.Require(snapshot.Bytes.data()+offset);
    const auto current = Capture();
    if (current.Object != snapshot.Object || current.Window.Window != snapshot.Window.Window) {
        throw std::runtime_error("Native window object changed during subobject validation");
    }
    type.Require(current.Bytes.data()+offset);
    RequireIdentity(snapshot);
}
}
