#include <windows.h>
#include <quickjs.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <optional>
#include "ScriptCapabilityClient.h"
#include "SourceEnvelopeError.h"
#include "ReadyEventDispatcher.h"
#include "ScriptInvocationContext.h"
#include "ScriptDiagnostic.h"

namespace {
/** @brief Owns a bounded interpreter; external proof source is evaluated only through the LPAC-gated bridge path. */
class EngineEvaluation final {
private:
    /** @brief Runtime owner outlives its context and all script values. */
    std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> Runtime{nullptr, JS_FreeRuntime};
    /** @brief Context owner is destroyed before the runtime. */
    std::unique_ptr<JSContext, decltype(&JS_FreeContext)> Context{nullptr, JS_FreeContext};
    /** @brief Retains pristine native diagnostic accessors and is destroyed before its interpreter context. */
    std::unique_ptr<helen::sandbox::ScriptDiagnostic> Diagnostics;
    /** @brief Monotonic execution deadline, reset immediately before evaluation. */
    std::chrono::steady_clock::time_point Deadline;
    /** @brief Records that the host deadline, rather than a script throw, interrupted evaluation. */
    bool Interrupted = false;
    /** @brief Present only when the current evaluation produced a structured script failure. */
    std::optional<std::string> LastDiagnostic;

public:
    /** @brief Allocates an independent runtime/context and fails explicitly if initialization fails. */
    EngineEvaluation() {
        Runtime.reset(JS_NewRuntime());
        if (!Runtime) { throw std::runtime_error("runtime allocation failed"); }
        JS_SetMemoryLimit(Runtime.get(), 16 * 1024 * 1024);
        JS_SetMaxStackSize(Runtime.get(), 256 * 1024);
        JS_SetCanBlock(Runtime.get(), false);
        JS_SetInterruptHandler(Runtime.get(), Interrupt, this);
        Context.reset(JS_NewContext(Runtime.get()));
        if (!Context) { throw std::runtime_error("context allocation failed"); }
        Diagnostics = std::make_unique<helen::sandbox::ScriptDiagnostic>(*Context);
    }

    /** @brief Prevents duplicate ownership of the runtime and context. */
    EngineEvaluation(const EngineEvaluation&) = delete;
    /** @brief Prevents replacing an interpreter that owns live native callbacks. */
    EngineEvaluation& operator=(const EngineEvaluation&) = delete;
    /** @brief Keeps the address stored in interrupt/context callbacks stable for the runtime lifetime. */
    EngineEvaluation(EngineEvaluation&&) = delete;
    /** @brief Prohibits moving callback ownership to another object address. */
    EngineEvaluation& operator=(EngineEvaluation&&) = delete;

    /** @brief Requires an exact integer result without coercing a non-number return value. */
    void ExpectInteger(const char* name, const char* source, int expected, int milliseconds = 100,
        helen::sandbox::ReadyEventDispatcher* events = nullptr) {
        JSValue value = Evaluate(source, milliseconds, events);
        if (LastDiagnostic.has_value()) { std::fprintf(stderr, "SCRIPT_DIAGNOSTIC: %s\n", LastDiagnostic->c_str()); }
        double actual = 0;
        const bool passed = JS_IsNumber(value) && JS_ToFloat64(Context.get(), &actual, value) == 0 && actual == static_cast<double>(expected);
        JS_FreeValue(Context.get(), value);
        Require(passed, name);
    }

    /** @brief Requires an exception and optionally a host interruption or source filename in its stack. */
    void ExpectException(const char* name, const char* source, bool interruption, bool sourceLocation = false) {
        JSValue value = Evaluate(source);
        const bool exception = JS_IsException(value);
        JS_FreeValue(Context.get(), value);
        bool locationFound = !sourceLocation;
        if (exception) {
            JSValue error = JS_GetException(Context.get());
            if (sourceLocation) {
                JSValue stack = JS_GetPropertyStr(Context.get(), error, "stack");
                const char* text = JS_ToCString(Context.get(), stack);
                locationFound = text != nullptr && std::strstr(text, "fixture.js") != nullptr;
                JS_FreeCString(Context.get(), text);
                JS_FreeValue(Context.get(), stack);
            }
            JS_FreeValue(Context.get(), error);
        }
        Require(exception && Interrupted == interruption && locationFound, name);
    }

