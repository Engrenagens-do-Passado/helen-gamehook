#pragma once
#include <string>
#include <string_view>

namespace helen {
class JsonValue;
/** @brief Host-installed startup authority, separate from executable script bytes and a pack's profile request. */
class StartupScriptProfile final {
public:
    /** @brief Stable host profile identifier requested by exactly one enabled pack. */
    std::string Id;
    /** @brief Only this enabled native pack may request the profile. */
    std::string PackId;
    /** @brief Only this fingerprint-selected pack build may use the profile. */
    std::string BuildId;
    /** @brief Required registered integer setting captured once before evaluation. */
    std::string InputConfigKey;
    /** @brief Required unpublished Helen-owned float32 slot; never chosen by the worker. */
    std::string RuntimeSlot;
    /** @brief Inclusive finite lower bound for both proposal and stored float32 value. */
    double Minimum;
    /** @brief Inclusive finite upper bound for both proposal and stored float32 value. */
    double Maximum;
    /** @brief Normalized relative script asset beneath the approved native pack root. */
    std::string Source;
    /** @brief Normalized relative executable beneath the host's helengamehook root. */
    std::string Worker;
    /** @brief Independently installed uppercase SHA-256 approval checked on the retained worker file. */
    std::string WorkerSha256;
    /** @brief Installation-owned AppContainer profile; runtime creates no profiles or file grants. */
    std::string ContainerName;
    /** @brief Parses a bounded exact-schema host document; missing/unknown fields and invalid authority are errors. */
    static StartupScriptProfile Parse(std::string_view json);
private:
    /** @brief Initializes every required field from a validated JSON object without inventing defaults. */
    explicit StartupScriptProfile(const JsonValue& root);
    /** @brief Reads a required nonempty bounded ASCII string without type coercion. */
    static std::string String(const JsonValue& root, std::string_view name);
    /** @brief Reads a required finite JSON number without a default or string conversion. */
    static double Number(const JsonValue& root, std::string_view name);
    /** @brief Rejects absolute, traversal, alternate-stream, device-name and ambiguous relative asset paths. */
    static void ValidateRelative(std::string_view path);
};
}
