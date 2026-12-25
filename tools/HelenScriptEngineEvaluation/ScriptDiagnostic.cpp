#include "ScriptDiagnostic.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace helen::sandbox {
ScriptDiagnostic::ScriptDiagnostic(JSContext& context) : Context(context), StackGetter(JS_UNDEFINED) {
    JSValue error = JS_NewError(&Context);
    if (JS_IsException(error)) { throw std::runtime_error("Diagnostic initialization failed"); }
    JSValue prototype = JS_GetPrototype(&Context, error);
    JS_FreeValue(&Context, error);
    if (JS_IsException(prototype)) { throw std::runtime_error("Diagnostic prototype unavailable"); }
    const JSAtom atom = JS_NewAtom(&Context, "stack");
    JSPropertyDescriptor descriptor{};
    const int found = atom == JS_ATOM_NULL ? -1 : JS_GetOwnProperty(&Context, &descriptor, prototype, atom);
    JS_FreeAtom(&Context, atom);
    JS_FreeValue(&Context, prototype);
    if (found != 1) { throw std::runtime_error("Pristine diagnostic accessor unavailable"); }
    const bool callable = (descriptor.flags & JS_PROP_GETSET) != 0 && JS_IsFunction(&Context, descriptor.getter);
    if (callable) { StackGetter = JS_DupValue(&Context, descriptor.getter); }
    JS_FreeValue(&Context, descriptor.value);
    JS_FreeValue(&Context, descriptor.getter);
    JS_FreeValue(&Context, descriptor.setter);
    if (!callable) { throw std::runtime_error("Pristine diagnostic accessor is not callable"); }
}

ScriptDiagnostic::~ScriptDiagnostic() { JS_FreeValue(&Context, StackGetter); }

JSValue ScriptDiagnostic::ReadOwnString(JSContext& context, JSValueConst error, const char* name, bool& failed) {
    if (!JS_IsError(error)) { return JS_NULL; }
    const JSAtom atom = JS_NewAtom(&context, name);
    if (atom == JS_ATOM_NULL) {
        failed = true;
        JS_FreeValue(&context, JS_GetException(&context));
        return JS_NULL;
    }
    JSPropertyDescriptor descriptor{};
    const int found = JS_GetOwnProperty(&context, &descriptor, error, atom);
    JS_FreeAtom(&context, atom);
    if (found < 0) {
        failed = true;
        JS_FreeValue(&context, JS_GetException(&context));
        return JS_NULL;
    }
    if (found == 0) { return JS_NULL; }
    const JSValue value = (descriptor.flags & JS_PROP_GETSET) == 0 && JS_IsString(descriptor.value)
        ? JS_DupValue(&context, descriptor.value) : JS_NULL;
    JS_FreeValue(&context, descriptor.value);
    JS_FreeValue(&context, descriptor.getter);
    JS_FreeValue(&context, descriptor.setter);
    return value;
}

void ScriptDiagnostic::AppendString(JSContext& context, JSValueConst value, std::size_t limit,
    std::array<char, Capacity>& output, std::size_t& offset, bool& truncated, bool& failed) {
    std::size_t length = 0;
    const uint16_t* text = JS_IsString(value) ? JS_ToCStringLenUTF16(&context, &length, value) : nullptr;
    if (text == nullptr) {
        if (JS_IsString(value)) {
            failed = true;
            JS_FreeValue(&context, JS_GetException(&context));
        }
        std::memcpy(output.data() + offset, "null", 4);
        offset += 4;
        return;
    }
    std::size_t count = std::min(length, limit);
    // Never split a valid UTF-16 surrogate pair at the truncation boundary.
    if (count < length && count > 0 && text[count - 1] >= 0xd800 && text[count - 1] <= 0xdbff &&
        text[count] >= 0xdc00 && text[count] <= 0xdfff) { --count; }
    truncated = truncated || count < length;
    output[offset++] = '"';
    for (std::size_t index = 0; index < count; ++index) {
        const uint16_t unit = text[index];
        if (unit >= 0x20 && unit <= 0x7e && unit != '"' && unit != '\\') {
            output[offset++] = static_cast<char>(unit);
        } else if (unit == '"' || unit == '\\') {
            output[offset++] = '\\';
            output[offset++] = static_cast<char>(unit);
        } else {
            output[offset++] = '\\';
            output[offset++] = 'u';
            for (int shift = 12; shift >= 0; shift -= 4) { output[offset++] = "0123456789abcdef"[(unit >> shift) & 15]; }
        }
    }
    output[offset++] = '"';
    JS_FreeCStringUTF16(&context, text);
}

std::string ScriptDiagnostic::Capture(const char* phase) {
    static_assert(6 * (MessageLimit + StackLimit) + 256 < Capacity, "Escaped diagnostic exceeds the record budget");
    JSContext& context = Context;
    if (phase == nullptr || (std::strcmp(phase, "initialization") != 0 && std::strcmp(phase, "ready-completion") != 0 &&
        std::strcmp(phase, "event-completion") != 0)) {
        throw std::invalid_argument("Unsupported diagnostic phase");
    }
    if (!JS_HasException(&context)) { throw std::logic_error("Diagnostic capture requires a pending exception"); }
    JSValue error = JS_GetException(&context);
    bool failed = false;
    bool truncated = false;
    JSValue message = JS_IsString(error) ? JS_DupValue(&context, error) : ReadOwnString(context, error, "message", failed);
    JSValue stack = JS_IsError(error) ? JS_Call(&context, StackGetter, error, 0, nullptr) : JS_NULL;
    if (JS_IsException(stack)) {
        failed = true;
        JS_FreeValue(&context, JS_GetException(&context));
        stack = JS_NULL;
    }
    std::array<char, Capacity> output{};
    std::size_t offset = 0;
    AppendString(context, message, MessageLimit, output, offset, truncated, failed);
    std::memcpy(output.data() + offset, ",\"stack\":", 9);
    offset += 9;
    AppendString(context, stack, StackLimit, output, offset, truncated, failed);
    JS_FreeValue(&context, stack);
    JS_FreeValue(&context, message);
    JS_FreeValue(&context, error);
    return std::string("{\"schema\":1,\"kind\":\"script-error\",\"trust\":\"untrusted-script-data\",\"phase\":\"") + phase +
        "\",\"message\":" + std::string(output.data(), offset) + ",\"truncated\":" + (truncated ? "true" : "false") +
        ",\"extractionFailed\":" + (failed ? "true" : "false") + "}";
}
}
