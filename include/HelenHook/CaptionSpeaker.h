#pragma once

#include <cstdint>
#include <string>

namespace helen {
    /** @brief Display identity supplied by the game or author after resolving a speaker. */
    struct CaptionSpeaker {
        /** @brief Visible name retained when speaker colors are disabled. */
        std::wstring Name;
        /** @brief Opaque sRGB accent encoded as 0xRRGGBB for the label alone. */
        std::uint32_t Rgb;
    };
}
