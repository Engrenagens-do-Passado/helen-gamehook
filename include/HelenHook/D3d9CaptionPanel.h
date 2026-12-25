#pragma once
#include <HelenHook/CaptionFrame.h>
#include <d3d9.h>

namespace helen {
    /** @brief Composite a premultiplied BGRA panel into a D3D9 game immediately before presentation. */
    class D3d9CaptionPanel final {
    public:
        /** @brief Restore game state and release all default-pool resources before returning to the game. */
        static HRESULT Draw(IDirect3DDevice9& device, const CaptionFrame& panel, unsigned width, unsigned height);
    };
}
