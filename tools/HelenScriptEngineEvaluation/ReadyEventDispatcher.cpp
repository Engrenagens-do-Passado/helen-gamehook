#include "ReadyEventDispatcher.h"
#include <stdexcept>

namespace helen::sandbox {
ReadyEventDispatcher::ReadyEventDispatcher(JSContext& context) : Context(context) {
    if (JS_GetContextOpaque(&Context) != nullptr) { throw std::runtime_error("Context already owns native callback state"); }
    JS_SetContextOpaque(&Context, this);
}

ReadyEventDispatcher::~ReadyEventDispatcher() {
    JS_SetContextOpaque(&Context, nullptr);
    JS_FreeValue(&Context, Callback);
}

void ReadyEventDispatcher::Attach(JSValueConst host) {
    JSValue function = JS_NewCFunction(&Context, Register, "onReady", 1);
    if (JS_IsException(function)) { throw std::runtime_error("Ready registration allocation failed"); }
    if (JS_DefinePropertyValueStr(&Context, host, "onReady", function, 0) < 0) {
        throw std::runtime_error("Ready registration publication failed");
    }
}

JSValue ReadyEventDispatcher::Complete(JSValueConst initialization) {
    if (Closed) { return JS_ThrowTypeError(&Context, "Ready lifecycle already completed"); }
    Closed = true;
    if (JS_IsException(initialization)) { return JS_EXCEPTION; }
    if (JS_IsJobPending(JS_GetRuntime(&Context))) {
        return JS_ThrowTypeError(&Context, "Queued jobs are not supported by this synchronous proof");
    }
    JSValue result = JS_IsUndefined(Callback)
        ? JS_DupValue(&Context, initialization)
        : JS_Call(&Context, Callback, JS_UNDEFINED, 0, nullptr);
    if (JS_IsException(result)) { return result; }
    if (JS_PromiseState(&Context, result) != JS_PROMISE_NOT_A_PROMISE || JS_IsJobPending(JS_GetRuntime(&Context))) {
        JS_FreeValue(&Context, result);
        return JS_ThrowTypeError(&Context, "Asynchronous completion is not supported by this proof");
    }
    return result;
}

JSValue ReadyEventDispatcher::Register(JSContext* context, JSValueConst, int count, JSValueConst* arguments) {
    ReadyEventDispatcher& dispatcher = *static_cast<ReadyEventDispatcher*>(JS_GetContextOpaque(context));
    if (dispatcher.Closed) { return JS_ThrowTypeError(context, "Ready registration is closed"); }
    if (count != 1 || !JS_IsFunction(context, arguments[0])) {
        return JS_ThrowTypeError(context, "onReady requires exactly one callable");
    }
    if (!JS_IsUndefined(dispatcher.Callback)) { return JS_ThrowTypeError(context, "Ready callback already registered"); }
    dispatcher.Callback = JS_DupValue(context, arguments[0]);
    return JS_UNDEFINED;
}
}
