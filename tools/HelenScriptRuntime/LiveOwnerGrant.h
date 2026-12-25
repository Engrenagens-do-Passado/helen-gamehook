#pragma once
#include <string>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Independently approved recipe name; grants neither addresses nor a worker-defined implementation. */
class LiveOwnerGrant final {
public:
    /** @brief Exact own-pack native registration identifier required before activation. */
    const std::string Recipe;
    /** @brief Parses only kind/recipe and rejects paths, extra members and unsupported tags. */
    explicit LiveOwnerGrant(const JsonValue& value);
};
}
