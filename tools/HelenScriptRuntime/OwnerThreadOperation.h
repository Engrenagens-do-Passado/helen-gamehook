#pragma once
#include "NativeEventPacket.h"
namespace helen::script {
/** @brief Trusted native execution boundary; scripts cannot construct this object or supply its implementation. */
class OwnerThreadOperation {
public:
    /** @brief Releases resources only after all owner-thread execution has finished. */
    virtual ~OwnerThreadOperation() = default;
    /** @brief Validates and applies on the owner thread, returning owned verified values under the original request identity, never an implicit proposal echo. */
    virtual NativeEventPacket Execute(const NativeEventPacket& request, std::span<const double> proposal) = 0;
    /** @brief Reports permanent mutation uncertainty on the owner thread after execution throws; never read cross-thread. */
    virtual bool IsLocked() const = 0;
};
}
