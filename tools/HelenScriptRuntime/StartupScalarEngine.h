#pragma once
#include <chrono>
#include <string_view>
#include <quickjs.h>

namespace helen::script {
/** @brief Evaluates one startup-only numeric proposal in a fresh, bounded interpreter with no operating-system bindings. */
class StartupScalarEngine final {
public:
    /** @brief Requires bounded source, finite input and a live absolute deadline; returns only a finite primitive number or throws. */
    static double Evaluate(std::string_view source, double input, std::chrono::steady_clock::time_point deadline);
private:
    /** @brief Interrupts pure script execution at the invocation's original absolute deadline. */
    static int Interrupt(JSRuntime* runtime, void* opaque);
};
}
