#pragma once
#include <windows.h>
#include <cstddef>
#include <span>

namespace helen::script {
class PinnedWorkerImage;
/** @brief Owns one prepared LPAC scalar evaluation through verified process exit, without changing persistent installation state. */
class PreparedScalarHost final {
public:
    /** @brief Returns only after an authenticated finite proposal and zero worker exit; requires caller-owned image pin and container SID. */
    static double Evaluate(const PinnedWorkerImage& image, PSID container, std::span<const std::byte> source, double input);
};
}
