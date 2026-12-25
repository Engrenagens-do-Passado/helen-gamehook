#include "LiveEventSession.h"
#include <limits>
#include <stdexcept>
#include <utility>

namespace helen::script {
LiveEventSession::LiveEventSession(std::array<std::byte,16> session, std::vector<LiveEventContract> contracts)
    : Owner(std::this_thread::get_id()), Session(session), Contracts(std::move(contracts)) {
    if (Session == std::array<std::byte,16>{} || Contracts.empty() || Contracts.size() > 32) {
        throw std::invalid_argument("Live session requires a nonzero identity and one through thirty-two contracts");
    }
    for (std::size_t index = 0; index < Contracts.size(); ++index) {
        for (std::size_t prior = 0; prior < index; ++prior) {
            if (Contracts[index].Id() == Contracts[prior].Id()) { throw std::invalid_argument("Duplicate live event contract"); }
        }
    }
}

void LiveEventSession::RequireOwner() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Live session requires its owner thread"); }
}

std::size_t LiveEventSession::FindContract(std::uint32_t id) const {
    for (std::size_t index = 0; index < Contracts.size(); ++index) {
        if (Contracts[index].Id() == id) { return index; }
    }
    throw std::invalid_argument("Live event is not authorized by this session");
}

std::array<std::byte,LiveEventCodec::WireSize> LiveEventSession::Begin(std::uint32_t id, std::span<const double> values) {
    RequireOwner();
    try {
        if (Closed || PendingContract.has_value()) { throw std::logic_error("Live session closed or already has an outstanding event"); }
        const std::size_t index = FindContract(id);
        Contracts[index].ValidateInputs(values);
        if (Sequence == std::numeric_limits<std::uint64_t>::max()) { throw std::overflow_error("Live session sequence exhausted"); }
        ++Sequence;
        const auto wire = LiveEventCodec::Encode(Session, Sequence, id, values, false);
        PendingContract = index;
        return wire;
    } catch (...) {
        Close();
        throw;
    }
}

std::vector<double> LiveEventSession::Complete(std::span<const std::byte> wire) {
    RequireOwner();
    try {
        if (Closed || !PendingContract.has_value()) { throw std::logic_error("Live session has no admissible pending result"); }
        const LiveEventContract& contract = Contracts[*PendingContract];
        std::vector<double> values = LiveEventCodec::Decode(wire, Session, Sequence, contract.Id(), true);
        contract.ValidateOutputs(values);
        PendingContract.reset();
        return values;
    } catch (...) {
        Close();
        throw;
    }
}

void LiveEventSession::Close() {
    RequireOwner();
    Closed = true;
    PendingContract.reset();
}

std::uint64_t LiveEventSession::CurrentSequence() const {
    RequireOwner();
    return Sequence;
}
}
