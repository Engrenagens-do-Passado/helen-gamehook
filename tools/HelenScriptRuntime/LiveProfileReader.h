#pragma once
#include "LiveNumberConstraint.h"
#include <HelenHook/JsonValue.h>
#include <string>
#include <vector>

namespace helen::script {
/** @brief Strict shared decoding for native-installed live approvals, without defaults or coercion. */
class LiveProfileReader final {
public:
    /** @brief Requires an object with exactly the expected number of members; required reads reject substituted unknown names. */
    static void Object(const JsonValue& value, std::size_t count);
    /** @brief Requires a named member without manufacturing absent data. */
    static const JsonValue& Member(const JsonValue& value, std::string_view name);
    /** @brief Reads nonempty printable ASCII text capped at 512 bytes. */
    static std::string Text(const JsonValue& value, std::string_view name);
    /** @brief Reads an ASCII identifier capped at 128 bytes with no path separators or initial dot. */
    static std::string Identifier(const JsonValue& value, std::string_view name);
    /** @brief Requires an actual finite JSON number. */
    static double Number(const JsonValue& value, std::string_view name);
    /** @brief Requires a finite integral value within inclusive bounds before callers narrow it. */
    static double Integer(const JsonValue& value, std::string_view name, double minimum, double maximum);
    /** @brief Requires a bounded array rather than treating missing/null as empty. */
    static const JsonValue::Array& Array(const JsonValue& value, std::string_view name, std::size_t maximum);
    /** @brief Decodes at most 64 exact numeric constraints with explicit Boolean integer-only policy. */
    static std::vector<LiveNumberConstraint> Constraints(const JsonValue& value, std::string_view name);
    /** @brief Rejects absolute, traversal, device, stream and ambiguous relative asset paths. */
    static void RelativePath(std::string_view path);
};
}
