#include "WorkerTokenPolicy.h"
#include "RestrictedWorkerLauncher.h"
#include "WorkerStartupTrace.h"
#include "BridgeTests.h"
#include "HostileTests.h"
#include "PreparedNetworkTests.h"
#include "LaunchNegativeTests.h"
#include "CpuBudgetTests.h"
#include <windows.h>
#include <iostream>
#include <stdexcept>
/** @brief Establishes the host and negative token gates before any external profile is created. */
int wmain(int argc,wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        helen::sandbox::WorkerTokenPolicy::RequireUnelevatedHost();
        bool rejected=false;
        try { helen::sandbox::WorkerTokenPolicy::RequireRestricted(GetCurrentProcess(),nullptr); }
        catch (const std::invalid_argument&) { rejected=true; }
        if (!rejected) { throw std::runtime_error("Ordinary process accepted as restricted worker"); }
        if (argc==4 && std::wstring_view(argv[2])==L"PreparedNetwork") {
            const std::wstring wideHash(argv[3]);
            if (wideHash.size()!=64 || wideHash.find_first_not_of(L"0123456789ABCDEF")!=std::wstring::npos) {
                throw std::invalid_argument("Prepared network fixture requires an uppercase SHA256");
            }
            std::string approvedHash;
            for (const wchar_t symbol : wideHash) { approvedHash.push_back(static_cast<char>(symbol)); }
            if (!helen::sandbox::tests::PreparedNetworkTests::Run(argv[1],approvedHash)) { return 2; }
            std::cout << R"({"suite":"PreparedNetwork","outcome":"Pass"})" << '\n';
            return 0;
        }
        if (argc==3 && std::wstring_view(argv[2])==L"CleanupHang") {
            helen::sandbox::AppContainerProfile profile;
            helen::sandbox::RestrictedWorkerLauncher launcher(profile);
            auto worker=launcher.Launch(argv[1],L"hang");
            worker.Resume();
            Sleep(INFINITE);
            throw std::runtime_error("Cleanup hang fixture unexpectedly resumed");
        }
        if (argc==3 && std::wstring_view(argv[2])==L"Bridge") {
            helen::sandbox::tests::BridgeTests::Run(argv[1]);
            std::cout << "{\"suite\":\"Bridge\",\"outcome\":\"Pass\"}\n";
            return 0;
        }
        if (argc==3 && std::wstring_view(argv[2])==L"Hostile") {
            if (!helen::sandbox::tests::HostileTests::Run(argv[1])) { return 2; }
            std::cout << "{\"suite\":\"Hostile\",\"outcome\":\"Pass\"}\n";
            return 0;
        }
        if (argc!=2) { throw std::invalid_argument("Worker image required"); }
        helen::sandbox::AppContainerProfile profile;
        helen::sandbox::RestrictedWorkerLauncher launcher(profile);
        {
            auto worker=launcher.Launch(argv[1],L"probe");
            JOBOBJECT_CPU_RATE_CONTROL_INFORMATION cpu{};
            if (!QueryInformationJobObject(worker.JobHandle(),JobObjectCpuRateControlInformation,&cpu,sizeof(cpu),nullptr) ||
                cpu.ControlFlags!=(JOB_OBJECT_CPU_RATE_CONTROL_ENABLE|JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP) || cpu.CpuRate==0 || cpu.CpuRate>1000) {
                throw std::runtime_error("Worker has no enforced CPU hard cap within the proof budget");
            }
            helen::sandbox::WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(),profile.GetSid());
            if (GetEnvironmentVariableW(L"HELEN_PROOF_LOADER_TRACE",nullptr,0)!=0) {
                helen::sandbox::tests::WorkerStartupTrace::Run(worker);
            } else {
                worker.Resume();
            }
            const DWORD exitCode=worker.Wait(5000);
            if (exitCode!=42) { throw std::runtime_error("Restricted worker did not execute successfully: exit "+std::to_string(exitCode)); }
        }
        helen::sandbox::tests::CpuBudgetTests::Run(argv[1],launcher);
        helen::sandbox::tests::LaunchNegativeTests::Run(argv[1],profile.GetSid(),launcher);
        launcher.Close();
        profile.Close();
        std::cout << "{\"suite\":\"Launch\",\"outcome\":\"Pass\"}\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
