#pragma once
#include <chrono>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <thread>
#include <vector>
#include <quickjs.h>

namespace helen::sandbox { class ScriptDiagnostic; }

namespace helen::script {
/** @brief Retains one bounded worker-only interpreter; serial numeric events convey proposals, never native authority. */
class LiveScriptEngine final {
private:
    /** @brief Distinguishes unopened registration, active evaluation, usable state and permanent failure. */
    enum class Phase { Created, Initializing, Ready, Dispatching, Failed };
    /** @brief Limits one approved script bundle before parsing or allocating interpreter resources. */
    static constexpr std::size_t MaximumSourceSize = 65536;
    /** @brief Bounds both native inputs and script result vectors independently of script memory usage. */
    static constexpr std::uint32_t MaximumValues = 64;
    /** @brief Immutable worker thread identity; foreign entry fails before mutable state is inspected. */
    const std::thread::id Owner;
    /** @brief Runtime is allocated only during initialization and outlives every interpreter reference. */
    std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> Runtime{nullptr, JS_FreeRuntime};
    /** @brief Context is allocated during initialization and destroyed before its owning runtime. */
    std::unique_ptr<JSContext, decltype(&JS_FreeContext)> Context{nullptr, JS_FreeContext};
    /** @brief Pristine bounded diagnostic accessor is captured before supplied source executes. */
    std::unique_ptr<sandbox::ScriptDiagnostic> Diagnostics;
    /** @brief Retained event callback; undefined means registration has not succeeded. */
    JSValue Callback = JS_UNDEFINED;
    /** @brief Owner-thread lifecycle; no failure transitions back to Ready. */
    Phase State = Phase::Created;
    /** @brief Absolute capped deadline read by the interpreter interrupt callback. */
    std::chrono::steady_clock::time_point ActiveDeadline{};
    /** @brief Records invalid registration even if supplied JavaScript catches the thrown exception. */
    bool RegistrationRejected = false;

public:
    /** @brief Captures owner identity without executing source or allocating an interpreter. */
    LiveScriptEngine();
    /** @brief Releases callback and diagnostics before context/runtime; owner must destroy after serialized use ends. */
    ~LiveScriptEngine();
    /** @brief Interpreter references and callback identity have exactly one owner. */
    LiveScriptEngine(const LiveScriptEngine&) = delete;
    /** @brief Prevents replacing a live interpreter lifetime. */
    LiveScriptEngine& operator=(const LiveScriptEngine&) = delete;
    /** @brief Native callback opaque identity must retain a stable address. */
    LiveScriptEngine(LiveScriptEngine&&) = delete;
    /** @brief Moving a registered callback owner is forbidden. */
    LiveScriptEngine& operator=(LiveScriptEngine&&) = delete;
    /** @brief Initializes once on the owner thread; requires bounded UTF-8 and one synchronous event registration. */
    void Initialize(std::string_view source, std::chrono::steady_clock::time_point deadline);
    /** @brief Delivers one numeric event and copies a bounded finite proposal; any owner-thread error closes the instance. */
    std::vector<double> Dispatch(std::uint32_t eventId, std::span<const double> values,
        std::chrono::steady_clock::time_point deadline);

private:
    /** @brief Refuses foreign-thread calls without reading or writing interpreter lifecycle state. */
    void RequireOwner() const;
    /** @brief Sets a one-second maximum budget without extending the caller's absolute deadline. */
    void SetDeadline(std::chrono::steady_clock::time_point deadline);
    /** @brief Reports interpreter exceptions through the bounded, untrusted-data diagnostic format. */
    void RequireValue(JSValueConst value, const char* phase);
    /** @brief Rejects asynchronous completion, queued jobs and caught registration violations. */
    void RequireSynchronous(JSValueConst value);
    /** @brief Accepts exactly one callable while initialization registration is open. */
    static JSValue Register(JSContext* context, JSValueConst receiver, int count, JSValueConst* arguments);
    /** @brief Interrupts script execution at the active operation's absolute deadline. */
    static int Interrupt(JSRuntime* runtime, void* opaque);
};
}
