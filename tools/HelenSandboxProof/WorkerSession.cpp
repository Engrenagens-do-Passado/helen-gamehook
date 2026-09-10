#include "WorkerSession.h"
#include <stdexcept>
#include <algorithm>
#include "ProofCapabilityService.h"
namespace helen::sandbox {
    WorkerSession::WorkerSession(const std::array<std::byte,16>& identity) : Identity(identity) {
        if (std::all_of(Identity.begin(),Identity.end(),[](std::byte value){ return value==std::byte{0}; })) { throw std::invalid_argument("Session identity is required"); }
    }
    BridgeMessage WorkerSession::Execute(const BridgeMessage& request) {
        try {
            if (Closed || request.SessionId!=Identity || request.RequestId<=LastRequest) { throw std::invalid_argument("Session closed, identity mismatch or request replay"); }
            BridgeMessage response=ProofCapabilityService::Execute(request);
            LastRequest=request.RequestId;
            return response;
        } catch (...) { Closed=true; throw; }
    }
}
