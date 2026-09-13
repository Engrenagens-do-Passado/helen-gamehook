#include <windows.h>
#include "ScalarSessionClient.h"
#include "StartupScalarEngine.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>

/** @brief Evaluates one source/input pair only after LPAC and peer verification, then exits without a long-lived script loop. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 2) { throw std::invalid_argument("Scalar worker requires its authenticated launch descriptor"); }
        helen::script::ScalarSessionClient client(arguments[1]);
        double proposal;
        try {
            proposal = helen::script::StartupScalarEngine::Evaluate(client.GetSource(), client.GetInput(),
                std::chrono::steady_clock::now() + std::chrono::milliseconds(1000));
        } catch (const std::exception& error) {
            client.Fail(error.what());
            return 1;
        }
        client.Complete(proposal);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SCALAR_WORKER_FAILURE: %s\n", error.what());
        return 1;
    }
}
