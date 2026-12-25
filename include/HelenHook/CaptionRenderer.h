#pragma once

#include <HelenHook/CaptionCue.h>
#include <HelenHook/CaptionFrame.h>
#include <HelenHook/CaptionStyle.h>
#include <memory>
#include <span>

namespace helen {
    class CaptionSurface;

    /** @brief Owns one reusable offscreen panel for a fixed safe area on a single COM thread. */
    class CaptionRenderer {
    private:
        /** @brief Owns the private Windows resources until the renderer is destroyed. */
        std::unique_ptr<CaptionSurface> Surface;

    public:
        /**
         * @brief Allocates the safe area in pixels before playback on a COM-initialized thread.
         * Create a new renderer if the area changes. Construction reports allocation failures.
         */
        CaptionRenderer(unsigned width, unsigned height);
        /** @brief Releases drawing resources on the owning thread before COM shutdown. */
        ~CaptionRenderer();
        /** @brief A drawing target cannot be shared between renderer owners. */
        CaptionRenderer(const CaptionRenderer&) = delete;
        /** @brief Preserve the original target and its thread affinity for the full lifetime. */
        CaptionRenderer& operator=(const CaptionRenderer&) = delete;

        /**
         * @brief Paints all active cues in input order on the creating thread.
         * Returns independent pixels cropped to the visible rows, or nullopt in silence.
         * Invalid inputs and insufficient space throw instead of losing a line.
         */
        std::optional<CaptionFrame> Render(std::span<const CaptionCue> cues,
            std::chrono::milliseconds position, const CaptionStyle& style);
    };
}
