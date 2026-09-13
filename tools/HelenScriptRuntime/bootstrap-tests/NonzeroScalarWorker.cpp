#include "ScalarSessionClient.h"
#include <windows.h>
#include <cstdio>
#include <exception>

/** @brief Adversarial test worker: sends an otherwise valid authenticated result, then deliberately exits unsuccessfully. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    if (count != 2) { return 2; }
    try {
        helen::script::ScalarSessionClient client(arguments[1]);
        client.Complete(4.0);
        return 7;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "NONZERO_WORKER_SETUP_FAILURE: %s\n", error.what());
        return 2;
    }
}
