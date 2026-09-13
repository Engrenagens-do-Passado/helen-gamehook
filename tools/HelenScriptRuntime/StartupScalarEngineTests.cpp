#include "StartupScalarEngine.h"
#include <windows.h>
#include <chrono>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
/** @brief Exercises the actual worker interpreter without substituting a fake JavaScript evaluator. */
class StartupScalarEngineTests final {
public:
    /** @brief Fails the console test at the named violated scalar-evaluation invariant. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires evaluation failure, optionally checking bounded exception source data. */
    static void Reject(std::string_view source, double input = 1.0, const char* diagnostic = "") {
        bool rejected = false;
        try {
            (void)helen::script::StartupScalarEngine::Evaluate(source, input,
                std::chrono::steady_clock::now() + std::chrono::milliseconds(100));
        } catch (const std::exception& error) {
            rejected = std::string(error.what()).find(diagnostic) != std::string::npos;
        }
        Require(rejected, "Invalid scalar script was accepted or lost its diagnostic");
    }
    /** @brief Checks mapping, scalar-only authority, invalid types, engine exceptions and execution limits. */
    static void Run() {
        const double result = helen::script::StartupScalarEngine::Evaluate(
            "helen.onReady(() => [1, 1.5, 2, 4, 6, 8][helen.input]);", 3.0,
            std::chrono::steady_clock::now() + std::chrono::seconds(1));
        Require(result == 4.0, "Startup callback did not map its supplied scalar input");
        const double surface = helen::script::StartupScalarEngine::Evaluate(
            "helen.onReady(() => Object.keys(helen).length === 0 && "
            "typeof helen.readSnapshot === 'undefined' && typeof process === 'undefined' && "
            "typeof require === 'undefined' && typeof std === 'undefined' && typeof os === 'undefined' ? helen.input : -1);",
            7.0, std::chrono::steady_clock::now() + std::chrono::seconds(1));
        Require(surface == 7.0, "Unexpected worker API or wrong immutable input");
        Reject("helen.onReady(() => '4');");
        Reject("helen.onReady(() => ({ valueOf() { throw Error('coerced'); } }));", 1.0, "finite primitive number");
        Reject("helen.onReady(() => NaN);");
        Reject("helen.onReady(() => Infinity);");
        Reject("helen.onReady(() => -Infinity);");
        Reject("helen.onReady(() => 4n);");
        Reject("helen.onReady(async () => 4);");
        Reject("helen.onReady(() => { Promise.resolve().then(() => 1); return 4; });");
        Reject("throw Error('startup failed');", 1.0, "startup failed");
        Reject("helen.onReady(() => { throw Error('callback failed'); });", 1.0, "handler.js:1");
        Reject("helen.onReady(() => { while(true) {} });");
        Reject("while(true) {}");
        Reject("'use strict'; helen.input = 3; helen.onReady(() => helen.input);");
        Reject("helen.onReady(() => 1); helen.onReady(() => 2);");
        Reject("helen.onReady(() => 1);", std::numeric_limits<double>::quiet_NaN());
        Reject("helen.onReady(() => 1);", std::numeric_limits<double>::infinity());
        Reject("");
        Reject(std::string(4096, ' '));
        bool expired = false;
        try {
            (void)helen::script::StartupScalarEngine::Evaluate("1", 1.0, std::chrono::steady_clock::now());
        } catch (const std::exception&) { expired = true; }
        Require(expired, "Expired startup evaluation was accepted");
    }
};
}

/** @brief Runs deterministic interpreter tests with all crash reporting confined to console output. */
int main() {
    SetErrorMode(0x8003);
    try {
        StartupScalarEngineTests::Run();
        std::puts("{\"suite\":\"StartupScalarEngine\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "STARTUP_ENGINE_FAILURE: %s\n", error.what());
        return 1;
    }
}
