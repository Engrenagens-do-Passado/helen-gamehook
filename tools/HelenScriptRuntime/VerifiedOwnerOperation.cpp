#include "VerifiedOwnerOperation.h"
#include <stdexcept>

namespace helen::script {
VerifiedOwnerOperation::VerifiedOwnerOperation(OwnerThreadTransaction& transaction)
    : Owner(std::this_thread::get_id()), Transaction(transaction) {}
NativeEventPacket VerifiedOwnerOperation::Execute(const NativeEventPacket& request, std::span<const double> proposal) {
    RequireOwner();
    if (Locked) { throw std::logic_error("Native transaction integrity is permanently uncertain"); }
    if (Busy) { throw std::logic_error("Native transaction is already executing"); }
    Busy = true;
    bool mutationStarted = false;
    try {
        Transaction.Preflight(request, proposal);
        mutationStarted = true;
        Transaction.Stage();
        Transaction.Apply();
        Transaction.Verify();
        const std::vector<double> values = Transaction.Publish();
        const NativeEventPacket publication(request.EventId, request.Ticket, request.Generation, values);
        Busy = false;
        return publication;
    } catch (...) {
        if (mutationStarted) { Locked = true; }
        Busy = false;
        throw;
    }
}
bool VerifiedOwnerOperation::IsLocked() const { RequireOwner(); return Locked; }
void VerifiedOwnerOperation::RequireOwner() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Native transaction requires its owner thread"); }
}
}
