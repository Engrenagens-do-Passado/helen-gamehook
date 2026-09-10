#pragma once
#include "RestrictedWorkerLauncher.h"
#include <fstream>
#include <stdexcept>
namespace helen::sandbox::tests {
    /** @brief Checks observed job CPU policy and real consumption under a bounded multithreaded load. */
    class CpuBudgetTests {
    public:
        /** @brief Executes only an owned restricted worker, recording measured CPU time without machine-speed assumptions. */
        static void Run(const std::filesystem::path& image,RestrictedWorkerLauncher& launcher) {
            auto worker=launcher.Launch(image,L"hostile|cpu-burn|");
            JOBOBJECT_CPU_RATE_CONTROL_INFORMATION policy{};
            if (!QueryInformationJobObject(worker.JobHandle(),JobObjectCpuRateControlInformation,&policy,sizeof(policy),nullptr) ||
                policy.ControlFlags!=(JOB_OBJECT_CPU_RATE_CONTROL_ENABLE|JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP) || policy.CpuRate==0 || policy.CpuRate>1000) {
                throw std::runtime_error("CPU load fixture has no observed hard cap");
            }
            const ULONGLONG started=GetTickCount64();
            worker.Resume();
            if (worker.Wait(10000)!=0) { throw std::runtime_error("CPU fixture failed to join its bounded worker threads"); }
            FILETIME created{},exited{},kernel{},user{};
            if (!GetProcessTimes(worker.ProcessHandle(),&created,&exited,&kernel,&user)) { throw std::runtime_error("CPU fixture accounting unavailable"); }
            const ULONGLONG ticks=(static_cast<ULONGLONG>(kernel.dwHighDateTime)<<32)+kernel.dwLowDateTime+
                (static_cast<ULONGLONG>(user.dwHighDateTime)<<32)+user.dwLowDateTime;
            if (ticks==0) { throw std::runtime_error("CPU fixture did not consume any measured CPU time"); }
            std::ofstream report(image.parent_path().parent_path()/L"cpu-observation.json",std::ios::out|std::ios::trunc);
            report << "{\"hard_cap_per_10000\":" << policy.CpuRate << ",\"elapsed_ms\":" << GetTickCount64()-started << ",\"cpu_100ns\":" << ticks << "}\n";
            report.flush();
            if (!report) { throw std::runtime_error("CPU observation evidence could not be persisted"); }
        }
    };
}
