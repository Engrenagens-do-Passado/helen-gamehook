#include "PreparedWorkerLauncher.h"
#include "PinnedWorkerImage.h"
#include "WorkerTokenPolicy.h"
#include "ProcessAttributes.h"
#include <array>
#include <stdexcept>
#include <system_error>

namespace helen::script {
using sandbox::NativeHandle;
using sandbox::ProcessAttributes;
using sandbox::WorkerProcess;
using sandbox::WorkerTokenPolicy;

WorkerProcess PreparedWorkerLauncher::Launch(const PinnedWorkerImage& approvedImage, PSID container, const std::wstring& argument) {
        WorkerTokenPolicy::RequireUnelevatedHost();
        if (!container || !IsValidSid(container) || argument.size() > 256 ||
            (!argument.starts_with(L"scalar|" + std::to_wstring(GetCurrentProcessId()) + L"|\\\\.\\pipe\\HelenHookProof-") &&
             !argument.starts_with(L"live|" + std::to_wstring(GetCurrentProcessId()) + L"|\\\\.\\pipe\\HelenHookProof-")) ||
            argument.find_first_of(L"\"\r\n") != std::wstring::npos) {
            throw std::invalid_argument("Prepared worker requires an approved scalar/live session descriptor and container identity");
        }
        const std::filesystem::path& image = approvedImage.GetPath();
        ProcessAttributes attributes(5);
        SECURITY_CAPABILITIES capabilities{};
        capabilities.AppContainerSid=container;
        DWORD lpac=PROCESS_CREATION_ALL_APPLICATION_PACKAGES_OPT_OUT;
        DWORD children=PROCESS_CREATION_CHILD_PROCESS_RESTRICTED;
        DWORD64 mitigations=PROCESS_CREATION_MITIGATION_POLICY_DEP_ENABLE | PROCESS_CREATION_MITIGATION_POLICY_BOTTOM_UP_ASLR_ALWAYS_ON;
        attributes.Set(PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,&capabilities,sizeof(capabilities));
        attributes.Set(PROC_THREAD_ATTRIBUTE_ALL_APPLICATION_PACKAGES_POLICY,&lpac,sizeof(lpac));
        attributes.Set(PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY,&children,sizeof(children));
        attributes.Set(PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY,&mitigations,sizeof(mitigations));
        NativeHandle job(CreateJobObjectW(nullptr,nullptr));
        if (!job.Get()) { throw std::system_error(GetLastError(),std::system_category(),"Create private job"); }
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS|JOB_OBJECT_LIMIT_PROCESS_MEMORY;
        limits.BasicLimitInformation.ActiveProcessLimit=1;
        limits.ProcessMemoryLimit=128*1024*1024;
        if (!SetInformationJobObject(job.Get(),JobObjectExtendedLimitInformation,&limits,sizeof(limits))) { throw std::system_error(GetLastError(),std::system_category(),"Set job limits"); }
        JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cpu{};
        cpu.ControlFlags=JOB_OBJECT_CPU_RATE_CONTROL_ENABLE|JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
        cpu.CpuRate=1000;
        if (!SetInformationJobObject(job.Get(),JobObjectCpuRateControlInformation,&cpu,sizeof(cpu))) { throw std::system_error(GetLastError(),std::system_category(),"Set worker CPU hard cap"); }
        std::wstring command=L"\""+image.wstring()+L"\" \""+argument+L"\"";
        std::array<wchar_t,32768> system;
        const UINT systemLength=GetWindowsDirectoryW(system.data(),static_cast<UINT>(system.size()));
        if (systemLength==0 || systemLength>=system.size()) { throw std::runtime_error("Windows directory unavailable"); }
        std::wstring environment;
        for (const wchar_t* name : {L"APPDATA",L"LOCALAPPDATA",L"SystemRoot",L"TEMP",L"TMP",L"USERPROFILE",L"windir"}) {
            std::array<wchar_t,32768> value;
            const DWORD size=GetEnvironmentVariableW(name,value.data(),static_cast<DWORD>(value.size()));
            if (size==0 || size>=value.size()) { throw std::runtime_error("Required Windows launch environment value missing"); }
            environment+=name; environment+=L"="; environment+=value.data(); environment.push_back(0);
        }
        environment.push_back(0);
        HANDLE binding = job.Get();
        attributes.Set(PROC_THREAD_ATTRIBUTE_JOB_LIST, &binding, sizeof(binding));
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb = sizeof(startup);
        startup.StartupInfo.dwFlags = STARTF_USESHOWWINDOW;
        startup.StartupInfo.wShowWindow = SW_HIDE;
        startup.lpAttributeList = attributes.Get();
        PROCESS_INFORMATION created{};
        if (!CreateProcessW(image.c_str(), command.data(), nullptr, nullptr, FALSE,
                EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED | DETACHED_PROCESS | CREATE_UNICODE_ENVIRONMENT,
                environment.data(), system.data(), &startup.StartupInfo, &created)) {
            throw std::system_error(GetLastError(), std::system_category(), "Create prepared job-bound worker");
        }
        WorkerProcess worker(created.hProcess, created.hThread, job.Release(), created.dwProcessId);
        try {
            WorkerTokenPolicy::RemoveUnexpectedPrivileges(worker.ProcessHandle());
            WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(),container);
            BOOL contained=FALSE;
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION actual{};
            JOBOBJECT_CPU_RATE_CONTROL_INFORMATION actualCpu{};
            if (!IsProcessInJob(worker.ProcessHandle(),worker.JobHandle(),&contained) || !contained ||
                !QueryInformationJobObject(worker.JobHandle(),JobObjectExtendedLimitInformation,&actual,sizeof(actual),nullptr) ||
                actual.BasicLimitInformation.LimitFlags!=limits.BasicLimitInformation.LimitFlags ||
                actual.BasicLimitInformation.ActiveProcessLimit!=1 || actual.ProcessMemoryLimit!=limits.ProcessMemoryLimit ||
                !QueryInformationJobObject(worker.JobHandle(),JobObjectCpuRateControlInformation,&actualCpu,sizeof(actualCpu),nullptr) ||
                actualCpu.ControlFlags!=cpu.ControlFlags || actualCpu.CpuRate!=cpu.CpuRate) {
                throw std::runtime_error("Observed worker job policy mismatch");
            }
        } catch (...) {
            worker.Terminate();
            (void)worker.Wait(5000);
            throw;
        }
        return worker;
}
}