    /** @brief Exposes only a one-shot read of the existing proof capability, then tests its authority bounds. */
    void ExpectReadOnlyBridge(helen::sandbox::ScriptCapabilityClient& client) {
        helen::sandbox::ScriptInvocationContext invocation{client, Deadline};
        JS_SetRuntimeOpaque(Runtime.get(), &invocation);
        helen::sandbox::ReadyEventDispatcher events(*Context);
        JSValue host = JS_NewObject(Context.get());
        if (JS_IsException(host)) { throw std::runtime_error("Host object allocation failed"); }
        try { events.Attach(host); }
        catch (...) { JS_FreeValue(Context.get(), host); throw; }
        JSValue function = JS_NewCFunction(Context.get(), ReadSnapshot, "readSnapshot", 0);
        if (JS_IsException(function)) {
            JS_FreeValue(Context.get(), host);
            throw std::runtime_error("Host function allocation failed");
        }
        if (JS_DefinePropertyValueStr(Context.get(), host, "readSnapshot", function, 0) < 0 ||
            JS_PreventExtensions(Context.get(), host) < 0) {
            JS_FreeValue(Context.get(), host);
            throw std::runtime_error("Host method definition failed");
        }
        JSValue global = JS_GetGlobalObject(Context.get());
        const int defined = JS_DefinePropertyValueStr(Context.get(), global, "helen", host, 0);
        JS_FreeValue(Context.get(), global);
        if (defined < 0) { throw std::runtime_error("Host binding publication failed"); }
        JSValue result = Evaluate(client.GetSource().c_str(), 8000, &events, "handler.js");
        double number = 0;
        const bool passed = JS_IsNumber(result) && JS_ToFloat64(Context.get(), &number, result) == 0 && number == 42.0;
        const bool exception = JS_IsException(result);
        JS_FreeValue(Context.get(), result);
        if (exception) { JS_FreeValue(Context.get(), JS_GetException(Context.get())); }
        if (passed) {
            client.Complete({});
        } else if (LastDiagnostic.has_value()) {
            client.Complete(*LastDiagnostic);
        } else if (exception) {
            throw std::logic_error("Script exception did not produce a diagnostic");
        } else {
            client.Complete("{\"schema\":1,\"kind\":\"script-result-error\",\"trust\":\"untrusted-script-data\",\"phase\":\"validation\",\"message\":\"Expected fixture result 42\"}");
        }
        Require(passed, "read-only-bridge");
    }

    /** @brief Proves ready callback execution retains the same engine interruption policy as top-level source. */
    void ExpectReadyInterruption() {
        helen::sandbox::ReadyEventDispatcher events(*Context);
        JSValue host = JS_NewObject(Context.get());
        if (JS_IsException(host)) { throw std::runtime_error("Host object allocation failed"); }
        try { events.Attach(host); }
        catch (...) { JS_FreeValue(Context.get(), host); throw; }
        JSValue global = JS_GetGlobalObject(Context.get());
        const int defined = JS_DefinePropertyValueStr(Context.get(), global, "helen", host, 0);
        JS_FreeValue(Context.get(), global);
        if (defined < 0) { throw std::runtime_error("Host binding publication failed"); }
        JSValue value = Evaluate("helen.onReady(() => { while (true) {} });", 100, &events);
        const bool passed = JS_IsException(value) && Interrupted;
        JS_FreeValue(Context.get(), value);
        if (JS_IsException(value)) { JS_FreeValue(Context.get(), JS_GetException(Context.get())); }
        Require(passed, "ready-loop");
    }

