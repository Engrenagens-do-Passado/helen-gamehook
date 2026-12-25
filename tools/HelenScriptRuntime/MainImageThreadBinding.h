#pragma once
#include <cstdint>
#include <string_view>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Native-only engine-thread authority from approved initialized and Windows-thread-ID DWORD slots in the main image. */
class MainImageThreadBinding final {
private:
    /** @brief Nonzero aligned RVA of the engine's initialization flag; zero content refuses engine calls. */
    const std::uint32_t InitializedRva;
    /** @brief Distinct aligned RVA of the recorded owner Windows thread ID. */
    const std::uint32_t ThreadIdRva;
public:
    /** @brief Parses exactly two required DWORD RVAs from at most 4096 bytes without reading or invoking the engine. */
    static MainImageThreadBinding Parse(std::string_view json);
    /** @brief Parses the same exact schema inside an already bounded native access descriptor. */
    static MainImageThreadBinding Parse(const JsonValue& value);
    /** @brief Requires initialized current-thread ownership with stable recapture; callers still exclude concurrent engine lifetime changes. */
    void Require() const;
private:
    /** @brief Retains validated distinct aligned native slots, with no construction-thread assumption. */
    MainImageThreadBinding(std::uint32_t initializedRva, std::uint32_t threadIdRva);
    /** @brief Reads one complete DWORD only from ordinary readable committed main-image data, rejecting overflow and foreign regions. */
    static std::uint32_t Read(std::uint32_t rva);
};
}
