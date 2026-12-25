#pragma once
#include "LiveEventProfile.h"
#include "LiveMenuProfile.h"
namespace helen::script {
/** @brief Native-installed live authority, independent from a pack's request and executable JavaScript bytes. */
class LiveScriptProfile final {
public:
    /** @brief Safe profile ID that must exactly match the requesting build's liveScripts entry. */
    const std::string Id;
    /** @brief Exclusive enabled pack owner allowed to request this worker and its grants. */
    const std::string PackId;
    /** @brief Fingerprint-selected build owner, checked again during native activation. */
    const std::string BuildId;
    /** @brief Normalized JavaScript asset path beneath the requesting pack root. */
    const std::string Source;
    /** @brief Normalized executable asset path beneath the installation's Helen root. */
    const std::string Worker;
    /** @brief Independently installed exact uppercase worker image digest, verified on a pinned file before launch. */
    const std::string WorkerSha256;
    /** @brief Preinstalled AppContainer identity; runtime must not create profiles or permissions. */
    const std::string ContainerName;
    /** @brief One to 32 unique named native operations and their explicit grants. */
    const std::vector<LiveEventProfile> Events;
    /** @brief Optional independently installed menu authority; absence exposes no callbacks through the generic menu bridge. */
    const std::optional<LiveMenuProfile> Menu;
    /** @brief Parses at most 65536 bytes of exact-schema native approval; no defaults or unknown capability kinds. */
    static LiveScriptProfile Parse(std::string_view json);
private:
    /** @brief Initializes all required authority before the profile can be published. */
    explicit LiveScriptProfile(const JsonValue& value);
    /** @brief Requires a bounded nonempty event set with unique numeric IDs and callback names. */
    static std::vector<LiveEventProfile> ReadEvents(const JsonValue& value);
};
}
