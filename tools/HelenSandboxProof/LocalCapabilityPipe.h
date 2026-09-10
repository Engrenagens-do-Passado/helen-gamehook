#pragma once
#include "NativeHandle.h"
#include "WorkerProcess.h"
#include <string>
namespace helen::sandbox {
    /** @brief Owns one local endpoint restricted to an exact container and authenticated process. */
    class LocalCapabilityPipe {
        /** @brief Random endpoint name, not used as a substitute for peer authentication. */
        std::wstring Name;
        /** @brief Non-inheritable server endpoint; closed on every protocol failure. */
        NativeHandle Pipe;
    public:
        /** @brief Creates the first and only instance with an explicit low-integrity security descriptor. */
        explicit LocalCapabilityPipe(PSID container);
        /** @brief Returns the local endpoint to place in the trusted launch argument. */
        const std::wstring& GetName() const noexcept;
        /** @brief Authenticates the connecting worker before a read-only request is processed. */
        void Serve(const WorkerProcess& worker, PSID container, unsigned requests=1);
    };
}
