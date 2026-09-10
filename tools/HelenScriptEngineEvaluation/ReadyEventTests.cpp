#include <windows.h>
#include <quickjs.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include "ReadyEventDispatcher.h"

namespace {
/** @brief Exercises native lifecycle ownership and rejection paths using only fixed trusted JavaScript literals. */
class ReadyEventTests final {
public:
    /** @brief Runs a source fixture with a fresh interpreter and verifies one completion plus repeat rejection. */
    static void Check(const char* source, bool success, bool unchanged = false) {
        std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> runtime(JS_NewRuntime(), JS_FreeRuntime);
        if (!runtime) { throw std::runtime_error("runtime allocation failed"); }
        std::unique_ptr<JSContext, decltype(&JS_FreeContext)> context(JS_NewContext(runtime.get()), JS_FreeContext);
        if (!context) { throw std::runtime_error("context allocation failed"); }
        helen::sandbox::ReadyEventDispatcher dispatcher(*context);
        JSValue host = JS_NewObject(context.get());
        dispatcher.Attach(host);
        JSValue global = JS_GetGlobalObject(context.get());
        const int published = JS_DefinePropertyValueStr(context.get(), global, "helen", host, 0);
        JS_FreeValue(context.get(), global);
        if (published < 0) { throw std::runtime_error("host publication failed"); }
        JSValue initial = JS_Eval(context.get(), source, std::strlen(source), "ready-fixture.js", JS_EVAL_TYPE_GLOBAL);
        JSValue result = dispatcher.Complete(initial);
        JS_FreeValue(context.get(), initial);
        double number = 0;
        const bool correct = success
            ? JS_IsNumber(result) && JS_ToFloat64(context.get(), &number, result) == 0 && number == 42.0
            : JS_IsException(result);
        JS_FreeValue(context.get(), result);
        if (!success) { JS_FreeValue(context.get(), JS_GetException(context.get())); }
        if (!correct) { throw std::runtime_error(source); }
        if (unchanged) {
            JSValue marker = JS_Eval(context.get(), "marker", 6, "ready-fixture.js", JS_EVAL_TYPE_GLOBAL);
            const bool zero = JS_IsNumber(marker) && JS_ToFloat64(context.get(), &number, marker) == 0 && number == 0.0;
            JS_FreeValue(context.get(), marker);
            if (!zero) { throw std::runtime_error("Failed initialization dispatched a callback"); }
        }
        JSValue repeated = dispatcher.Complete(JS_UNDEFINED);
        const bool rejected = JS_IsException(repeated);
        JS_FreeValue(context.get(), repeated);
        JS_FreeValue(context.get(), JS_GetException(context.get()));
        if (!rejected) { throw std::runtime_error("Repeated completion was accepted"); }
    }
};
}

/** @brief Runs bounded fixed lifecycle fixtures without OS dialogs or external script input. */
int main() {
    SetErrorMode(0x8003);
    try {
        ReadyEventTests::Check("helen.onReady(() => 42);", true);
        ReadyEventTests::Check("42;", true);
        ReadyEventTests::Check("helen.onReady();", false);
        ReadyEventTests::Check("helen.onReady(42);", false);
        ReadyEventTests::Check("helen.onReady(() => 42, 1);", false);
        ReadyEventTests::Check("helen.onReady(() => 42); helen.onReady(() => 42);", false);
        ReadyEventTests::Check("helen.onReady(() => { helen.onReady(() => 42); return 42; });", false);
        ReadyEventTests::Check("helen.onReady(() => { throw Error('callback failure'); });", false);
        ReadyEventTests::Check("var marker=0; helen.onReady(() => { marker++; return 42; }); throw Error('initialization failure');", false, true);
        ReadyEventTests::Check("helen.onReady(async () => 42);", false);
        ReadyEventTests::Check("helen.onReady(() => { Promise.resolve().then(() => 0); return 42; });", false);
        ReadyEventTests::Check("var marker=0; helen.onReady(() => { marker++; return 42; }); Promise.resolve().then(() => 0);", false, true);
        ReadyEventTests::Check("'use strict'; helen.onReady = () => 42;", false);
        std::puts("{\"suite\":\"ReadyEvent\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "READY_EVENT_FAILURE: %s\n", error.what());
        return 1;
    }
}
