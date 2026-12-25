#pragma once
#include <HelenHook/CaptionFrame.h>
#include <d3d11.h>
#include <wrl/client.h>

namespace helen {
    /** @brief Device-local D3D11 panel. Prepare immutable caption pixels once per cue or viewport change. */
    class D3d11CaptionPanel final {
        /** @brief Deferred recording keeps all draw state isolated from the game's immediate context. */
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> Recording;
        /** @brief The immediate context belongs to the caller's rendering thread. */
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> Immediate;
        /** @brief Generate the four corners without taking ownership of a game vertex buffer. */
        Microsoft::WRL::ComPtr<ID3D11VertexShader> Vertex;
        /** @brief Fetch one premultiplied texel at each pixel center. */
        Microsoft::WRL::ComPtr<ID3D11PixelShader> Pixel;
        /** @brief Standard premultiplied source-over composition. */
        Microsoft::WRL::ComPtr<ID3D11BlendState> Blend;
        /** @brief The uploaded panel contains no references to swap-chain buffers. */
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> Texture;
        /** @brief Size of the current caption bitmap in physical pixels. */
        unsigned Width{};
        /** @brief Visible panel height including its black backing. */
        unsigned Height{};

    public:
        /** @brief Bind to a single D3D11 device before playback and reject unsupported device creation flags. */
        void Initialize(ID3D11Device& device);
        /** @brief Upload a complete frame, leaving stale captions unavailable on failure. */
        void Upload(const CaptionFrame& frame);
        /** @brief Withdraw the current caption without retaining per-cue GPU memory. */
        void Clear() noexcept;
        /** @brief Center above the given bottom inset in pixels. Use zero for an exact-size layered window. */
        void Draw(ID3D11Texture2D& target, unsigned bottomInset);
    };
}
