#include "ProofCapabilityService.h"
#include "BridgeCodec.h"
#include <stdexcept>
namespace helen::sandbox {
    BridgeMessage ProofCapabilityService::Execute(const BridgeMessage& request) {
        (void)BridgeCodec::Encode(request);
        if (request.Operation != BridgeOperation::ReadSnapshot) { throw std::invalid_argument("Operation is not an authorized request"); }
        return {request.Version,BridgeOperation::Snapshot,request.RequestId,request.SessionId,42};
    }
}
