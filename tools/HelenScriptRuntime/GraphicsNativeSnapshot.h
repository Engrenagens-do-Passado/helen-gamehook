#pragma once
#include "ViewportSnapshot.h"
#include "RendererSnapshot.h"
#include "OwnerInt32Snapshot.h"
#include "ConfigCacheIdentity.h"
#include <vector>
#include <utility>

namespace helen::script {
class X86GraphicsCapture;
/** @brief Complete owned settings bytes and numeric values retain the native identities required by subsequent transaction phases. */
class GraphicsNativeSnapshot final {
    friend class X86GraphicsCapture;
public:
    /** @brief Complete original settings payload, including every unmodeled byte. */
    const std::vector<std::byte> Payload;
    /** @brief Typed idle viewport and its actual window/display observation. */
    const ViewportSnapshot Viewport;
    /** @brief Borrowed renderer/device identities and copied actual presentation; retains no COM resource across reset. */
    const RendererSnapshot Renderer;
    /** @brief Borrowed owner identity and actual bounded scalar value. */
    const OwnerInt32Snapshot Scalar;
    /** @brief Borrowed original cache identity, allowing later reload/readback phases to reject replacement caches. */
    const ConfigCacheIdentity Cache;
    /** @brief Pack-ordered raw state assembled from payload and independent native observations, never script input. */
    const std::vector<double> Values;
private:
    /** @brief Only successful native capture can publish a complete observation; all originating bindings must outlive it. */
    GraphicsNativeSnapshot(std::vector<std::byte> payload,ViewportSnapshot viewport,RendererSnapshot renderer,
        OwnerInt32Snapshot scalar,ConfigCacheIdentity cache,std::vector<double> values)
        : Payload(std::move(payload)),Viewport(std::move(viewport)),Renderer(renderer),Scalar(scalar),Cache(cache),Values(std::move(values)) {}
};
}
