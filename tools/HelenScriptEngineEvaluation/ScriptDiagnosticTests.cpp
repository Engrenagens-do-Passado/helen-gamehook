#include <windows.h>
#include <quickjs.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include "ScriptDiagnostic.h"

namespace {
/** @brief Exercises diagnostic capture against actual interpreter exceptions, including hostile object hooks. */
class ScriptDiagnosticTests final {
public:
    /** @brief Checks expected JSON fragments, strict size bounds and absence of error-formatting side effects. */
    static void Check(const char* source, const char* expected, bool location = false, const char* phase = "initialization", bool exhausted = false) {
        std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> runtime(JS_NewRuntime(), JS_FreeRuntime);
        if (!runtime) { throw std::runtime_error("Test runtime allocation failed"); }
        JS_SetMemoryLimit(runtime.get(), 16 * 1024 * 1024);
        std::unique_ptr<JSContext, decltype(&JS_FreeContext)> context(JS_NewContext(runtime.get()), JS_FreeContext);
        if (!context) { throw std::runtime_error("Test context allocation failed"); }
        helen::sandbox::ScriptDiagnostic diagnostics(*context);
        JSValue result = JS_Eval(context.get(), source, std::strlen(source), "handler.js", JS_EVAL_TYPE_GLOBAL);
        const bool failed = JS_IsException(result);
        JS_FreeValue(context.get(), result);
        if (!failed) { throw std::runtime_error("Fixture did not throw"); }
        if (exhausted) { JS_SetMemoryLimit(runtime.get(), 1); }
        const std::string json = diagnostics.Capture(phase);
        JS_SetMemoryLimit(runtime.get(), 16 * 1024 * 1024);
        if (json.size() > 4096 || json.find(expected) == std::string::npos ||
            json.find("\"trust\":\"untrusted-script-data\"") == std::string::npos ||
            (location && json.find("handler.js:1") == std::string::npos) || JS_HasException(context.get())) {
            throw std::runtime_error("Diagnostic lost context, escaped its bound or left an exception: " + json);
        }
        const char* checkSource = "typeof touched === 'undefined' || touched === 0";
        JSValue check = JS_Eval(context.get(), checkSource, std::strlen(checkSource), "check.js", JS_EVAL_TYPE_GLOBAL);
        const bool untouched = JS_IsBool(check) && JS_ToBool(context.get(), check) == 1;
        JS_FreeValue(context.get(), check);
        if (!untouched) { throw std::runtime_error("Diagnostic invoked script code"); }
        std::puts(json.c_str());
    }
};
}

/** @brief Runs trusted literal diagnostic fixtures with console-only failures and no external script loading. */
int main() {
    SetErrorMode(0x8003);
    try {
        ScriptDiagnosticTests::Check("throw Error('useful failure');", "\"message\":\"useful failure\"", true);
        ScriptDiagnosticTests::Check("throw 'quote\"\\n\\u0000\\u001b\\u00e9';", "quote\\\"\\u000a\\u0000\\u001b\\u00e9");
        ScriptDiagnosticTests::Check("throw 'x'.repeat(100000);", "\"truncated\":true");
        ScriptDiagnosticTests::Check("var touched=0; throw {toString(){touched++;return 'bad';}};", "\"message\":null");
        ScriptDiagnosticTests::Check("var touched=0; const e=Error(); Object.defineProperty(e,'message',{get(){touched++;return 'bad';}}); Object.defineProperty(e,'stack',{get(){touched++;return 'bad';}}); throw e;", "\"message\":null", true);
        ScriptDiagnosticTests::Check("var touched=0; Object.defineProperty(Error.prototype,'stack',{get(){touched++;return 'bad';}}); throw Error('safe');", "\"message\":\"safe\"", true);
        ScriptDiagnosticTests::Check("var touched=0; throw new Proxy(Error('hidden'),{get(){touched++;},getOwnPropertyDescriptor(){touched++;}});", "\"message\":null,\"stack\":null");
        ScriptDiagnosticTests::Check("throw 12;", "\"message\":null");
        ScriptDiagnosticTests::Check("throw Error('ready failure');", "\"phase\":\"ready-completion\"", true, "ready-completion");
        ScriptDiagnosticTests::Check("throw Error('event failure');", "\"phase\":\"event-completion\"", true, "event-completion");
        ScriptDiagnosticTests::Check("Error.prepareStackTrace=()=> '\\u0001'.repeat(100000); throw Error('\\u0002'.repeat(100000));", "\"truncated\":true");
        ScriptDiagnosticTests::Check("throw 'x'.repeat(127)+'\\ud83d\\ude00';", "\"truncated\":true");
        ScriptDiagnosticTests::Check("throw 'conversion needs memory';", "\"extractionFailed\":true", false, "initialization", true);
        std::puts("{\"suite\":\"ScriptDiagnostic\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SCRIPT_DIAGNOSTIC_FAILURE: %s\n", error.what());
        return 1;
    }
}
