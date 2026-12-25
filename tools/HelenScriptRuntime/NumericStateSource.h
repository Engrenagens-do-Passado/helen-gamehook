#pragma once
#include <cstdint>

namespace helen::script {
/** @brief Distinguishes captured payload integers from explicitly ordered native observations; neither source is script-provided. */
enum class NumericStateSourceKind {
    /** @brief Reads an approved integer field from the complete captured byte buffer. */
    Payload,
    /** @brief Reads an approved index in the separately captured native observation list. */
    Observation
};
/** @brief One validated source selection in an ordered native state projection. */
class NumericStateSource final {
public:
    /** @brief Determines which separately captured input supplies this output value. */
    const NumericStateSourceKind Kind;
    /** @brief Payload field identity or observation-array index, validated by the containing projection. */
    const std::uint32_t Index;
    /** @brief Retains a source selected from bounded approved metadata; performs no memory access. */
    NumericStateSource(NumericStateSourceKind kind,std::uint32_t index) : Kind(kind),Index(index) {}
};
}
