#include "StartupScalarEngine.h"
#include "ScopedScriptValue.h"
#include "ReadyEventDispatcher.h"
#include "ScriptDiagnostic.h"
#include "ScriptSourceEnvelope.h"
#include "OperationDeadline.h"
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

namespace helen::script {
int StartupScalarEngine::Interrupt(JSRuntime*, void* opaque) {
    const auto& deadline = *static_cast<const std::chrono::steady_clock::time_point*>(opaque);
    return std::chrono::steady_clock::now() >= deadline ? 1 : 0;
}

double StartupScalarEngine::Evaluate(std::string_view source, double input, std::chrono::steady_clock::time_point deadline) {
    sandbox::OperationDeadline::Require(deadline);
    if (!std::isfinite(input)) { throw std::invalid_argument("Startup script input must be finite"); }
    (void)sandbox::ScriptSourceEnvelope::Encode(source);
    const std::string ownedSource(source);
    std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> runtime(JS_NewRuntime(), JS_FreeRuntime);
    if (!runtime) { throw std::runtime_error("Startup interpreter allocation failed"); }
    JS_SetMemoryLimit(runtime.get(), 16 * 1024 * 1024);
    JS_SetMaxStackSize(runtime.get(), 256 * 1024);
    JS_SetCanBlock(runtime.get(), false);
    JS_SetInterruptHandler(runtime.get(), Interrupt, &deadline);
    std::unique_ptr<JSContext, decltype(&JS_FreeContext)> context(JS_NewContext(runtime.get()), JS_FreeContext);
    if (!context) { throw std::runtime_error("Startup context allocation failed"); }
    sandbox::ScriptDiagnostic diagnostics(*context);
    sandbox::ReadyEventDispatcher events(*context);
    ScopedScriptValue host(*context, JS_NewObject(context.get()));
    if (JS_IsException(host.Get())) { throw std::runtime_error("Startup host allocation failed"); }
    events.Attach(host.Get());
    if (JS_DefinePropertyValueStr(context.get(), host.Get(), "input", JS_NewFloat64(context.get(), input), 0) < 0 ||
        JS_PreventExtensions(context.get(), host.Get()) < 0) {
        throw std::runtime_error("Startup scalar input publication failed");
    }
    ScopedScriptValue global(*context, JS_GetGlobalObject(context.get()));
    if (JS_DefinePropertyValueStr(context.get(), global.Get(), "helen", host.Release(), 0) < 0) {
        throw std::runtime_error("Startup host publication failed");
    }
    sandbox::OperationDeadline::Require(deadline);
    ScopedScriptValue initial(*context, JS_Eval(context.get(), ownedSource.c_str(), ownedSource.size(), "handler.js", JS_EVAL_TYPE_GLOBAL));
    if (JS_IsException(initial.Get())) { throw std::runtime_error(diagnostics.Capture("initialization")); }
    sandbox::OperationDeadline::Require(deadline);
    ScopedScriptValue result(*context, events.Complete(initial.Get()));
    if (JS_IsException(result.Get())) { throw std::runtime_error(diagnostics.Capture("ready-completion")); }
    sandbox::OperationDeadline::Require(deadline);
    double number = 0.0;
    if (!JS_IsNumber(result.Get()) || JS_ToFloat64(context.get(), &number, result.Get()) != 0 || !std::isfinite(number)) {
        throw std::invalid_argument("Startup script must return a finite primitive number");
    }
    return number;
}
}
