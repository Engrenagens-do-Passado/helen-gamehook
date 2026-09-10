#pragma once
#include <quickjs.h>

namespace helen::sandbox {
/** @brief Owns a single ready callback until synchronous source initialization has completed successfully. */
class ReadyEventDispatcher final {
private:
    /** @brief Interpreter context must outlive the dispatcher and its retained script callback. */
    JSContext& Context;
    /** @brief Undefined denotes no registered handler; otherwise owns one retained callable value. */
    JSValue Callback = JS_UNDEFINED;
    /** @brief Becomes true before completion or callback entry, permanently closing registration and dispatch. */
    bool Closed = false;

public:
    /** @brief Claims unused context opaque state for native registration callbacks. */
    explicit ReadyEventDispatcher(JSContext& context);
    /** @brief Releases the retained function before context teardown and clears owned opaque state. */
    ~ReadyEventDispatcher();
    /** @brief Callback ownership and opaque identity cannot be duplicated. */
    ReadyEventDispatcher(const ReadyEventDispatcher&) = delete;
    /** @brief Prevents replacing live callback ownership. */
    ReadyEventDispatcher& operator=(const ReadyEventDispatcher&) = delete;
    /** @brief Keeps the address referenced by native registration callbacks stable. */
    ReadyEventDispatcher(ReadyEventDispatcher&&) = delete;
    /** @brief Prevents moving native callback identity. */
    ReadyEventDispatcher& operator=(ReadyEventDispatcher&&) = delete;
    /** @brief Publishes an immutable onReady method on the caller-owned host object. */
    void Attach(JSValueConst host);
    /** @brief Borrows initialization result and returns an owned completion value; closes even on failure. */
    JSValue Complete(JSValueConst initialization);

private:
    /** @brief Registers exactly one callable while initialization is open; script errors use engine exceptions. */
    static JSValue Register(JSContext* context, JSValueConst receiver, int count, JSValueConst* arguments);
};
}
