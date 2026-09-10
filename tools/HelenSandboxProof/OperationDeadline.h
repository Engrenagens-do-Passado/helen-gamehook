#pragma once
#include <windows.h>
#include <chrono>
#include <cstdint>
#include <algorithm>
#include <system_error>

namespace helen::sandbox {
/** @brief Converts one absolute monotonic deadline into bounded waits without resetting request lifetime. */
class OperationDeadline final {
public:
    /** @brief Returns a capped remaining wait, rounded up to milliseconds; expiration never becomes an infinite wait. */
    static DWORD Remaining(std::chrono::steady_clock::time_point deadline, DWORD maximum) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) { return 0; }
        const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(deadline - now).count();
        return static_cast<DWORD>(std::min<std::int64_t>(remaining, maximum));
    }

    /** @brief Refuses expired submission or result acceptance using a stable Windows timeout category. */
    static void Require(std::chrono::steady_clock::time_point deadline) {
        if (std::chrono::steady_clock::now() >= deadline) {
            throw std::system_error(ERROR_TIMEOUT, std::system_category(), "Request deadline expired");
        }
    }
};
}
