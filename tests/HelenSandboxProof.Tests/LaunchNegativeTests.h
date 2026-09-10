#pragma once
#include "RestrictedWorkerLauncher.h"
#include "ProcessAttributes.h"
#include "WorkerTokenPolicy.h"
#include "WorkerCreation.h"
#include <array>
#include <system_error>
namespace helen::sandbox::tests {
    /** @brief Negative launch fixtures never execute an ordinary AppContainer or an elevated process. */
    class LaunchNegativeTests {
        /** @brief Queries the existing linked elevated token without using it to launch or impersonate anything. */
        static void ElevatedToken() {
            HANDLE raw=nullptr;
            if (!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&raw)) { throw std::runtime_error("Elevation control token unavailable"); }
            NativeHandle own(raw);
            WorkerTokenPolicy::RequireUnelevatedToken(own.Get());
            TOKEN_LINKED_TOKEN linked{}; DWORD returned=0;
            if (!GetTokenInformation(own.Get(),TokenLinkedToken,&linked,sizeof(linked),&returned)) { throw std::system_error(GetLastError(),std::system_category(),"Linked elevation control unavailable"); }
            NativeHandle elevated(linked.LinkedToken);
            TOKEN_ELEVATION elevation{};
            if (!GetTokenInformation(elevated.Get(),TokenElevation,&elevation,sizeof(elevation),&returned) || elevation.TokenIsElevated!=1) { throw std::runtime_error("Linked control token is not elevated"); }
            bool rejected=false;
            try { WorkerTokenPolicy::RequireUnelevatedToken(elevated.Get()); }
            catch (const std::invalid_argument&) { rejected=true; }
            if (!rejected) { throw std::runtime_error("Elevated token accepted by host gate"); }
        }
        /** @brief Builds the same explicit path-only environment used by the launcher, without inheriting secrets. */
        static std::wstring Environment() {
            std::wstring result;
            for (const wchar_t* name:{L"APPDATA",L"LOCALAPPDATA",L"SystemRoot",L"TEMP",L"TMP",L"USERPROFILE",L"windir"}) {
                std::array<wchar_t,32768> value{};
                const DWORD length=GetEnvironmentVariableW(name,value.data(),static_cast<DWORD>(value.size()));
                if (length==0 || length>=value.size()) { throw std::runtime_error("Negative fixture environment unavailable"); }
                result+=name; result+=L'='; result+=value.data(); result.push_back(0);
            }
            result.push_back(0);
            return result;
        }
        /** @brief Creates an ordinary capability-free AppContainer suspended and proves the LPAC gate rejects it. */
        static void OrdinaryContainer(const std::filesystem::path& image,PSID sid) {
            ProcessAttributes attributes(3);
            SECURITY_CAPABILITIES capabilities{}; capabilities.AppContainerSid=sid;
            DWORD children=PROCESS_CREATION_CHILD_PROCESS_RESTRICTED;
            attributes.Set(PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,&capabilities,sizeof(capabilities));
            attributes.Set(PROC_THREAD_ATTRIBUTE_CHILD_PROCESS_POLICY,&children,sizeof(children));
            NativeHandle job(CreateJobObjectW(nullptr,nullptr));
            if (!job.Get()) { throw std::runtime_error("Negative fixture job creation failed"); }
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
            limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE|JOB_OBJECT_LIMIT_ACTIVE_PROCESS|JOB_OBJECT_LIMIT_PROCESS_MEMORY;
            limits.BasicLimitInformation.ActiveProcessLimit=1; limits.ProcessMemoryLimit=128*1024*1024;
            if (!SetInformationJobObject(job.Get(),JobObjectExtendedLimitInformation,&limits,sizeof(limits))) { throw std::runtime_error("Negative fixture job policy failed"); }
            std::wstring environment=Environment();
            std::wstring command=L"\""+image.wstring()+L"\" probe";
            std::array<wchar_t,32768> directory{};
            if (!GetWindowsDirectoryW(directory.data(),static_cast<UINT>(directory.size()))) { throw std::runtime_error("Negative fixture Windows directory unavailable"); }
            WorkerProcess worker=WorkerCreation::Create(std::move(job),image,command,environment.data(),directory.data(),attributes);
            BOOL contained=FALSE;
            if (!IsProcessInJob(worker.ProcessHandle(),worker.JobHandle(),&contained) || !contained) {
                if (!TerminateProcess(worker.ProcessHandle(),125) || worker.Wait(5000)!=125) { throw std::runtime_error("Uncontained negative fixture cleanup failed"); }
                throw std::runtime_error("Created process was returned without atomic job containment");
            }
            HANDLE raw=nullptr;
            if (!OpenProcessToken(worker.ProcessHandle(),TOKEN_QUERY,&raw)) { throw std::runtime_error("Ordinary fixture token unavailable"); }
            NativeHandle token(raw);
            DWORD appContainer=0,returned=0;
            if (!GetTokenInformation(token.Get(),TokenIsAppContainer,&appContainer,sizeof(appContainer),&returned) || appContainer!=1) { throw std::runtime_error("Control is not an AppContainer"); }
            bool rejected=false;
            try { WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(),sid); }
            catch (const std::exception&) { rejected=true; }
            if (!rejected) { throw std::runtime_error("Ordinary AppContainer accepted as LPAC"); }
            worker.Terminate(); if (worker.Wait(5000)!=125) { throw std::runtime_error("Ordinary container teardown failed"); }
        }
    public:
        /** @brief Tests elevation, ordinary-container rejection and missing-image failure with full restoration. */
        static void Run(const std::filesystem::path& image,PSID sid,RestrictedWorkerLauncher& launcher) {
            ElevatedToken();
            OrdinaryContainer(image,sid);
            const std::filesystem::path held=image.wstring()+L".held-by-negative-test";
            if (std::filesystem::exists(held)) { throw std::runtime_error("Negative fixture backup already exists"); }
            std::error_code replacementError;
            std::filesystem::rename(image,held,replacementError);
            if (!replacementError) {
                std::filesystem::rename(held,image);
                throw std::runtime_error("Granted worker image can be replaced while its ACL owner is alive");
            }
            if (replacementError.value()!=ERROR_SHARING_VIOLATION && replacementError.value()!=ERROR_ACCESS_DENIED) { throw std::system_error(replacementError,"Unexpected replacement rejection"); }
            launcher.Close();
            bool rejected=false;
            ProcessAttributes missingAttributes(1);
            NativeHandle missingJob(CreateJobObjectW(nullptr,nullptr));
            if (!missingJob.Get()) { throw std::runtime_error("Missing-image job setup failed"); }
            std::wstring environment=Environment();
            try {
                auto unexpected=WorkerCreation::Create(std::move(missingJob),held,L"probe",environment.data(),image.parent_path().c_str(),missingAttributes);
            } catch (const std::system_error& error) { rejected=error.code().value()==ERROR_FILE_NOT_FOUND; }
            if (!rejected) { throw std::runtime_error("Missing worker image did not fail explicitly"); }
        }
    };
}
