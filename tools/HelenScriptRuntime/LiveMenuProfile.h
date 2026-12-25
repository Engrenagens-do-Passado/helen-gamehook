#pragma once
#include "LiveMenuBinding.h"
#include "LiveEventProfile.h"
#include <span>

namespace helen::script {
/** @brief Independently approved callback names for one pack's numeric interface, with no implicit access to other profiles. */
class LiveMenuProfile final {
public:
    /** @brief Exact identity required on the requesting pack's external interface descriptor. */
    const std::string InterfaceId;
    /** @brief One to 64 unique native callback declarations, resolved before any worker or hook publication. */
    const std::vector<LiveMenuBinding> Bindings;
    /** @brief Validates exact schema, unique names and same-profile non-initialization submit targets. */
    LiveMenuProfile(const JsonValue& value, std::span<const LiveEventProfile> events);
private:
    /** @brief Reads the complete bounded callback list; rejects unknown events and startup-only authority exposure. */
    static std::vector<LiveMenuBinding> ReadBindings(const JsonValue& value, std::span<const LiveEventProfile> events);
};
}
