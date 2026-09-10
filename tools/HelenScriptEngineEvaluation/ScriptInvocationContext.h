#pragma once
#include "ScriptCapabilityClient.h"
#include <chrono>

namespace helen::sandbox {
/** @brief Borrowed invocation state whose client and deadline outlive every synchronous host callback. */
struct ScriptInvocationContext final {
    /** @brief Authenticated one-shot capability owner; script code never receives its address. */
    ScriptCapabilityClient& Client;
    /** @brief Engine's absolute deadline, initialized before script entry and never reset by a callback. */
    const std::chrono::steady_clock::time_point& Deadline;
};
}
