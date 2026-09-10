#pragma once
#include "PipeIo.h"
#include "PipeOperationQueue.h"
#include "NativeHandle.h"
#include <array>
#include <string>
#include <system_error>
namespace helen::sandbox::tests {
    /** @brief Exercises real NPFS write cancellation with a connected peer that deliberately never reads. */
    class PipeBackpressureTests {
    public:
        /** @brief Bounds attempted traffic and wall time, then releases both fixture endpoints without external processes. */
        static void Run() {
            const std::wstring name=L"\\\\.\\pipe\\HelenHookProof-Backpressure-"+std::to_wstring(GetCurrentProcessId());
            NativeHandle server(CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
                PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,256,256,2000,nullptr));
            if (server.Get()==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Backpressure server creation"); }
            NativeHandle client(CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr));
            if (client.Get()==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Backpressure peer connection"); }
            PipeIo::Connect(server.Get());
            const ULONGLONG started=GetTickCount64();
            std::array<std::byte,4096> payload{};
            bool timedOut=false;
            try { for (unsigned index=0;index<32;++index) { PipeIo::Write(server.Get(),payload); } }
            catch (const std::system_error& error) { timedOut=error.code().value()==ERROR_TIMEOUT; }
            if (!timedOut || GetTickCount64()-started>10000) { throw std::runtime_error("Non-reading peer did not encounter bounded write cancellation"); }
            PipeOperationQueue::Collect();
        }
    };
}
