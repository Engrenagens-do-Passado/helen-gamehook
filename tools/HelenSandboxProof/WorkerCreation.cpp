#include "WorkerCreation.h"
#include "FixtureJournal.h"
#include <system_error>
namespace helen::sandbox {
    WorkerProcess WorkerCreation::Create(NativeHandle job,const std::filesystem::path& image,std::wstring command,
        void* environment,const wchar_t* directory,ProcessAttributes& attributes) {
        HANDLE binding=job.Get();
        attributes.Set(PROC_THREAD_ATTRIBUTE_JOB_LIST,&binding,sizeof(binding));
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb=sizeof(startup);
        startup.StartupInfo.dwFlags=STARTF_USESHOWWINDOW;
        startup.StartupInfo.wShowWindow=SW_HIDE;
        startup.lpAttributeList=attributes.Get();
        PROCESS_INFORMATION created{};
        if (!CreateProcessW(image.c_str(),command.data(),nullptr,nullptr,FALSE,
            EXTENDED_STARTUPINFO_PRESENT|CREATE_SUSPENDED|DETACHED_PROCESS|CREATE_UNICODE_ENVIRONMENT,
            environment,directory,&startup.StartupInfo,&created)) {
            throw std::system_error(GetLastError(),std::system_category(),"Create job-bound worker");
        }
        WorkerProcess worker(created.hProcess,created.hThread,job.Release(),created.dwProcessId);
        FixtureJournal::Worker(worker.ProcessHandle(),worker.ProcessId());
        return worker;
    }
}
