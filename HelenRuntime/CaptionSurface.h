#pragma once

#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <thread>

namespace helen {
    /** @brief Private COM resources retained across changes of caption text and style. */
    class CaptionSurface {
    private:
        friend class CaptionRenderer;

        /** @brief Only this thread may paint into the single-threaded target. */
        const std::thread::id Owner = std::this_thread::get_id();
        /** @brief Available panel width in physical pixels, including padding. */
        const unsigned Width;
        /** @brief Maximum panel height in physical pixels, including padding. */
        const unsigned Height;
        /** @brief Shared DirectWrite factory used to measure and format each new block. */
        Microsoft::WRL::ComPtr<IDWriteFactory> TextFactory;
        /** @brief Backing storage outlives the render target bound to it. */
        Microsoft::WRL::ComPtr<IWICBitmap> Bitmap;
        /** @brief Software target cleared and redrawn on each visible cue change. */
        Microsoft::WRL::ComPtr<ID2D1RenderTarget> Target;
        /** @brief White foreground brush bound to this target and released before it. */
        Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> White;

    public:
        /** @brief Validates the safe area and prepares every target-dependent resource together. */
        CaptionSurface(unsigned width, unsigned height);
    };
}
