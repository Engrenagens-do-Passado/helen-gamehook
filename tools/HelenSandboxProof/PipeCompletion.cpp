#include "PipeCompletion.h"
#include "PipeOperationQueue.h"
#include <system_error>
namespace helen::sandbox {
    DWORD PipeCompletion::Finish(std::unique_ptr<PipeOperation>& operation,BOOL immediate,DWORD error) {
        if (!immediate && error!=ERROR_IO_PENDING) { throw std::system_error(error,std::system_category(),"Pipe operation"); }
        if (!immediate) {
            const DWORD wait=WaitForSingleObject(operation->CompletionEvent(),2000);
            if (wait!=WAIT_OBJECT_0) {
                const BOOL cancelled=CancelIoEx(operation->Handle(),&operation->State());
                const DWORD cancelError=GetLastError();
                if (WaitForSingleObject(operation->CompletionEvent(),500)!=WAIT_OBJECT_0) {
                    PipeOperationQueue::Retain(operation);
                    throw std::system_error(ERROR_TIMEOUT,std::system_category(),"Pipe cancellation pending; bounded ownership retained");
                }
                if (!cancelled && cancelError!=ERROR_NOT_FOUND) { throw std::system_error(cancelError,std::system_category(),"Cancel pipe I/O"); }
                throw std::system_error(ERROR_TIMEOUT,std::system_category(),"Pipe deadline");
            }
        }
        DWORD transferred=0;
        if (!GetOverlappedResult(operation->Handle(),&operation->State(),&transferred,FALSE)) { throw std::system_error(GetLastError(),std::system_category(),"Pipe completion"); }
        return transferred;
    }
}
