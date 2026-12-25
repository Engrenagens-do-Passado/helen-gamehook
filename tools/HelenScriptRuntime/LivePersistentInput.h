#pragma once
#include <string>

namespace helen { class JsonValue; }
namespace helen::script {
/** @brief Initialization-only read authority for one own-pack persistent setting; exposes no path or write capability. */
class LivePersistentInput final {
public:
    /** @brief Exact declaration ID resolved natively inside the requesting pack. */
    const std::string Setting;
    /** @brief Requires exactly kind=persistent-ini and a safe setting identifier, rejecting unknown fields and coercion. */
    explicit LivePersistentInput(const JsonValue& value);
};
}
