#pragma once
#include "BridgeMessage.h"
namespace helen::sandbox {
    /** @brief Game-neutral read-only capability; owns no OS resource or game-memory access. */
    class ProofCapabilityService {
    public:
        /** @brief Accepts ReadSnapshot only and returns 42 without IPC or worker dependency. */
        static BridgeMessage Execute(const BridgeMessage& request);
    };
}
