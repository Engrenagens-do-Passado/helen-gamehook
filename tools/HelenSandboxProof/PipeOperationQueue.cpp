#include "PipeOperationQueue.h"
namespace helen::sandbox {
    PipeOperationQueue& PipeOperationQueue::Instance() {
        // If the kernel never completes cancellation, at most eight buffers/handle
        // sets remain owned until OS process teardown. No timer or unbounded wait
        // is introduced, and new work fails when that finite budget is exhausted.
        static PipeOperationQueue* const queue=new PipeOperationQueue();
        return *queue;
    }
    void PipeOperationQueue::Collect() {
        PipeOperationQueue& queue=Instance();
        const std::lock_guard<std::mutex> guard(queue.Mutex);
        for (auto& operation:queue.Pending) {
            if (!operation || WaitForSingleObject(operation->CompletionEvent(),0)!=WAIT_OBJECT_0) { continue; }
            DWORD transferred=0;
            if (GetOverlappedResult(operation->Handle(),&operation->State(),&transferred,FALSE) || GetLastError()!=ERROR_IO_INCOMPLETE) { operation.reset(); }
        }
    }
    void PipeOperationQueue::Retain(std::unique_ptr<PipeOperation>& operation) {
        PipeOperationQueue& queue=Instance();
        const std::lock_guard<std::mutex> guard(queue.Mutex);
        for (auto& slot:queue.Pending) { if (!slot) { slot=std::move(operation); return; } }
        // This is an internal ownership invariant: the current operation owns one
        // of eight budget slots, so at most seven others can already be deferred.
        std::terminate();
    }
}
