#pragma once
#include "NativeOperationOutcome.h"
#include <exception>
#include <stdexcept>
#include <string>
#include <utility>

namespace helen::script {
/** @brief Explicit native-operation failure crossing only the host supervisor boundary, never a worker/protocol failure. */
class NativeOperationFailure final : public std::runtime_error {
public:
    /** @brief Original exception remains available for producer-side diagnostics without losing its dynamic type. */
    const std::exception_ptr Cause;
    /** @brief Rejected means no mutation began; Locked means this native operation cannot safely mutate again. */
    const NativeOperationOutcome Outcome;
    /** @brief Requires an actual cause and a failure disposition while preserving an ordinary exception's diagnostic text. */
    NativeOperationFailure(std::exception_ptr cause, NativeOperationOutcome outcome)
        : std::runtime_error(Describe(cause)), Cause(std::move(cause)), Outcome(outcome) {
        if (Outcome != NativeOperationOutcome::Rejected && Outcome != NativeOperationOutcome::Locked) {
            throw std::invalid_argument("Native operation failure requires rejected or locked disposition");
        }
    }
private:
    /** @brief Formats only on the supervisor, retaining non-standard exceptions as a cause even when they have no text. */
    static std::string Describe(const std::exception_ptr& cause) {
        if (!cause) { throw std::invalid_argument("Native operation failure requires its original exception"); }
        try { std::rethrow_exception(cause); }
        catch (const std::exception& error) { return error.what(); }
        catch (...) { return "Native operation failed with a non-standard exception"; }
    }
};
}
