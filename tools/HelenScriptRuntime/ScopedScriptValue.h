#pragma once
#include <quickjs.h>

namespace helen::script {
/** @brief Releases one owned interpreter value before its required context is destroyed. */
class ScopedScriptValue final {
private:
    /** @brief Required context that allocated the value and must outlive this scope. */
    JSContext& Context;
    /** @brief Owned value; becomes undefined only when ownership transfers to an engine API. */
    JSValue Value;
public:
    /** @brief Takes ownership without coercing or inspecting the supplied interpreter value. */
    ScopedScriptValue(JSContext& context, JSValue value) : Context(context), Value(value) {}
    /** @brief Releases the retained reference, including during native exception unwinding. */
    ~ScopedScriptValue() { JS_FreeValue(&Context, Value); }
    /** @brief Prevents two owners from freeing the same interpreter reference. */
    ScopedScriptValue(const ScopedScriptValue&) = delete;
    /** @brief Prohibits replacing ownership without first releasing the existing reference. */
    ScopedScriptValue& operator=(const ScopedScriptValue&) = delete;
    /** @brief Returns a borrowed reference which callers must not free or consume. */
    JSValueConst Get() const noexcept { return Value; }
    /** @brief Transfers the owned reference to an API that consumes values on both success and failure. */
    JSValue Release() noexcept {
        JSValue result = Value;
        Value = JS_UNDEFINED;
        return result;
    }
};
}
