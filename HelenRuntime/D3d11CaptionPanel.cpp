#include <HelenHook/D3d11CaptionPanel.h>
#include <d3dcompiler.h>
#include <stdexcept>
#include <system_error>

#pragma comment(lib, "d3dcompiler.lib")

namespace {
    using Microsoft::WRL::ComPtr;

    /** @brief Convert each failed GPU operation into an explicit diagnostic at the adapter boundary. */
    void Check(HRESULT status, const char* operation) {
        if (FAILED(status)) { throw std::system_error(status, std::system_category(), operation); }
    }

    /** @brief Build immutable shaders once. Only built-in source is accepted, never arbitrary pack code. */
    ComPtr<ID3DBlob> Compile(const char* entry, const char* profile) {
        static constexpr char source[] = R"(
            struct Vertex { float4 clip : SV_POSITION; float2 uv : TEXCOORD0; };
            Vertex Corners(uint id : SV_VertexID) {
                Vertex v;
                v.uv = float2(id & 1, id >> 1);
                v.clip = float4(v.uv.x * 2 - 1, 1 - v.uv.y * 2, 0, 1);
                return v;
            }
            Texture2D<float4> panel : register(t0);
            float4 SamplePanel(Vertex v) : SV_TARGET {
                uint w, h;
                panel.GetDimensions(w, h);
                return panel.Load(int3(v.uv * float2(w,h), 0));
            }
        )";
        ComPtr<ID3DBlob> bytes;
        ComPtr<ID3DBlob> errors;
        const HRESULT status = D3DCompile(source, sizeof(source) - 1, "ArkhamPanel", nullptr, nullptr,
            entry, profile, D3DCOMPILE_ENABLE_STRICTNESS, 0, &bytes, &errors);
        if (FAILED(status) && errors) {
            throw std::runtime_error(static_cast<const char*>(errors->GetBufferPointer()));
        }
        Check(status, entry);
        return bytes;
    }
}

void helen::D3d11CaptionPanel::Initialize(ID3D11Device& device) {
    if (Immediate) { throw std::logic_error("Duplicate D3D11 initialization"); }
    const auto vs = Compile("Corners", "vs_4_0");
    const auto ps = Compile("SamplePanel", "ps_4_0");
    Check(device.CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &Vertex), "Vertex shader");
    Check(device.CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &Pixel), "Pixel shader");
    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0] = {TRUE, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD,
        D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL};
    Check(device.CreateBlendState(&blend, &Blend), "Caption blend");
    Check(device.CreateDeferredContext(0, &Recording), "Deferred context");
    device.GetImmediateContext(&Immediate);
}

void helen::D3d11CaptionPanel::Clear() noexcept {
    Texture.Reset();
    Width = Height = 0;
}

void helen::D3d11CaptionPanel::Upload(const CaptionFrame& frame) {
    Clear();
    if (!Immediate || !frame.Width || !frame.Height || frame.Width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
        frame.Height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
        frame.Pixels.size() != static_cast<std::size_t>(frame.Width) * frame.Height) {
        throw std::invalid_argument("Invalid D3D11 caption frame or uninitialized device");
    }
    ComPtr<ID3D11Device> device;
    Immediate->GetDevice(&device);
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = frame.Width;
    desc.Height = frame.Height;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA pixels{frame.Pixels.data(), frame.Width * 4, 0};
    ComPtr<ID3D11Texture2D> image;
    Check(device->CreateTexture2D(&desc, &pixels, &image), "Caption texture");
    Check(device->CreateShaderResourceView(image.Get(), nullptr, &Texture), "Caption resource");
    Width = frame.Width;
    Height = frame.Height;
}

void helen::D3d11CaptionPanel::Draw(ID3D11Texture2D& target, unsigned bottomInset) {
    if (!Texture) { return; }
    D3D11_TEXTURE2D_DESC desc{};
    target.GetDesc(&desc);
    if (Width > desc.Width || bottomInset > desc.Height || Height > desc.Height - bottomInset || desc.ArraySize != 1 ||
        (desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM && desc.Format != DXGI_FORMAT_B8G8R8A8_UNORM)) {
        throw std::invalid_argument("Expected a fitting SDR render target");
    }
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11Device> owner;
    Immediate->GetDevice(&device);
    target.GetDevice(&owner);
    if (device.Get() != owner.Get()) { throw std::invalid_argument("Wrong D3D11 device"); }
    ComPtr<ID3D11RenderTargetView> output;
    Check(device->CreateRenderTargetView(&target, nullptr, &output), "Caption target");
    const D3D11_VIEWPORT viewport{static_cast<float>((desc.Width - Width) / 2),
        static_cast<float>(desc.Height - bottomInset - Height), static_cast<float>(Width),
        static_cast<float>(Height), 0, 1};
    Recording->RSSetViewports(1, &viewport);
    Recording->OMSetRenderTargets(1, output.GetAddressOf(), nullptr);
    Recording->OMSetBlendState(Blend.Get(), nullptr, 0xffffffff);
    Recording->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    Recording->VSSetShader(Vertex.Get(), nullptr, 0);
    Recording->PSSetShader(Pixel.Get(), nullptr, 0);
    Recording->PSSetShaderResources(0, 1, Texture.GetAddressOf());
    Recording->Draw(4, 0);
    ComPtr<ID3D11CommandList> batch;
    Check(Recording->FinishCommandList(FALSE, &batch), "Caption commands");
    Immediate->ExecuteCommandList(batch.Get(), TRUE);
    Check(device->GetDeviceRemovedReason(), "Lost D3D11 device");
}
