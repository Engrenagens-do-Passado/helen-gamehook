#pragma once
#include "LiveEventContract.h"
#include "LiveScalarGrant.h"
#include "LiveIniGrant.h"
#include "LivePersistentScalarGrant.h"
#include "LivePersistentInput.h"
#include "LiveOwnerGrant.h"
#include <optional>
#include <variant>
namespace helen::script {
/** @brief Immutable named event contract and independently installed target grant for one native operation. */
class LiveEventProfile final {
public:
    /** @brief Supported native grant alternatives; unknown kinds are errors, never fallback operations. */
    using Grant = std::variant<LiveScalarGrant, LiveIniGrant, LivePersistentScalarGrant, LiveOwnerGrant>;
    /** @brief Native callback identifier resolved before worker dispatch, not selected by output data. */
    const std::string Name;
    /** @brief Numeric identity and complete request/result shape admitted by the worker session. */
    const LiveEventContract Contract;
    /** @brief One fully initialized native resource approval, resolved before launch. */
    const Grant Target;
    /** @brief Present only for initialization-only scalar events; absence means an ordinary native callback event. */
    const std::optional<LivePersistentInput> Initialization;
    /** @brief Parses an exact event schema, bounded numeric contract and shape-compatible native grant. */
    explicit LiveEventProfile(const JsonValue& value);
private:
    /** @brief Selects only a supported explicit native grant tag and fully validates its descriptor. */
    static Grant ReadTarget(const JsonValue& value);
};
}
