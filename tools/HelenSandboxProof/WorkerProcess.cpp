#include "WorkerProcess.h"
#include <system_error>
#include <iostream>
namespace helen::sandbox {
    WorkerProcess::WorkerProcess(HANDLE process,HANDLE thread,HANDLE job,DWORD id) : Process(process),Thread(thread),Job(job),Id(id) {}
    WorkerProcess::WorkerProcess(WorkerProcess&& other) noexcept : Process(std::move(other.Process)),Thread(std::move(other.Thread)),Job(std::move(other.Job)),Id(other.Id) {}
    WorkerProcess::~WorkerProcess() {
        if (Process.Get() && WaitForSingleObject(Process.Get(),0)!=WAIT_OBJECT_0) {
            try { Terminate(); (void)Wait(5000); } catch (const std::exception& error) { std::cerr << "WORKER_CLEANUP_FAILURE " << error.what() << '\n'; }
        }
    }
    void WorkerProcess::Resume() {
        if (ResumeThread(Thread.Get())!=1) { throw std::system_error(GetLastError(),std::system_category(),"Resume validated worker"); }
    }
    void WorkerProcess::Terminate() {
        if (!TerminateJobObject(Job.Get(),125)) { throw std::system_error(GetLastError(),std::system_category(),"Terminate owned job"); }
    }
    DWORD WorkerProcess::Wait(DWORD milliseconds) {
        const DWORD wait=WaitForSingleObject(Process.Get(),milliseconds);
        if (wait==WAIT_TIMEOUT) { throw std::runtime_error("Worker deadline expired"); }
        if (wait!=WAIT_OBJECT_0) { throw std::system_error(GetLastError(),std::system_category(),"Worker wait"); }
        DWORD exit;
        if (!GetExitCodeProcess(Process.Get(),&exit)) { throw std::system_error(GetLastError(),std::system_category(),"Worker exit query"); }
        return exit;
    }
    DWORD WorkerProcess::ProcessId() const noexcept { return Id; }
    HANDLE WorkerProcess::ProcessHandle() const noexcept { return Process.Get(); }
    HANDLE WorkerProcess::JobHandle() const noexcept { return Job.Get(); }
}
