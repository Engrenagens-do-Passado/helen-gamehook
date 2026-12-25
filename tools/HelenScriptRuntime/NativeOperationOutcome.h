#pragma once

namespace helen::script {
/** @brief Native disposition of one correlated operation, independent of worker process health. */
enum class NativeOperationOutcome {
    /** @brief Native verification succeeded and the result carries actual values or a verified edit receipt. */
    Succeeded,
    /** @brief Native preflight rejected the request without entering the mutation boundary. */
    Rejected,
    /** @brief Mutation integrity is uncertain or already locked; no further mutation is permitted for this operation lifetime. */
    Locked
};
}
