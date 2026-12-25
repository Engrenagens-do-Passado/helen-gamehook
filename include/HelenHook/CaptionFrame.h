#pragma once

#include <cstdint>
#include <vector>

namespace helen {
    /** @brief A device-independent, tightly packed caption panel for compositing over a game. */
    struct CaptionFrame {
        /** @brief Row length in pixels, including horizontal padding. */
        unsigned Width;
        /** @brief Number of rows, including vertical padding. */
        unsigned Height;
        /** @brief Top-down premultiplied BGRA8 pixels, owned independently of the rasterizer. */
        std::vector<std::uint32_t> Pixels;
    };
}
