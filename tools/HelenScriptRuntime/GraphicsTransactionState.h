#pragma once
#include "GraphicsNativeSnapshot.h"
#include "SessionConfigSnapshot.h"
#include "NativeEventPacket.h"
#include "D3d9DisplayRequest.h"
#include <HelenHook/IniValueEdit.h>
#include <optional>

namespace helen::script {
/** @brief Owned preflight products and native identities retained until a complete graphics transaction publishes or fails. */
class GraphicsTransactionState final {
public:
    /** @brief Original native event identity is preserved through verified publication. */
    const NativeEventPacket Request;
    /** @brief Authorized session/cache/file identity and original byte baseline. */
    const SessionConfigSnapshot Session;
    /** @brief Complete pre-mutation settings and actual display/native identities. */
    const GraphicsNativeSnapshot Before;
    /** @brief Complete validated encoded proposal including its exact change mask. */
    const std::vector<double> Proposal;
    /** @brief Complete selected payload copy preserves every unselected byte. */
    const std::vector<std::byte> Incoming;
    /** @brief Fixed-key session edits validated against the original request. */
    const std::vector<helen::IniValueEdit> Edits;
    /** @brief Bounded explicit display target derived from approved field roles. */
    const D3d9DisplayRequest Display;
    /** @brief Absent until complete native final verification succeeds. */
    std::optional<GraphicsNativeSnapshot> Verified;
    /** @brief Retains only already validated preflight products without engine calls or writes. */
    GraphicsTransactionState(const NativeEventPacket& request,SessionConfigSnapshot session,GraphicsNativeSnapshot before,
        std::vector<double> proposal,std::vector<std::byte> incoming,std::vector<helen::IniValueEdit> edits,D3d9DisplayRequest display)
        : Request(request),Session(std::move(session)),Before(std::move(before)),Proposal(std::move(proposal)),Incoming(std::move(incoming)),
          Edits(std::move(edits)),Display(display) {}
};
}
