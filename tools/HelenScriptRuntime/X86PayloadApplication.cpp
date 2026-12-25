#include "X86PayloadApplication.h"
#include <algorithm>
#include <stdexcept>

namespace helen::script {
X86PayloadApplication::X86PayloadApplication(const X86NoSavePayloadApply& nativeApply, const MainImagePayloadBinding& payload,
    const MainImagePayloadBinding& control, std::uint32_t controlField, const MainImagePayloadBinding& mirrors, std::uint64_t mirrorMask)
    : NativeApply(nativeApply), Payload(payload), Control(control), ControlField(controlField), Mirrors(mirrors), MirrorMask(mirrorMask) {
    if (Control.Layout.RequireField(ControlField).Writable || MirrorMask == 0) {
        throw std::invalid_argument("Payload application requires readonly control and declared mirror authority");
    }
    for (std::uint32_t field = 0; field < 64; ++field) {
        if ((MirrorMask & (std::uint64_t{1} << field)) != 0 && Mirrors.Layout.RequireField(field).Writable) {
            throw std::invalid_argument("Renderer mirror observations must be readonly");
        }
    }
}
void X86PayloadApplication::RequireControl() const {
    if (Control.Layout.Read(Control.Capture(),ControlField) != 0) { throw std::runtime_error("Settings owner is not under game control"); }
}
void X86PayloadApplication::RequirePayload(std::span<const std::byte> expected) const {
    if (expected.size() != Payload.Layout.ByteSize) { throw std::invalid_argument("Payload verification requires the complete expected extent"); }
    const auto current = Payload.Capture();
    if (!std::equal(current.begin(),current.end(),expected.begin(),expected.end())) {
        throw std::runtime_error("Complete native settings payload differs from the required state");
    }
}
void X86PayloadApplication::RequireReady(std::span<const std::byte> baseline, std::span<const std::byte> incoming) const {
    if (incoming.size() != Payload.Layout.ByteSize) { throw std::invalid_argument("Incoming payload and observed payload extents differ"); }
    RequireControl();
    RequirePayload(baseline);
    NativeApply.RequireReady(incoming);
    RequireControl();
}
void X86PayloadApplication::Apply(std::span<const std::byte> baseline, std::span<const std::byte> incoming) const {
    RequireReady(baseline,incoming);
    NativeApply.Apply(incoming);
}
void X86PayloadApplication::Verify(std::span<const std::byte> incoming, std::span<const double> values, std::uint64_t selectedMask) const {
    RequireControl();
    RequirePayload(incoming);
    Mirrors.Layout.RequireSelectedValues(Mirrors.Capture(),values,selectedMask & MirrorMask);
    RequireControl();
    RequirePayload(incoming);
}
}
