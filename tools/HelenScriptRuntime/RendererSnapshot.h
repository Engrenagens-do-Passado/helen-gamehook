#pragma once
#include <d3d9.h>

namespace helen::script {
class X86RendererBinding;
/** @brief Native renderer/device identities plus copied presentation state; deliberately retains no COM resources across reset. */
class RendererSnapshot final {
    friend class X86RendererBinding;
    friend class X86ViewportRefresh;
    friend class X86RendererVsync;
private:
    /** @brief Required originating native binding must outlive this observation. */
    const X86RendererBinding& Binding;
    /** @brief Borrowed engine renderer identity, never dereferenced without native revalidation. */
    void* const Object;
    /** @brief Borrowed polymorphic device identity; no AddRef is retained by the snapshot. */
    IDirect3DDevice9* const Device;
public:
    /** @brief Actual swap-chain parameters copied while the device was operational on its engine thread. */
    const D3DPRESENT_PARAMETERS Presentation;
private:
    /** @brief Publishes only a fully checked native observation; caller excludes renderer/device destruction during capture. */
    RendererSnapshot(const X86RendererBinding& binding, void* object, IDirect3DDevice9* device, D3DPRESENT_PARAMETERS presentation)
        : Binding(binding), Object(object), Device(device), Presentation(presentation) {}
};
}
