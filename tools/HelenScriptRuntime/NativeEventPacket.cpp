#include "NativeEventPacket.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace helen::script {
NativeEventPacket::NativeEventPacket(std::uint32_t eventId, std::uint64_t ticket, std::uint64_t generation, std::span<const double> values)
    : Data(Copy(values)), EventId(eventId), Ticket(ticket), Generation(generation), Count(static_cast<std::uint32_t>(values.size())) {
    if (EventId==0 || Ticket==0 || Generation==0) { throw std::invalid_argument("Native event packet requires nonzero identities"); }
}
std::span<const double> NativeEventPacket::Values() const noexcept { return std::span(Data).first(Count); }
bool NativeEventPacket::IsValid(std::uint32_t eventId, std::span<const double> values) noexcept {
    if (eventId==0 || values.size()>64) { return false; }
    for (double value : values) { if (!std::isfinite(value)) { return false; } }
    return true;
}
std::array<double,64> NativeEventPacket::Copy(std::span<const double> values) {
    if (!IsValid(1,values)) { throw std::invalid_argument("Native event payload must be bounded and finite"); }
    std::array<double,64> data{};
    std::copy(values.begin(),values.end(),data.begin());
    return data;
}
}
