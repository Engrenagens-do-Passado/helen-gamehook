#include "RestrictedWorkerLauncher.h"
#include "WorkerTokenPolicy.h"
#include "ProcessAttributes.h"
#include "WorkerCreation.h"
#include <system_error>
#include <array>
#include <stdexcept>
namespace helen::sandbox {
    RestrictedWorkerLauncher::RestrictedWorkerLauncher(AppContainerProfile& profile) : Profile(profile) {}
    WorkerProcess RestrictedWorkerLauncher::Launch(const std::filesystem::path& image,const std::wstring& pipeName) {
        WorkerTokenPolicy::RequireUnelevatedHost();
        std::array<wchar_t,32768> self;
        const DWORD length=GetModuleFileNameW(nullptr,self.data(),static_cast<DWORD>(self.size()));
        if (length==0 || length>=self.size()) { throw std::runtime_error("Supervisor path unavailable"); }
        const std::filesystem::path allowed=std::filesystem::path(self.data()).parent_path()/L"HelenSandboxWorker.exe";
        if (image!=allowed || pipeName.empty() || pipeName.find_first_of(L"\"\r\n")!=std::wstring::npos) { throw std::invalid_argument("Worker image or argument outside fixture scope"); }
        if (!ImageGrant) { ImageGrant=std::make_unique<ScopedFileGrant>(image,Profile.GetSid()); }
        ProcessAttributes attributes(5);
        SECURITY_CAPABILITIES capabilities{};
        capabilities.AppContainerSid=Profile.GetSid();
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
        std::wstring command=L"\""+image.wstring()+L"\" \""+pipeName+L"\"";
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
        WorkerProcess worker=WorkerCreation::Create(std::move(job),image,std::move(command),environment.data(),system.data(),attributes);
        try {
            WorkerTokenPolicy::RemoveUnexpectedPrivileges(worker.ProcessHandle());
            WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(),Profile.GetSid());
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
    void RestrictedWorkerLauncher::Close() {
        if (ImageGrant) { ImageGrant->Close(); ImageGrant.reset(); }
    }
}
