#pragma once
#include <cstdint>

namespace helen::script::tests {
/** @brief Literal x86 object layout for exercising a pointer/count/capacity field without engine objects. */
struct CountedStringFixture final {
    /** @brief Leading unrelated word proves the reader uses the declared offset. */
    std::uint32_t Prefix = 0x12345678;
    /** @brief Required owned UTF-16 buffer address, represented as an actual fixture pointer. */
    wchar_t* Data;
    /** @brief Used code units, including the final NUL. */
    std::int32_t Count;
    /** @brief Declared allocation capacity, never a request to read beyond Count. */
    std::int32_t Capacity;
    /** @brief Establishes the valid fixture buffer without manufacturing missing pointer/count state. */
    CountedStringFixture(wchar_t* data, std::int32_t count, std::int32_t capacity)
        : Data(data), Count(count), Capacity(capacity) {}
};
}
