#include "PipeIo.h"
#include "PipeCompletion.h"
#include "PipeOperationQueue.h"
#include "OperationDeadline.h"
#include <algorithm>
#include <system_error>
#include <stdexcept>
namespace helen::sandbox {
    void PipeIo::Connect(HANDLE pipe) {
        PipeOperationQueue::Collect();
        auto operation=std::make_unique<PipeOperation>(pipe);
        const BOOL immediate=ConnectNamedPipe(operation->Handle(),&operation->State());
        const DWORD error=GetLastError();
        if (!immediate && error==ERROR_PIPE_CONNECTED) { return; }
        (void)PipeCompletion::Finish(operation,immediate,error);
    }
    void PipeIo::Read(HANDLE pipe,std::span<std::byte> bytes) {
        Read(pipe,bytes,std::chrono::steady_clock::now()+std::chrono::milliseconds(2500));
    }
    void PipeIo::Read(HANDLE pipe,std::span<std::byte> bytes,std::chrono::steady_clock::time_point deadline) {
        if (bytes.empty() || bytes.size()>4096) { throw std::invalid_argument("Pipe read exceeds fixed budget"); }
        OperationDeadline::Require(deadline);
        PipeOperationQueue::Collect();
        auto operation=std::make_unique<PipeOperation>(pipe);
        OperationDeadline::Require(deadline);
        const BOOL immediate=ReadFile(operation->Handle(),operation->Bytes().data(),static_cast<DWORD>(bytes.size()),nullptr,&operation->State());
        const DWORD error=GetLastError();
        if (PipeCompletion::Finish(operation,immediate,error,deadline)!=bytes.size()) { throw std::invalid_argument("Pipe message has wrong length"); }
        std::copy_n(operation->Bytes().begin(),bytes.size(),bytes.begin());
    }
    void PipeIo::Write(HANDLE pipe,std::span<const std::byte> bytes) {
        Write(pipe,bytes,std::chrono::steady_clock::now()+std::chrono::milliseconds(2500));
    }
    void PipeIo::Write(HANDLE pipe,std::span<const std::byte> bytes,std::chrono::steady_clock::time_point deadline) {
        if (bytes.empty() || bytes.size()>4096) { throw std::invalid_argument("Pipe write exceeds fixed budget"); }
        OperationDeadline::Require(deadline);
        PipeOperationQueue::Collect();
        auto operation=std::make_unique<PipeOperation>(pipe);
        std::copy(bytes.begin(),bytes.end(),operation->Bytes().begin());
        OperationDeadline::Require(deadline);
        const BOOL immediate=WriteFile(operation->Handle(),operation->Bytes().data(),static_cast<DWORD>(bytes.size()),nullptr,&operation->State());
        const DWORD error=GetLastError();
        if (PipeCompletion::Finish(operation,immediate,error,deadline)!=bytes.size()) { throw std::runtime_error("Incomplete pipe write"); }
    }
}
