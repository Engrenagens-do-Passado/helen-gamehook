#pragma once
#include <HelenHook/JsonValue.h>
#include <string>
#include <optional>
#include <cstdint>

namespace helen::script {
/** @brief One independently installed numeric menu callback; targets are native identifiers, never script-supplied pointers. */
class LiveMenuBinding final {
public:
    /** @brief Supported nonwaiting menu operations; unknown schema tags never fall back to another operation. */
    enum class Operation {
        /** @brief Reads one native-owned float32 scalar without dispatching a worker event. */
        ReadScalar,
        /** @brief Reads a fixed native field from an explicitly readable own-pack recipe without submitting to the worker. */
        ReadOwnerState,
        /** @brief Captures a fixed native-owned catalog and returns its bounded numeric value count. */
        CaptureOwnerCatalog,
        /** @brief Reads one checked index from a previously captured fixed native catalog. */
        ReadOwnerCatalog,
        /** @brief Enqueues an explicitly approved ordinary event using its existing numeric contract. */
        Submit,
        /** @brief Observes this session's menu operation without waiting or consuming unrelated native work. */
        Status,
        /** @brief Revokes this session's context without undoing already admitted native mutations. */
        Cancel
    };
    /** @brief Exact case-sensitive external callback name claimed by this approval. */
    const std::string Name;
    /** @brief Explicit operation determines target ownership and the exact accepted schema. */
    const Operation Kind;
    /** @brief Required slot/event for read/submit; explicitly absent for session-local status/cancel. */
    const std::optional<std::string> Target;
    /** @brief Fixed scalar-field or catalog identity exists only for native recipe reads; script arguments cannot select it. */
    const std::optional<std::uint32_t> Field;
    /** @brief Requires the operation's exact schema and bounded identifiers, rejecting arbitrary native calls. */
    explicit LiveMenuBinding(const JsonValue& value);
    /** @brief Identifies operations requiring one explicitly owned recipe and a fixed native field/catalog identifier. */
    static bool UsesOwnerRecipe(Operation kind) noexcept;
private:
    /** @brief Decodes only explicitly supported numeric menu operations. */
    static Operation ReadKind(const JsonValue& value);
    /** @brief Reads required authority only for targeted operations; forbids extra fields for session operations. */
    static std::optional<std::string> ReadTarget(const JsonValue& value, Operation kind);
};
}
