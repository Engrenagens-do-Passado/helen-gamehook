#pragma once
#include "NativeEventPacket.h"
#include <HelenHook/SessionIniSnapshot.h>
#include <utility>

namespace helen::script {
/** @brief One fully initialized native operation keeps identity and its pre-evaluation file baseline inseparable. */
class LiveIniOperation final {
public:
    /** @brief Host event, ticket, generation and requested mask captured before worker evaluation. */
    const NativeEventPacket Request;
    /** @brief Owner-bound exact file baseline; bytes stay in native memory. */
    const helen::SessionIniSnapshot Snapshot;
    /** @brief Captures required identity and issued snapshot without any partially initialized authority. */
    LiveIniOperation(const NativeEventPacket& request, helen::SessionIniSnapshot snapshot)
        : Request(request), Snapshot(std::move(snapshot)) {}
};
}