    /** @brief Reproduces a native callback returning after the interpreter's budget without another interrupt poll. */
    void ExpectNativeDeadline(bool ready) {
        helen::sandbox::ReadyEventDispatcher events(*Context);
        JSValue global = JS_GetGlobalObject(Context.get());
        JSValue host = JS_NewObject(Context.get());
        if (JS_IsException(host)) { JS_FreeValue(Context.get(), global); throw std::runtime_error("Delay host allocation failed"); }
        try { events.Attach(host); }
        catch (...) { JS_FreeValue(Context.get(), host); JS_FreeValue(Context.get(), global); throw; }
        const int hostDefined = JS_DefinePropertyValueStr(Context.get(), global, "helen", host, 0);
        const int defined = JS_DefinePropertyValueStr(Context.get(), global, "proofDelay",
            JS_NewCFunction(Context.get(), DelayedResult, "proofDelay", 0), 0);
        JS_FreeValue(Context.get(), global);
        if (defined < 0 || hostDefined < 0) { throw std::runtime_error("Delay fixture publication failed"); }
        JSValue value = Evaluate(ready ? "helen.onReady(() => proofDelay());" : "proofDelay();", 10, ready ? &events : nullptr);
        const bool exception = JS_IsException(value);
        JS_FreeValue(Context.get(), value);
        if (exception) { JS_FreeValue(Context.get(), JS_GetException(Context.get())); }
        Require(exception && Interrupted, ready ? "ready-native-deadline" : "native-deadline");
    }

    /** @brief Requires useful, phase-specific diagnostics from the actual evaluation path without consuming its exception. */
    void ExpectDiagnostic(bool ready) {
        helen::sandbox::ReadyEventDispatcher events(*Context);
        JSValue host = JS_NewObject(Context.get());
        if (JS_IsException(host)) { throw std::runtime_error("Diagnostic host allocation failed"); }
        try { events.Attach(host); }
        catch (...) { JS_FreeValue(Context.get(), host); throw; }
        JSValue global = JS_GetGlobalObject(Context.get());
        const int published = JS_DefinePropertyValueStr(Context.get(), global, "helen", host, 0);
        JS_FreeValue(Context.get(), global);
        if (published < 0) { throw std::runtime_error("Diagnostic host publication failed"); }
        JSValue result = Evaluate(ready ? "helen.onReady(() => { throw Error('useful failure'); });" : "throw Error('useful failure');", 100, &events);
        bool correct = JS_IsException(result) && JS_HasException(Context.get()) && LastDiagnostic.has_value() &&
            LastDiagnostic->find("useful failure") != std::string::npos && LastDiagnostic->find("fixture.js:1") != std::string::npos &&
            LastDiagnostic->find(ready ? "\"phase\":\"ready-completion\"" : "\"phase\":\"initialization\"") != std::string::npos;
        JS_FreeValue(Context.get(), result);
        JSValue error = JS_GetException(Context.get());
        JSValue message = JS_GetPropertyStr(Context.get(), error, "message");
        const char* text = JS_IsString(message) ? JS_ToCString(Context.get(), message) : nullptr;
        correct = correct && text != nullptr && std::strcmp(text, "useful failure") == 0;
        JS_FreeCString(Context.get(), text);
        JS_FreeValue(Context.get(), message);
        JS_FreeValue(Context.get(), error);
        Require(correct, ready ? "ready-diagnostic" : "initialization-diagnostic");
    }

private:
    /** @brief Fixed trusted test callback only; never published to supplied scripts or given a user-selected delay. */
    static JSValue DelayedResult(JSContext* context, JSValueConst, int, JSValueConst*) {
        Sleep(30);
        return JS_NewInt32(context, 42);
    }

    /** @brief Captures a diagnostic while restoring the identical pending exception, including interruption state. */
    void CaptureFailure(const char* phase) {
        JSValue error = JS_GetException(Context.get());
        JS_Throw(Context.get(), JS_DupValue(Context.get(), error));
        try { LastDiagnostic = Diagnostics->Capture(phase); }
        catch (...) { JS_Throw(Context.get(), error); throw; }
        JS_Throw(Context.get(), error);
    }

    /** @brief Runs initialization and optional ready dispatch under one deadline; caller owns the returned value. */
    JSValue Evaluate(const char* source, int milliseconds = 100, helen::sandbox::ReadyEventDispatcher* events = nullptr, const char* sourceName = "fixture.js") {
        Deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(milliseconds);
        Interrupted = false;
        LastDiagnostic.reset();
        JSValue initial = ValidateDeadline(JS_Eval(Context.get(), source, std::strlen(source), sourceName, JS_EVAL_TYPE_GLOBAL));
        const bool initializationFailed = JS_IsException(initial);
        if (initializationFailed) { CaptureFailure("initialization"); }
        if (events == nullptr) { return initial; }
        JSValue result = events->Complete(initial);
        JS_FreeValue(Context.get(), initial);
        result = ValidateDeadline(result);
        if (!initializationFailed && JS_IsException(result)) { CaptureFailure("ready-completion"); }
        return result;
    }

