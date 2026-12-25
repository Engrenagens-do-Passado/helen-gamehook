#pragma once
#include "MainImageThreadBinding.h"
#include "X86MainImagePointerBinding.h"
#include "X86VtableBinding.h"
#include "RendererSnapshot.h"
#include "D3d9DisplayMode.h"
#include <span>

namespace helen { class JsonValue; }
namespace helen::script {
class X86ViewportBinding;
class ViewportSnapshot;
/** @brief Reads one declared idle engine renderer and actual D3D9 presentation; owns no game/COM lifetime and performs no reset or policy mutation. */
class X86RendererBinding final {
    friend class X86ViewportRefresh;
private:
    /** @brief Approved initialization and engine-thread identity authority. */
    const MainImageThreadBinding EngineThread;
    /** @brief Approved main-image slot holding the renderer owner. */
    const X86MainImagePointerBinding Owner;
    /** @brief Approved renderer type and method identity evidence. */
    const X86VtableBinding Type;
    /** @brief Complete bounded renderer storage extent to copy for native field reads. */
    const std::size_t ByteSize;
    /** @brief Aligned DWORD holding the required polymorphic device pointer. */
    const std::size_t DeviceOffset;
    /** @brief Distinct aligned DWORD that must be zero before device observation. */
    const std::size_t BusyOffset;
public:
    /** @brief Parses exact five-member native metadata without accessing engine state or the device. */
    static X86RendererBinding Parse(std::string_view json, MainImageThreadBinding engineThread);
    /** @brief Keeps the binding identity retained by snapshots stable. */
    X86RendererBinding(const X86RendererBinding&) = delete;
    /** @brief Prevents relocation while snapshots retain this binding. */
    X86RendererBinding(X86RendererBinding&&) = delete;
    /** @brief Requires idle typed ownership, D3D_OK and actual swap-chain readback; caller excludes destruction and concurrent renderer changes throughout. */
    RendererSnapshot Capture() const;
    /** @brief Requires stable viewport ownership and exact window/mode agreement; windowed backbuffer capacity must cover the viewport, while fullscreen dimensions must match exactly. */
    RendererSnapshot CaptureForViewport(const X86ViewportBinding& viewport, const ViewportSnapshot& expected) const;
    /** @brief Revalidates originating binding and idle renderer/device identities without resetting or requiring unchanged display parameters. */
    void RequireIdentity(const RendererSnapshot& snapshot) const;
    /** @brief Enumerates distinct active-adapter fullscreen resolution pairs compatible with the actual backbuffer format; unsupported format returns an empty list, other failures throw. */
    std::vector<D3d9DisplayMode> EnumerateFullscreenModes(const RendererSnapshot& snapshot) const;
    /** @brief Requires positive dimensions and exact mode 0/1; only fullscreen targets must belong to the driver mode catalog. No reset or persistence occurs. */
    void RequireDisplayTarget(const RendererSnapshot& snapshot, int width, int height, int fullscreen) const;
    /** @brief Requires driver support with nonzero quality for every explicitly supplied engine format; sample count 1 means no MSAA and 2..16 are exact counts. */
    void RequireMultisampleTarget(const RendererSnapshot& snapshot, int samples, int fullscreen, std::span<const D3DFORMAT> formats) const;
private:
    /** @brief Validates exact metadata and nonoverlapping field/header extents during construction. */
    X86RendererBinding(const JsonValue& root, MainImageThreadBinding engineThread);
    /** @brief Copies typed renderer fields under owner-thread checks and returns a required borrowed device; does not call it. */
    IDirect3DDevice9* ReadDevice(void* object) const;
    /** @brief Rechecks original renderer and device identity between COM calls. */
    void RequireDevice(void* object, IDirect3DDevice9* device) const;
    /** @brief Preserves the HRESULT in an explicit console-visible exception without fallback. */
    static void RequireSuccess(HRESULT result, const char* operation);
};
}
