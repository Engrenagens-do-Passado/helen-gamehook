#pragma once
#include "CatalogOwnerThreadTransaction.h"
#include "GraphicsRecipeAssets.h"
#include "X86GraphicsTransaction.h"

namespace helen::script {
/** @brief Owns every graphics binding and dependent service in dependency order; only the established routing service remains externally owned. */
class OwnedX86GraphicsTransaction final : public CatalogOwnerThreadTransaction {
private:
    /** @brief Shared immutable engine-thread authority for all directly constructed bindings. */
    const MainImageThreadBinding Thread;
    /** @brief Complete ordered config authority outlives policy, capture and settings services. */
    const LiveIniGrant Grant;
    /** @brief Immutable field roles borrow the owned grant. */
    const GraphicsTransactionPolicy Policy;
    /** @brief Owned overlay borrows only the caller's established routing service, which must outlive this transaction. */
    const helen::SessionIniOverlay Overlay;
    /** @brief Owned cache getter/reload bindings and filename authority. */
    const X86ConfigCacheAccess Cache;
    /** @brief Owned typed user-root string authority. */
    const X86CountedWideStringBinding UserRoot;
    /** @brief Owned logical/physical config mapping. */
    const EngineConfigFileBinding Mapping;
    /** @brief Complete settings payload declaration. */
    const MainImagePayloadBinding Payload;
    /** @brief Readonly game-control declaration. */
    const MainImagePayloadBinding Control;
    /** @brief Independent readonly renderer-mirror declaration. */
    const MainImagePayloadBinding Mirrors;
    /** @brief Separate scalar owner and conditional-write authority. */
    const X86OwnerInt32Binding Scalar;
    /** @brief Fixed no-save settings call declaration. */
    const X86NoSavePayloadApply NativeApply;
    /** @brief Required synchronous rendering barrier declaration. */
    const X86RenderingFlush Rendering;
    /** @brief Typed single viewport/window declaration, retained before viewport snapshots can exist. */
    const X86WindowObjectBinding Window;
    /** @brief Stable viewport observation identity borrows the owned window binding. */
    const X86ViewportBinding Viewport;
    /** @brief Stable renderer observation identity owns its metadata but not the engine device. */
    const X86RendererBinding Renderer;
    /** @brief Actual VSync service borrows the owned renderer binding. */
    const X86RendererVsync Vsync;
    /** @brief Ordinary resize path borrows the owned viewport. */
    const X86ViewportResize Resize;
    /** @brief Same-size path requires separately startup-installed refresh authority; construction does not install it. */
    const X86ViewportRefresh Refresh;
    /** @brief Readonly engine format source for exact driver capability checks. */
    const MainImagePayloadBinding Formats;
    /** @brief Owned native/menu numeric conversion. */
    const NumericStateCodec Codec;
    /** @brief Owned payload/observation projection. */
    const NumericStateProjection Projection;
    /** @brief Owned equality guards used to derive preflight and post-reload checks. */
    const std::vector<ConfigPayloadField> Guards;
    /** @brief Session service borrows only already-initialized owned bindings and overlay. */
    const X86SessionConfig Session;
    /** @brief Complete payload application and independent mirror verification. */
    const X86PayloadApplication Application;
    /** @brief Settings phase borrows the preceding owned session, payload and native services. */
    const X86SessionPayloadApply Settings;
    /** @brief Display phase borrows preceding typed observations and operation paths. */
    const X86DisplayApplication Display;
    /** @brief Complete native observation service borrows stable owned field declarations. */
    const X86GraphicsCapture Capture;
    /** @brief Mutable transaction is destroyed first, before every dependency its snapshots retain. */
    X86GraphicsTransaction Transaction;
public:
    /** @brief Composes declarations without engine calls; original must already be authorized by the factory against this pack's route. */
    OwnedX86GraphicsTransaction(const GraphicsRecipeAssets& assets,helen::FileWriteRoutingService& routing,const std::filesystem::path& original);
    /** @brief Prevents copied references from pointing into another transaction's owned service graph. */
    OwnedX86GraphicsTransaction(const OwnedX86GraphicsTransaction&) = delete;
    /** @brief Prevents relocating bindings after dependent services retain their identities. */
    OwnedX86GraphicsTransaction(OwnedX86GraphicsTransaction&&) = delete;
    /** @brief Validates and captures the complete native baseline through the owned transaction. */
    void Preflight(const NativeEventPacket& request,std::span<const double> proposal) override;
    /** @brief Stages only validated session edits under the enclosing verification guard. */
    void Stage() override;
    /** @brief Applies the complete owned settings/display sequence once. */
    void Apply() override;
    /** @brief Requires final native state and retained identities before publication. */
    void Verify() override;
    /** @brief Returns only the complete transaction's verified numeric state. */
    std::vector<double> Publish() override;
    /** @brief Returns an immediate read-only native snapshot while idle; does not return cached publication or invoke a worker. */
    std::vector<double> ReadState() const override;
    /** @brief Reads one declared graphics source without observing unrelated fields or consulting a worker. */
    double ReadField(std::uint32_t field) const override;
    /** @brief Declared menu fields plus auxiliary value are fixed by this graph's approved native config grant. */
    std::size_t StateValueCount() const noexcept override;
    /** @brief Approves fullscreen dimension pairs (zero) and game-window monitor/display facts (one), without touching engine state. */
    std::size_t CatalogCount() const noexcept override;
    /** @brief Captures the selected native display facts only while the owned graphics transaction is idle. */
    std::vector<double> CaptureCatalog(std::uint32_t catalog) const override;
private:
    /** @brief Parses required config authority without dereferencing a failed JSON parse. */
    static LiveIniGrant ReadGrant(std::string_view json);
    /** @brief Requires every declared preflight guard ID to exist in the complete owned equality set. */
    static std::vector<ConfigPayloadField> SelectGuards(std::span<const ConfigPayloadField> guards,std::span<const std::uint32_t> fields);
};
}