    /** @brief Consumes an owned result and refuses late success even when native work bypassed interrupt polling. */
    JSValue ValidateDeadline(JSValue value) {
        if (std::chrono::steady_clock::now() < Deadline) { return value; }
        Interrupted = true;
        if (JS_IsException(value)) { JS_FreeValue(Context.get(), JS_GetException(Context.get())); }
        JS_FreeValue(Context.get(), value);
        return JS_ThrowInternalError(Context.get(), "Execution deadline expired");
    }

    /** @brief Worker-thread-only callback; rejects script parameters and repeats before authenticated bounded IPC. */
    static JSValue ReadSnapshot(JSContext* context, JSValueConst, int argc, JSValueConst*) {
        if (argc != 0) { return JS_ThrowTypeError(context, "readSnapshot accepts no arguments"); }
        helen::sandbox::ScriptInvocationContext& invocation = *static_cast<helen::sandbox::ScriptInvocationContext*>(JS_GetRuntimeOpaque(JS_GetRuntime(context)));
        try {
            return JS_NewUint32(context, invocation.Client.ReadSnapshot(invocation.Deadline));
        } catch (const std::exception&) {
            return JS_ThrowInternalError(context, "Capability request failed");
        } catch (...) {
            return JS_ThrowInternalError(context, "Native bridge failed");
        }
    }

    /** @brief Interrupts engine execution once its wall-clock budget expires; never calls host services. */
    static int Interrupt(JSRuntime*, void* opaque) {
        EngineEvaluation& evaluation = *static_cast<EngineEvaluation*>(opaque);
        evaluation.Interrupted = std::chrono::steady_clock::now() >= evaluation.Deadline;
        return evaluation.Interrupted ? 1 : 0;
    }

    /** @brief Emits fixed-name machine-readable evidence or throws for a failed fixture. */
    static void Require(bool passed, const char* name) {
        std::printf("{\"case\":\"%s\",\"outcome\":\"%s\"}\n", name, passed ? "Pass" : "Fail");
        std::fflush(stdout);
        if (!passed) { throw std::runtime_error(name); }
    }
};
}

/** @brief Runs trusted engine fixtures only, with Windows crash dialogs disabled and console-only errors. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        EngineEvaluation().ExpectInteger("modern", "({ value: 40 })?.value + 2", 42);
        EngineEvaluation().ExpectInteger("ambient", "['process','require','fetch','std','os'].filter(k => typeof globalThis[k] !== 'undefined').length", 0);
        EngineEvaluation().ExpectException("source-location", "throw new Error('fixture failure');", false, true);
        EngineEvaluation().ExpectException("memory", "new ArrayBuffer(64 * 1024 * 1024)", false);
        EngineEvaluation().ExpectException("stack", "function recurse(){return recurse()+1;} recurse();", false);
        EngineEvaluation().ExpectException("loop", "while (true) {}", true);
        EngineEvaluation().ExpectReadyInterruption();
        EngineEvaluation().ExpectNativeDeadline(false);
        EngineEvaluation().ExpectNativeDeadline(true);
        EngineEvaluation().ExpectDiagnostic(false);
        EngineEvaluation().ExpectDiagnostic(true);
        if (argc > 1) {
            if (argc != 2) { throw std::invalid_argument("Unexpected fixture arguments"); }
            helen::sandbox::ScriptCapabilityClient client(argv[1]);
            EngineEvaluation().ExpectReadOnlyBridge(client);
        }
        return 0;
    } catch (const helen::sandbox::SourceEnvelopeError& error) {
        std::fprintf(stderr, "SOURCE_REJECTED: %s\n", error.what());
        return 45;
    } catch (const std::system_error& error) {
        std::fprintf(stderr, "NATIVE_SOURCE_FAILURE: %s\n", error.what());
        return 1000 + error.code().value();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "ENGINE_EVALUATION_FAILURE: %s\n", error.what());
        return 1;
    }
}
