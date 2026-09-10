#pragma once
#include "NativeHandle.h"
namespace helen::sandbox {
    /** @brief Owns the worker and its kill-on-close job, terminating only its own process during cleanup. */
    class WorkerProcess {
    private:
        /** @brief Process and initial thread handles retained for validation and controlled resume. */
        NativeHandle Process;
        /** @brief Initial thread handle; not exposed to the worker. */
        NativeHandle Thread;
        /** @brief Private job enforcing limits for this worker only. */
        NativeHandle Job;
        /** @brief Identifier obtained from the same successful process creation. */
        DWORD Id;
    public:
        /** @brief Takes ownership after process creation and job assignment have succeeded. */
        WorkerProcess(HANDLE process, HANDLE thread, HANDLE job, DWORD id);
        /** @brief Transfers all kernel-object ownership. */
        WorkerProcess(WorkerProcess&& other) noexcept;
        /** @brief Prevents shared ownership of the fixture process. */
        WorkerProcess(const WorkerProcess&) = delete;
        /** @brief Stops a remaining worker and joins it before releasing the job. */
        ~WorkerProcess();
        /** @brief Starts the validated suspended worker exactly once. */
        void Resume();
        /** @brief Terminates only this worker through its private job. */
        void Terminate();
        /** @brief Returns process exit status, or throws if the deadline expires. */
        DWORD Wait(DWORD milliseconds);
        /** @brief Returns the retained process identity for IPC peer checks. */
        DWORD ProcessId() const noexcept;
        /** @brief Exposes the borrowed process handle only to trusted supervisor code. */
        HANDLE ProcessHandle() const noexcept;
        /** @brief Exposes the borrowed private job for trusted policy inspection, never to the worker bridge. */
        HANDLE JobHandle() const noexcept;
    };
}
