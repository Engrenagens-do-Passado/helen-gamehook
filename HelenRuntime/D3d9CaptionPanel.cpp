#include <HelenHook/D3d9CaptionPanel.h>
#include <wrl/client.h>
#include <array>
#include <cstring>

namespace {
    using Microsoft::WRL::ComPtr;

    /** @brief Upload only the visible rows. The staging pitch and driver pitch can differ. */
    HRESULT Upload(IDirect3DTexture9& texture, const helen::CaptionFrame& panel) {
        D3DLOCKED_RECT memory{};
        const HRESULT locked = texture.LockRect(0, &memory, nullptr, D3DLOCK_DISCARD);
        if (FAILED(locked)) { return locked; }
        for (unsigned y = 0; y < panel.Height; ++y) {
            std::memcpy(static_cast<char*>(memory.pBits) + y * memory.Pitch,
                panel.Pixels.data() + y * panel.Width, panel.Width * sizeof(std::uint32_t));
        }
        return texture.UnlockRect(0);
    }

    /** @brief Use point sampling and D3D9 half-pixel alignment to keep the rasterized glyphs sharp. */
    HRESULT Paint(IDirect3DDevice9& device, IDirect3DTexture9& texture, unsigned width, unsigned height,
        const helen::CaptionFrame& panel) {
        const D3DVIEWPORT9 viewport{0, 0, width, height, 0, 1};
        constexpr DWORD format = D3DFVF_XYZRHW | D3DFVF_TEX1;
        if (FAILED(device.SetViewport(&viewport)) || FAILED(device.SetVertexShader(nullptr)) ||
            FAILED(device.SetPixelShader(nullptr)) || FAILED(device.SetFVF(format)) ||
            FAILED(device.SetTexture(0, &texture)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0)) ||
            FAILED(device.SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE)) ||
            FAILED(device.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE)) ||
            FAILED(device.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT)) ||
            FAILED(device.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT)) ||
            FAILED(device.SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE))) { return E_FAIL; }
        constexpr D3DRENDERSTATETYPE states[] = {
            D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_STENCILENABLE, D3DRS_SCISSORTESTENABLE,
            D3DRS_FOGENABLE, D3DRS_LIGHTING, D3DRS_ALPHATESTENABLE, D3DRS_SRGBWRITEENABLE,
            D3DRS_SEPARATEALPHABLENDENABLE, D3DRS_CLIPPLANEENABLE
        };
        for (const auto state : states) {
            if (FAILED(device.SetRenderState(state, FALSE))) { return E_FAIL; }
        }
        if (FAILED(device.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE)) ||
            FAILED(device.SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID)) ||
            FAILED(device.SetRenderState(D3DRS_COLORWRITEENABLE, 0xf)) ||
            FAILED(device.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE)) ||
            FAILED(device.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE)) ||
            FAILED(device.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA)) ||
            FAILED(device.SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD))) { return E_FAIL; }
        const float left = static_cast<float>((width - panel.Width) / 2) - 0.5f;
        const float right = left + panel.Width;
        const float bottom = static_cast<float>(height - height / 12) - 0.5f;
        const float top = bottom - panel.Height;
        // D3DFVF_XYZRHW then TEX1. The game owns its normal stream bindings.
        const float vertices[][6] = {
            {left, top, 0, 1, 0, 0}, {right, top, 0, 1, 1, 0},
            {left, bottom, 0, 1, 0, 1}, {right, bottom, 0, 1, 1, 1}
        };
        return device.DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(vertices[0]));
    }
}

HRESULT helen::D3d9CaptionPanel::Draw(IDirect3DDevice9& device, const CaptionFrame& panel,
    unsigned width, unsigned height) {
    if (!panel.Width || !panel.Height || panel.Width > width || panel.Height > height - height / 12 ||
        panel.Pixels.size() != static_cast<std::size_t>(panel.Width) * panel.Height) { return E_INVALIDARG; }
    ComPtr<IDirect3DSurface9> target;
    ComPtr<IDirect3DSurface9> back;
    if (FAILED(device.GetRenderTarget(0, &target)) ||
        FAILED(device.GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || target.Get() != back.Get()) {
        return D3DERR_INVALIDCALL;
    }
    ComPtr<IDirect3DTexture9> texture;
    HRESULT status = device.CreateTexture(panel.Width, panel.Height, 1, D3DUSAGE_DYNAMIC,
        D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &texture, nullptr);
    if (FAILED(status)) { return status; }
    status = Upload(*texture.Get(), panel);
    if (FAILED(status)) { return status; }
    ComPtr<IDirect3DStateBlock9> saved;
    status = device.CreateStateBlock(D3DSBT_ALL, &saved);
    if (FAILED(status)) { return status; }
    status = device.BeginScene();
    if (FAILED(status)) { return status; }
    status = Paint(device, *texture.Get(), width, height, panel);
    const HRESULT restored = saved->Apply();
    const HRESULT ended = device.EndScene();
    if (FAILED(restored)) { return restored; }
    return FAILED(ended) ? ended : status;
}
