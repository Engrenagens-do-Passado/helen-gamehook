#pragma once
#include "LiveIniGrant.h"
#include "D3d9DisplayRequest.h"
#include <span>
#include <string_view>

namespace helen::script {
/** @brief Pack-owned native field-role policy connecting a complete validated proposal to payload and display services. */
class GraphicsTransactionPolicy final {
public:
    /** @brief Required immutable field approval must outlive this policy and its transaction. */
    const LiveIniGrant& Grant;
    /** @brief Exact native event handled by this graphics transaction. */
    const std::uint32_t EventId;
    /** @brief Approved directly writable payload fields, excluding scalar and trailing auxiliary state. */
    const std::uint32_t PayloadMask;
    /** @brief Direct fields permitted to trigger a derived auxiliary change. */
    const std::uint32_t DerivedTriggers;
    /** @brief Index of canonical fullscreen mode in the direct state. */
    const std::uint32_t FullscreenField;
    /** @brief Index of desired actual VSync in the direct state. */
    const std::uint32_t VsyncField;
    /** @brief Index of encoded sample count in the direct state. */
    const std::uint32_t SamplesField;
    /** @brief Index of separately owned scalar state. */
    const std::uint32_t ScalarField;
    /** @brief Index of positive target width. */
    const std::uint32_t WidthField;
    /** @brief Index of positive target height. */
    const std::uint32_t HeightField;
    /** @brief Parses exact bounded roles against native field authority without observing engine state. */
    static GraphicsTransactionPolicy Parse(std::string_view json,const LiveIniGrant& grant);
    /** @brief Requires complete valid encoded proposal domains/mask before extracting the bounded native display request. */
    D3d9DisplayRequest Display(std::span<const double> proposal) const;
private:
    /** @brief Stores approved roles and rejects ambiguous, readonly or incompatible field relationships. */
    GraphicsTransactionPolicy(const JsonValue& root,const LiveIniGrant& grant);
};
}
