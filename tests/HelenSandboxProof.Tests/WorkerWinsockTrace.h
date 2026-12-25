#pragma once
#include "WorkerProcess.h"
#include <cstdint>
#include <optional>
#include <string>
namespace helen::sandbox::tests {
    /** @brief Opt-in x64 debugger for registry opens made by WSAStartup on the owned fixture's initial thread; never changes worker permissions or API results. */
    class WorkerWinsockTrace {
        /** @brief Borrowed fixture process and job owner, retained throughout debugging and failure teardown. */
        WorkerProcess& Worker;
        /** @brief Initial thread identity becomes available at the create-process debug event. */
        std::optional<DWORD> InitialThread;
        /** @brief Remote ntdll image base, populated only after matching its loaded file to the supervisor's system image. */
        std::optional<uintptr_t> NativeBase;
        /** @brief Verified ws2_32 base retained until the fixture announces the exact pre-startup observation point. */
        std::optional<uintptr_t> WinsockBase;
        /** @brief Whether WSAStartup entry was observed and its return breakpoint installed. */
        bool Entered = false;
        /** @brief Whether WSAStartup returned under observation; required for a complete diagnostic. */
        bool Completed = false;
        /** @brief Whether one traced registry syscall is awaiting its return on the initial thread. */
        bool RegistryPending = false;
        /** @brief Constructs trace state around a required, still-suspended fixture worker. */
        explicit WorkerWinsockTrace(WorkerProcess& worker);
        /** @brief Copies at most 4096 bytes from a required remote address and rejects partial reads. */
        void Read(uintptr_t address, void* destination, SIZE_T size) const;
        /** @brief Resolves an unforwarded system export at a verified matching remote image base. */
        uintptr_t ExportAddress(const wchar_t* module, const char* symbol, uintptr_t remoteBase) const;
        /** @brief Validates system module identity and records image bases before the explicit fixture ready event. */
        void ImageLoaded(HANDLE image, uintptr_t remoteBase);
        /** @brief Arms hardware breakpoints only after the fixture's explicit ready event, beyond loader context initialization. */
        void Arm();
        /** @brief Logs a bounded native object name, root handle, access mask, and caller before a registry syscall. */
        void RegistryEntry(const CONTEXT& context, const char* operation);
        /** @brief Handles only this tracer's hardware breakpoints and preserves all function inputs and results. */
        bool Exception(DWORD threadId);
        /** @brief Processes bounded debug events, requiring WSAStartup entry and return before worker exit. */
        void Observe();
    public:
        /** @brief Attaches only to the provided fixture worker; unsupported architectures fail before attachment, and any trace error terminates the owned job. */
        static void Run(WorkerProcess& worker);
    };
}
