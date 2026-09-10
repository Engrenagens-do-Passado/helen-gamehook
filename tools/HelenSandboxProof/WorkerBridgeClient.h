#pragma once
#include <string>
namespace helen::sandbox {
    /** @brief Native proof client with no interpreter or arbitrary capability envelope. */
    class WorkerBridgeClient {
    public:
        /** @brief Authenticates the OS-reported server before requesting a read-only snapshot. */
        static int Run(const std::wstring& argument);
    };
}
