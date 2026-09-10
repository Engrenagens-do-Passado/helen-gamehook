#pragma once
#include <stdexcept>

namespace helen::sandbox {
/** @brief Identifies rejected source framing or encoding before JavaScript evaluation; distinct from transport/runtime failures. */
class SourceEnvelopeError final : public std::invalid_argument {
public:
    /** @brief Carries a bounded native validation diagnostic without including script contents. */
    explicit SourceEnvelopeError(const char* message) : std::invalid_argument(message) {}
};
}
