#include "LiveIniTarget.h"
#include <cmath>
#include <stdexcept>
#include <utility>

namespace helen::script {
LiveIniTarget::LiveIniTarget(helen::SessionIniOverlay& overlay, std::vector<IniNumericBinding> bindings, std::uint32_t allowedMask)
    : Overlay(overlay), Bindings(std::move(bindings)), AllowedMask(allowedMask) {
    if (Bindings.empty() || Bindings.size() > 31 || AllowedMask == 0 ||
        (AllowedMask >> Bindings.size()) != 0) {
        throw std::invalid_argument("Live INI target requires one to 31 fields and an approved nonempty mask");
    }
    for (std::size_t index = 0; index < Bindings.size(); ++index) {
        for (std::size_t previous = 0; previous < index; ++previous) {
            if (CompareStringOrdinal(Bindings[index].Section.c_str(), -1, Bindings[previous].Section.c_str(), -1, TRUE) == CSTR_EQUAL &&
                CompareStringOrdinal(Bindings[index].Key.c_str(), -1, Bindings[previous].Key.c_str(), -1, TRUE) == CSTR_EQUAL) {
                throw std::invalid_argument("Live INI target contains duplicate profile fields");
            }
        }
    }
}
std::uint32_t LiveIniTarget::ReadMask(double value, std::uint32_t allowed) {
    if (!std::isfinite(value) || std::trunc(value) != value || value < 0 || value > allowed) {
        throw std::invalid_argument("Live INI proposal mask is not an approved integral subset");
    }
    const auto mask = static_cast<std::uint32_t>(value);
    if ((mask & ~allowed) != 0) { throw std::invalid_argument("Live INI proposal expands native field authority"); }
    return mask;
}
void LiveIniTarget::Begin(const NativeEventPacket& request) {
    if (Pending) { throw std::logic_error("Live INI target already has a pending operation"); }
    if (request.Values().empty()) { throw std::invalid_argument("Live INI request requires a native field mask"); }
    (void)ReadMask(request.Values()[0], AllowedMask);
    Pending = std::make_unique<const LiveIniOperation>(request, Overlay.Capture());
}
std::optional<NativeEventPacket> LiveIniTarget::Apply(const NativeEventPacket& request, std::span<const double> values) {
    if (!Pending) { throw std::logic_error("Live INI target has no pending operation"); }
    const std::unique_ptr<const LiveIniOperation> pending = std::move(Pending);
    if (request.EventId != pending->Request.EventId || request.Ticket != pending->Request.Ticket ||
        request.Generation != pending->Request.Generation || values.size() != Bindings.size() + 1) {
        throw std::invalid_argument("Live INI proposal identity or shape does not match its native operation");
    }
    const std::uint32_t requested = ReadMask(pending->Request.Values()[0], AllowedMask);
    const std::uint32_t changed = ReadMask(values[0], requested);
    std::vector<helen::IniValueEdit> edits;
    edits.reserve(Bindings.size());
    for (std::size_t index = 0; index < Bindings.size(); ++index) {
        if ((changed & (std::uint32_t{1} << index)) != 0) { edits.push_back(Bindings[index].Encode(values[index + 1])); }
        else if (values[index + 1] != 0) { throw std::invalid_argument("Unselected INI proposal fields must be canonical zero"); }
    }
    Overlay.Stage(edits, pending->Snapshot);
    // Stage verifies exact selected edit bytes and preserves unselected content before returning this canonical edit receipt.
    return NativeEventPacket(request.EventId, request.Ticket, request.Generation, values);
}
void LiveIniTarget::Cancel() noexcept { Pending.reset(); }
}
