#include <windows.h>
#include <cstdio>
#include <exception>

/** @brief Runs generic command coverage against the production library without the archived game backend. */
void RunGenericCommandExecutorTests();
/** @brief Verifies that required dynamic-provider ownership is resolved before a coordinator can start. */
void RunGenericProviderAdmissionTests();
/** @brief Preserves the existing generic startup, observer transaction and dynamic forwarding regression suite. */
void RunBuildRuntimeCoordinatorTests();
/** @brief Preserves external callback routing and transactional config rollback coverage. */
void RunExternalBindingServiceTests();
/** @brief Reports native fixture failures only on stderr, never in a Windows exception dialog. */
int main() {
    SetErrorMode(0x8003);
    try {
        RunGenericCommandExecutorTests(); RunGenericProviderAdmissionTests();
        RunBuildRuntimeCoordinatorTests(); RunExternalBindingServiceTests();
        std::puts("GENERIC_CORE_COMMANDS_PASS"); return 0;
    }
    catch (const std::exception& error) { std::fprintf(stderr,"%s\n",error.what()); return 1; }
}
