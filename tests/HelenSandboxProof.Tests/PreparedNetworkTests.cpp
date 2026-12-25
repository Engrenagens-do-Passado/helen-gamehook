#include "PreparedNetworkTests.h"
#include "NativeHostileProbe.h"
#include "LoopbackEndpoint.h"
#include "AppContainerProfile.h"
#include "ScopedFileGrant.h"
#include "FixtureJournal.h"
#include "../../tools/HelenScriptRuntime/PinnedWorkerImage.h"
#include "../../tools/HelenScriptRuntime/PreparedWorkerLauncher.h"
#include <array>
#include <iostream>
#include <stdexcept>
namespace helen::sandbox::tests {
    DWORD PreparedNetworkTests::RunWorker(const script::PinnedWorkerImage& image, PSID container,
        const std::wstring& mode, const std::wstring& target) {
        std::wstring descriptor = L"live|" + std::to_wstring(GetCurrentProcessId()) +
            L"|\\\\.\\pipe\\HelenHookProof-prepared-" + mode;
        if (!target.empty()) { descriptor += L"-" + target; }
        WorkerProcess worker = script::PreparedWorkerLauncher::Launch(image, container, descriptor);
        FixtureJournal::Worker(worker.ProcessHandle(), worker.ProcessId());
        worker.Resume();
        return worker.Wait(5000);
    }

    bool PreparedNetworkTests::Run(const std::filesystem::path& image, const std::string& approvedHash) {
        script::PinnedWorkerImage pinned(image, approvedHash);
        AppContainerProfile profile;
        ScopedFileGrant grant(pinned.GetPath(), profile.GetSid());
        const std::array<std::wstring, 4> modes{
            L"native-socket", L"native-socket-ipv-six", L"native-socket-udp", L"native-socket-udp-six"
        };
        for (const std::wstring& mode : modes) {
            const DWORD control = NativeHostileProbe::Run(mode, L"");
            if (control != ERROR_SUCCESS) {
                throw std::runtime_error("Prepared network endpoint positive control failed: " + std::to_string(control));
            }
            const DWORD result = RunWorker(pinned, profile.GetSid(), mode, L"");
            if (result != ERROR_ACCESS_DENIED) {
                throw std::runtime_error("Prepared network endpoint denial mismatch: " + std::to_string(result));
            }
            std::string scenario;
            for (const wchar_t symbol : mode) {
                if ((symbol < L'a' || symbol > L'z') && symbol != L'-') {
                    throw std::invalid_argument("Prepared network scenario must be an ASCII identifier");
                }
                scenario.push_back(static_cast<char>(symbol));
            }
            std::cout << "{\"suite\":\"PreparedNetwork\",\"scenario\":\"" << scenario
                << "\",\"outcome\":\"Pass\",\"positive_control\":0,\"win32\":5}\n";
        }
        LoopbackEndpoint endpoint;
        if (NativeHostileProbe::Run(L"network", endpoint.GetPort()) != ERROR_SUCCESS) {
            throw std::runtime_error("Prepared network loopback positive control cannot connect");
        }
        const DWORD result = RunWorker(pinned, profile.GetSid(), L"network", endpoint.GetPort());
        bool covered = false;
        if (result == (0x40000000U | WSASYSCALLFAILURE)) {
            std::cout << "{\"suite\":\"PreparedNetwork\",\"scenario\":\"network\",\"outcome\":\"Blocked\","
                "\"stage\":\"WSAStartup\",\"positive_control\":0,\"win32\":10107}\n";
        } else if (result == WSAEACCES) {
            covered = true;
            std::cout << "{\"suite\":\"PreparedNetwork\",\"scenario\":\"network\",\"outcome\":\"Pass\","
                "\"stage\":\"connect\",\"positive_control\":0,\"win32\":10013}\n";
        } else {
            throw std::runtime_error("Unexpected prepared network result: " + std::to_string(result));
        }
        grant.Close();
        profile.Close();
        return covered;
    }
}
