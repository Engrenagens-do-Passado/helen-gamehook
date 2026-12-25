#pragma once
#include "X86RefreshDefinition.h"
#include "RefreshRuntimeApi.h"
#include <HelenHook/BuildMatchDefinition.h>

namespace helen::script {
/** @brief Permanently installs one independently admitted refresh bridge during the real executable-entry initialization window. */
class HELEN_REFRESH_API X86RefreshStartupHook final {
public:
    /** @brief Validates executable compatibility and exact original code, pins native dependencies and commits one splice; failure never authorizes a retry or worker access. */
    static void Install(const X86RefreshDefinition& definition, const BuildMatchDefinition& match);
    /** @brief Requires a successfully committed matching bridge; preparation alone is insufficient. */
    static void RequireInstalled(const X86RefreshDefinition& definition);
private:
    /** @brief Compares a required explicit build match with the actual primary executable file, outside loader lock. */
    static void RequireExecutable(const BuildMatchDefinition& match);
};
}
