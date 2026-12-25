#pragma once

namespace helen::script {
class PreparedLiveHost;
/** @brief Trusted native startup stage executed exclusively by the supervisor before Ready and callback publication. */
class LiveWorkerInitialization {
public:
    /** @brief Allows destruction of an owned native initialization implementation through its interface. */
    virtual ~LiveWorkerInitialization() = default;
    /** @brief Performs approved initialization exchanges; failure must propagate and prevents publication of the worker. */
    virtual void Initialize(PreparedLiveHost& host) = 0;
};
}
