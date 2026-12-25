#pragma once
#include "NativeEventPacket.h"
#include "PersistentIniSnapshot.h"

namespace helen::script {
/** @brief Captured operation identity and both pre-evaluation baselines; none of its native file authority is sent to the worker. */
class PersistentScalarOperation final {
public:
    /** @brief Exact native event/ticket/generation being evaluated by the isolated worker. */
    const NativeEventPacket Request;
    /** @brief Owner-issued file selection, physical identity and bytes captured before dispatch. */
    const PersistentIniSnapshot Snapshot;
    /** @brief Exact float32 value promoted to double, including its signed-zero representation. */
    const double ScalarBaseline;
    /** @brief Requires all native preconditions together; no partially initialized operation exists. */
    PersistentScalarOperation(const NativeEventPacket& request, PersistentIniSnapshot snapshot, double scalarBaseline)
        : Request(request), Snapshot(std::move(snapshot)), ScalarBaseline(scalarBaseline) {}
};
}
