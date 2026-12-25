#pragma once
#include "NativeHandle.h"
#include "WorkerProcess.h"
#include <string>
#include <span>
#include <cstddef>
namespace helen::sandbox {
    /** @brief Owns one local endpoint restricted to an exact container and authenticated process. */
    class LocalCapabilityPipe {
        /** @brief Random endpoint name, not used as a substitute for peer authentication. */
        std::wstring Name;
        /** @brief Non-inheritable server endpoint; closed on every protocol failure. */
        NativeHandle Pipe;
        /** @brief Connection/authentication is attempted once; a failed or completed session cannot be rebound to another worker. */
        bool SessionOpened = false;
    public:
        /** @brief Creates the first and only instance with an explicit low-integrity security descriptor. */
        explicit LocalCapabilityPipe(PSID container);
        /** @brief Returns the local endpoint to place in the trusted launch argument. */
        const std::wstring& GetName() const noexcept;
        /** @brief Connects once and verifies live process/token identity before exposing a borrowed endpoint to trusted host code only. */
        HANDLE OpenAuthenticatedSession(const WorkerProcess& worker, PSID container);
        /** @brief Authenticates the connecting worker before a read-only request is processed. */
        void Serve(const WorkerProcess& worker, PSID container, unsigned requests=1);
        /** @brief Serves at most one source snapshot and one terminal report; returns empty for declared success or untrusted failure text. */
        std::string ServeSource(const WorkerProcess& worker, PSID container, std::span<const std::byte> envelope);
        /** @brief Exchanges one startup scalar with the authenticated worker; a proposal is not a validated process exit or slot commit. */
        double ServeScalar(const WorkerProcess& worker, PSID container, std::span<const std::byte> envelope, double input);
    private:
        /** @brief Shares peer/session checks between the original protocol and explicit source-delivery mode. */
        std::string ServeSession(const WorkerProcess& worker, PSID container, unsigned requests, std::span<const std::byte> initialMessage);
    };
}
