#pragma once
#include <HelenHook/CaptionStyle.h>
#include <array>
#include <stdexcept>

namespace helen {
    /** @brief Validated session choices shared by the Arkham D3D9 and D3D11 panels. */
    class ArkhamCaptionStyle final {
        /** @brief The six Asylum menu sizes in pixels at a 720-line reference resolution. */
        inline static constexpr std::array<double, 6> Heights{20, 24, 28, 32, 40, 48};
        /** @brief The font and visual choices at the reference resolution, independent of the viewport. */
        CaptionStyle Reference;

    public:
        /** @brief Reject values outside the pack protocol before any rendering or HUD takeover. */
        ArkhamCaptionStyle(int size, int background, int names, int colors)
            : Reference{Font(), Heights.at(size), background / 4.0, colors == 1 && names == 1, names == 1} {
            if (background < 0 || background > 4 || (names != 0 && names != 1) || (colors != 0 && colors != 1)) {
                throw std::invalid_argument("Invalid Arkham caption style");
            }
        }

        /** @brief Recalculate from the original size so repeated resizes do not accumulate rounding errors. */
        CaptionStyle AtHeight(unsigned height) const {
            if (!height) { throw std::invalid_argument("Empty caption viewport"); }
            CaptionStyle result = Reference;
            result.FontPixels *= height / 720.0;
            return result;
        }

        /** @brief Each deployment explicitly targets a font installed in the corresponding runtime. */
        static const wchar_t* Font() noexcept {
#if defined(HELEN_PROTON_WORKER)
            return L"Liberation Sans";
#else
            return L"Segoe UI";
#endif
        }
    };
}
