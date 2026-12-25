#pragma once
#ifdef _WIN32
#include <windows.h>
#endif
#include <chrono>
#include <cstdint>
#include <algorithm>
#include <system_error>

namespace helen::sandbox {
/** @brief Converts one absolute monotonic deadline into bounded waits without resetting request lifetime. */
class OperationDeadline final {
public:
    /** @brief Returns a capped remaining wait, rounded up to milliseconds; expiration never becomes an infinite wait. */
    static std::uint32_t Remaining(std::chrono::steady_clock::time_point deadline, std::uint32_t maximum) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) { return 0; }
        const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(deadline - now).count();
        return static_cast<std::uint32_t>(std::min<std::int64_t>(remaining, maximum));
    }

    /** @brief Rejects expired operations using the native timeout error on each platform. */
    static void Require(std::chrono::steady_clock::time_point deadline) {
        if (std::chrono::steady_clock::now() >= deadline) {
#ifdef _WIN32
            throw std::system_error(ERROR_TIMEOUT, std::system_category(), "Request deadline expired");
#else
            throw std::system_error(std::make_error_code(std::errc::timed_out), "Request deadline expired");
#endif
        }
    }
};
}
