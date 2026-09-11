#pragma once
#include <quickjs.h>
#include <string>
#include <array>

namespace helen::sandbox {
/** @brief Captures bounded untrusted exception data without calling script getters, proxies or coercion hooks. */
class ScriptDiagnostic final {
private:
    /** @brief Maximum encoded record size, including escaped text and fixed metadata. */
    static constexpr std::size_t Capacity = 4096;
    /** @brief Maximum retained message length in UTF-16 units before JSON escaping. */
    static constexpr std::size_t MessageLimit = 128;
    /** @brief Maximum retained native stack length in UTF-16 units before JSON escaping. */
    static constexpr std::size_t StackLimit = 384;
    /** @brief Required interpreter context; must outlive this capture service. */
    JSContext& Context;
    /** @brief Original native Error stack accessor retained before any supplied source executes. */
    JSValue StackGetter;
public:
    /** @brief Captures the pristine interpreter stack accessor; construct before evaluating any supplied source. */
    explicit ScriptDiagnostic(JSContext& context);
    /** @brief Releases the retained accessor while the required context is still alive. */
    ~ScriptDiagnostic();
    /** @brief Prevents duplicate ownership of the retained interpreter value. */
    ScriptDiagnostic(const ScriptDiagnostic&) = delete;
    /** @brief Prevents replacing capture state across interpreter contexts. */
    ScriptDiagnostic& operator=(const ScriptDiagnostic&) = delete;
    /** @brief Consumes the pending exception into one ASCII JSON record; phase must be a supported host-defined lifecycle stage. */
    std::string Capture(const char* phase);
private:
    /** @brief Reads only an Error object's own string data property; accessors and inherited properties are not evaluated. */
    static JSValue ReadOwnString(JSContext& context, JSValueConst error, const char* name, bool& failed);
    /** @brief Appends one capped JSON string or null, freeing conversion storage before returning; caller owns value. */
    static void AppendString(JSContext& context, JSValueConst value, std::size_t limit,
        std::array<char, Capacity>& output, std::size_t& offset, bool& truncated, bool& failed);
};
}
