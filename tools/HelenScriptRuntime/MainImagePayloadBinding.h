#pragma once
#include "Int32PayloadLayout.h"
#include "MainImageThreadBinding.h"

namespace helen::script {
/** @brief Native-only bounded main-image payload source; returns owned snapshots and grants no process-write authority. */
class MainImagePayloadBinding final {
private:
    /** @brief Approved image-relative start of the complete payload, independent of its field offsets. */
    const std::uint32_t Rva;
    /** @brief Required initialized engine-thread authority around each capture. */
    const MainImageThreadBinding EngineThread;
public:
    /** @brief Immutable field layout also determines the exact complete snapshot byte bound. */
    const Int32PayloadLayout Layout;
    /** @brief Parses exactly one nonzero RVA from at most 4096 bytes, retaining separately approved layout and thread bindings. */
    static MainImagePayloadBinding Parse(std::string_view json, Int32PayloadLayout layout, MainImageThreadBinding engineThread);
    /** @brief Copies complete ordinary main-image data on the engine thread; caller must exclude concurrent payload mutation. */
    std::vector<std::byte> Capture() const;
private:
    /** @brief Stores immutable native approval without reading memory or invoking engine functions. */
    MainImagePayloadBinding(std::uint32_t rva, Int32PayloadLayout layout, MainImageThreadBinding engineThread);
};
}
