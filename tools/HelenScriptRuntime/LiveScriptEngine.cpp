#include "LiveScriptEngine.h"
#include "ScopedScriptValue.h"
#include "ScriptDiagnostic.h"
#include "OperationDeadline.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {
/** @brief Checks a bounded source before evaluation, rejecting overlong UTF-8, surrogates and truncated code points. */
bool ValidSourceEncoding(std::string_view source) {
#ifdef _WIN32
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, source.data(), static_cast<int>(source.size()), nullptr, 0) != 0;
#else
    // The isolated process has no locale or loadable conversion modules.
    while (!source.empty()) {
        const auto lead = static_cast<unsigned char>(source.front());
        source.remove_prefix(1);
        if (lead < 0x80) { continue; }
        if (lead < 0xc2 || lead > 0xf4) { return false; }
        const std::size_t count = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        if (source.size() < count) { return false; }
        const auto second = static_cast<unsigned char>(source.front());
        if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
            (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second > 0x8f)) { return false; }
        for (std::size_t i = 0; i < count; ++i) {
            if ((static_cast<unsigned char>(source[i]) & 0xc0) != 0x80) { return false; }
        }
        source.remove_prefix(count);
    }
    return true;
#endif
}
}

namespace helen::script {
LiveScriptEngine::LiveScriptEngine() : Owner(std::this_thread::get_id()) {}

LiveScriptEngine::~LiveScriptEngine() {
    if (Context) {
        JS_SetContextOpaque(Context.get(), nullptr);
        JS_FreeValue(Context.get(), Callback);
    }
}

void LiveScriptEngine::RequireOwner() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Live interpreter requires its owner thread"); }
}

void LiveScriptEngine::SetDeadline(std::chrono::steady_clock::time_point deadline) {
    ActiveDeadline = std::min(deadline, std::chrono::steady_clock::now() + std::chrono::seconds(1));
    sandbox::OperationDeadline::Require(ActiveDeadline);
}

int LiveScriptEngine::Interrupt(JSRuntime*, void* opaque) {
    const auto& engine = *static_cast<const LiveScriptEngine*>(opaque);
    return std::chrono::steady_clock::now() >= engine.ActiveDeadline ? 1 : 0;
}

JSValue LiveScriptEngine::Register(JSContext* context, JSValueConst, int count, JSValueConst* arguments) {
    auto& engine = *static_cast<LiveScriptEngine*>(JS_GetContextOpaque(context));
    if (engine.State != Phase::Initializing || count != 1 || !JS_IsFunction(context, arguments[0]) ||
        !JS_IsUndefined(engine.Callback)) {
        engine.RegistrationRejected = true;
        return JS_ThrowTypeError(context, "onEvent requires exactly one callable registered once during initialization");
    }
    engine.Callback = JS_DupValue(context, arguments[0]);
    return JS_UNDEFINED;
}

void LiveScriptEngine::RequireValue(JSValueConst value, const char* phase) {
    if (JS_IsException(value)) { throw std::runtime_error(Diagnostics->Capture(phase)); }
}

void LiveScriptEngine::RequireSynchronous(JSValueConst value) {
    if (RegistrationRejected || JS_IsJobPending(Runtime.get()) ||
        JS_PromiseState(Context.get(), value) != JS_PROMISE_NOT_A_PROMISE) {
        throw std::invalid_argument("Live events require synchronous completion and valid one-time registration");
    }
}

void LiveScriptEngine::Initialize(std::string_view source, std::chrono::steady_clock::time_point deadline) {
    RequireOwner();
    try {
        if (State != Phase::Created) { throw std::logic_error("Live interpreter cannot be initialized again"); }
        State = Phase::Initializing;
        SetDeadline(deadline);
        if (source.empty() || source.size() > MaximumSourceSize || source.find('\0') != std::string_view::npos ||
            !ValidSourceEncoding(source)) {
            throw std::invalid_argument("Live source requires nonempty bounded UTF-8 without NUL");
        }
        const std::string ownedSource(source);
        Runtime.reset(JS_NewRuntime());
        if (!Runtime) { throw std::runtime_error("Live interpreter allocation failed"); }
        JS_SetMemoryLimit(Runtime.get(), 16 * 1024 * 1024);
        JS_SetMaxStackSize(Runtime.get(), 256 * 1024);
        JS_SetCanBlock(Runtime.get(), false);
        JS_SetInterruptHandler(Runtime.get(), Interrupt, this);
        Context.reset(JS_NewContext(Runtime.get()));
        if (!Context) { throw std::runtime_error("Live context allocation failed"); }
        Diagnostics = std::make_unique<sandbox::ScriptDiagnostic>(*Context);
        JS_SetContextOpaque(Context.get(), this);
        ScopedScriptValue host(*Context, JS_NewObject(Context.get()));
        RequireValue(host.Get(), "initialization");
        ScopedScriptValue registration(*Context, JS_NewCFunction(Context.get(), Register, "onEvent", 1));
        RequireValue(registration.Get(), "initialization");
        if (JS_DefinePropertyValueStr(Context.get(), host.Get(), "onEvent", registration.Release(), 0) < 0 ||
            JS_PreventExtensions(Context.get(), host.Get()) < 0) {
            throw std::runtime_error("Live host publication failed");
        }
        ScopedScriptValue global(*Context, JS_GetGlobalObject(Context.get()));
        RequireValue(global.Get(), "initialization");
        if (JS_DefinePropertyValueStr(Context.get(), global.Get(), "helen", host.Release(), 0) < 0) {
            throw std::runtime_error("Live global publication failed");
        }
        sandbox::OperationDeadline::Require(ActiveDeadline);
        ScopedScriptValue result(*Context, JS_Eval(Context.get(), ownedSource.c_str(), ownedSource.size(), "handler.js", JS_EVAL_TYPE_GLOBAL));
        RequireValue(result.Get(), "initialization");
        RequireSynchronous(result.Get());
        if (JS_IsUndefined(Callback)) { throw std::invalid_argument("Live script must register one event callback"); }
        sandbox::OperationDeadline::Require(ActiveDeadline);
        State = Phase::Ready;
    } catch (...) {
        State = Phase::Failed;
        throw;
    }
}

