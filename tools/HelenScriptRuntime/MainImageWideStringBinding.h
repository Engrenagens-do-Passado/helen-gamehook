#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <thread>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Bounded inline UTF-16 buffer in the approved main image; no arbitrary pointers or worker-selected paths. */
class MainImageWideStringBinding final {
private:
    /** @brief Required image-relative start of the complete declared buffer. */
    const std::uint32_t Rva;
    /** @brief Maximum code units including a required terminator, bounded to 32768. */
    const std::uint32_t Capacity;
    /** @brief Construction thread alone may capture engine-owned buffer state. */
    const std::thread::id Owner;
public:
    /** @brief Validates the exact bounded buffer schema without reading process memory. */
    static MainImageWideStringBinding Parse(std::string_view json);
    /** @brief Parses a nested descriptor in an already bounded approved native document. */
    static MainImageWideStringBinding Parse(const JsonValue& value);
    /** @brief Copies a complete readable image buffer and requires a nonempty terminated value; caller excludes concurrent writes. */
    std::wstring Capture() const;
private:
    /** @brief Retains validated bounds and owner identity without accessing engine state. */
    MainImageWideStringBinding(std::uint32_t rva, std::uint32_t capacity);
};
}
