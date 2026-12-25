#pragma once
#include "NativeEventPacket.h"
#include "NativeOperationOutcome.h"
#include <exception>
#include <stdexcept>
#include <utility>

namespace helen::script {
/** @brief Immutable bounded native result; failures retain correlation and cause but never carry successful numeric values. */
class NativeEventCompletion final {
public:
    /** @brief Native identity plus verified values for success; failure packets have an explicitly empty payload. */
    const NativeEventPacket Packet;
    /** @brief Required explicit disposition prevents rejection from masquerading as a successful zero-value event. */
    const NativeOperationOutcome Outcome;
    /** @brief Original native exception exists only for rejected or locked outcomes and remains inside the host process. */
    const std::exception_ptr Failure;
    /** @brief Creates a successful result from a bounded native-correlated publication. */
    explicit NativeEventCompletion(const NativeEventPacket& packet)
        : Packet(packet), Outcome(NativeOperationOutcome::Succeeded) {}
    /** @brief Requires a real failure and non-success disposition, copying only the original identity without proposal values. */
    NativeEventCompletion(const NativeEventPacket& request, NativeOperationOutcome outcome, std::exception_ptr failure)
        : Packet(request.EventId, request.Ticket, request.Generation, {}), Outcome(outcome), Failure(std::move(failure)) {
        if (!Failure || (Outcome != NativeOperationOutcome::Rejected && Outcome != NativeOperationOutcome::Locked)) {
            throw std::invalid_argument("Native failure completion requires a cause and rejected/locked disposition");
        }
    }
};
}