std::vector<double> LiveScriptEngine::Dispatch(std::uint32_t eventId, std::span<const double> values,
    std::chrono::steady_clock::time_point deadline) {
    RequireOwner();
    try {
        if (State != Phase::Ready) { throw std::logic_error("Live interpreter is not ready or has failed"); }
        State = Phase::Dispatching;
        SetDeadline(deadline);
        if (eventId == 0 || values.size() > MaximumValues) { throw std::invalid_argument("Invalid live event identifier or value count"); }
        for (const double value : values) {
            if (!std::isfinite(value)) { throw std::invalid_argument("Live input requires finite primitive numbers"); }
        }
        ScopedScriptValue input(*Context, JS_NewArray(Context.get()));
        RequireValue(input.Get(), "event-completion");
        for (std::uint32_t index = 0; index < values.size(); ++index) {
            if (JS_DefinePropertyValueUint32(Context.get(), input.Get(), index,
                JS_NewFloat64(Context.get(), values[index]), JS_PROP_C_W_E) < 0) {
                throw std::runtime_error("Live input publication failed");
            }
        }
        if (JS_FreezeObject(Context.get(), input.Get()) < 0) { throw std::runtime_error("Live input freeze failed"); }
        ScopedScriptValue identifier(*Context, JS_NewUint32(Context.get(), eventId));
        JSValueConst arguments[]{identifier.Get(), input.Get()};
        ScopedScriptValue result(*Context, JS_Call(Context.get(), Callback, JS_UNDEFINED, 2, arguments));
        RequireValue(result.Get(), "event-completion");
        RequireSynchronous(result.Get());
        if (!JS_IsArray(result.Get())) { throw std::invalid_argument("Live callback must return a dense numeric array"); }
        ScopedScriptValue length(*Context, JS_GetPropertyStr(Context.get(), result.Get(), "length"));
        RequireValue(length.Get(), "event-completion");
        std::uint32_t count = 0;
        if (!JS_IsNumber(length.Get()) || JS_ToUint32(Context.get(), &count, length.Get()) != 0 || count > MaximumValues) {
            throw std::invalid_argument("Live result exceeds its value count bound");
        }
        std::vector<double> output;
        output.reserve(count);
        for (std::uint32_t index = 0; index < count; ++index) {
            const JSAtom atom = JS_NewAtomUInt32(Context.get(), index);
            if (atom == JS_ATOM_NULL) { throw std::runtime_error("Live result index allocation failed"); }
            JSPropertyDescriptor descriptor{};
            const int found = JS_GetOwnProperty(Context.get(), &descriptor, result.Get(), atom);
            JS_FreeAtom(Context.get(), atom);
            if (found != 1) { throw std::invalid_argument("Live result must contain dense own numeric data properties"); }
            ScopedScriptValue value(*Context, descriptor.value);
            ScopedScriptValue getter(*Context, descriptor.getter);
            ScopedScriptValue setter(*Context, descriptor.setter);
            double number = 0;
            if ((descriptor.flags & JS_PROP_GETSET) != 0 || !JS_IsNumber(value.Get()) ||
                JS_ToFloat64(Context.get(), &number, value.Get()) != 0 || !std::isfinite(number)) {
                throw std::invalid_argument("Live result requires finite primitive numeric data properties");
            }
            output.push_back(number);
        }
        sandbox::OperationDeadline::Require(ActiveDeadline);
        State = Phase::Ready;
        return output;
    } catch (...) {
        State = Phase::Failed;
        throw;
    }
}
}
