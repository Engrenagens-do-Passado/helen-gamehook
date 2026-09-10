#include "PipeOperation.h"
#include "PipeOperationQueue.h"
#include <system_error>
namespace {
    /** @brief Duplicates an endpoint locally so a deferred operation retains valid handle ownership. */
    HANDLE DuplicateEndpoint(HANDLE pipe) {
        HANDLE result=nullptr;
        if (!DuplicateHandle(GetCurrentProcess(),pipe,GetCurrentProcess(),&result,0,FALSE,DUPLICATE_SAME_ACCESS)) { throw std::system_error(GetLastError(),std::system_category(),"Duplicate owned pipe endpoint"); }
        return result;
    }
    /** @brief Creates the dedicated completion event or fails before I/O submission. */
    HANDLE CreateCompletionEvent() {
        HANDLE result=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        if (!result) { throw std::system_error(GetLastError(),std::system_category(),"Create pipe completion event"); }
        return result;
    }
}
namespace helen::sandbox {
    PipeOperation::PipeOperation(HANDLE pipe) : Pipe(DuplicateEndpoint(pipe)),Event(CreateCompletionEvent()) {
        PipeOperationQueue::Collect();
        Operation.hEvent=Event.Get();
    }
    std::span<std::byte> PipeOperation::Bytes() noexcept { return Buffer; }
    OVERLAPPED& PipeOperation::State() noexcept { return Operation; }
    HANDLE PipeOperation::Handle() const noexcept { return Pipe.Get(); }
    HANDLE PipeOperation::CompletionEvent() const noexcept { return Event.Get(); }
}
