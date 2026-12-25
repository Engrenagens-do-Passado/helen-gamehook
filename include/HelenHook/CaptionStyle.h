#pragma once

#include <string>

namespace helen {
    /** @brief Explicit user presentation choices, independent of game and graphics backend. */
    struct CaptionStyle {
        /** @brief Installed Windows font family for both dialogue and labels. */
        std::wstring FontFamily;
        /** @brief Text em size in physical pixels at the intended output resolution. */
        double FontPixels;
        /** @brief Black backing opacity from zero (transparent) to one (solid). */
        double BackgroundOpacity;
        /** @brief False draws every speaker name in white while retaining bold labels. */
        bool SpeakerColors;
        /** @brief Keep authored labels visible unless the user explicitly hides speaker names. */
        bool SpeakerNames = true;
    };
}
