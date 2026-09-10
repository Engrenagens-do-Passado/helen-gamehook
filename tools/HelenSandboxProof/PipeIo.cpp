#include "PipeIo.h"
#include "PipeCompletion.h"
#include "PipeOperationQueue.h"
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
        if (bytes.empty() || bytes.size()>4096) { throw std::invalid_argument("Pipe read exceeds fixed budget"); }
        PipeOperationQueue::Collect();
        auto operation=std::make_unique<PipeOperation>(pipe);
        const BOOL immediate=ReadFile(operation->Handle(),operation->Bytes().data(),static_cast<DWORD>(bytes.size()),nullptr,&operation->State());
        const DWORD error=GetLastError();
        if (PipeCompletion::Finish(operation,immediate,error)!=bytes.size()) { throw std::invalid_argument("Pipe message has wrong length"); }
        std::copy_n(operation->Bytes().begin(),bytes.size(),bytes.begin());
    }
    void PipeIo::Write(HANDLE pipe,std::span<const std::byte> bytes) {
        if (bytes.empty() || bytes.size()>4096) { throw std::invalid_argument("Pipe write exceeds fixed budget"); }
        PipeOperationQueue::Collect();
        auto operation=std::make_unique<PipeOperation>(pipe);
        std::copy(bytes.begin(),bytes.end(),operation->Bytes().begin());
        const BOOL immediate=WriteFile(operation->Handle(),operation->Bytes().data(),static_cast<DWORD>(bytes.size()),nullptr,&operation->State());
        const DWORD error=GetLastError();
        if (PipeCompletion::Finish(operation,immediate,error)!=bytes.size()) { throw std::runtime_error("Incomplete pipe write"); }
    }
}
