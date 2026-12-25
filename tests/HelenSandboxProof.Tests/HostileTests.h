#pragma once
#include "LoopbackEndpoint.h"
#include "NativeHostileProbe.h"
#include "RestrictedWorkerLauncher.h"
#include "LocalCapabilityPipe.h"
#include "WorkerStartupTrace.h"
#include "WorkerWinsockTrace.h"
#include <iostream>
#include <system_error>
namespace helen::sandbox::tests {
    /** @brief OS-denial tests use generated data and the same operation as an unrestricted positive control. */
    class HostileTests {
        /** @brief Records a separate catalog-read control and restricted result for opt-in diagnosis; this does not change network acceptance or prove WSAStartup's internal failure cause. */
        static void TraceWinsockCatalog(RestrictedWorkerLauncher& launcher,const std::filesystem::path& image) {
            const DWORD control=NativeHostileProbe::Run(L"winsock-catalog-read",L"");
            if (control!=ERROR_SUCCESS) { throw std::runtime_error("Winsock catalog diagnostic control failed: "+std::to_string(control)); }
            WorkerProcess worker=launcher.Launch(image,L"hostile|winsock-catalog-read|");
            worker.Resume();
            const DWORD result=worker.Wait(5000);
            std::cerr << "WINSOCK_CATALOG_READ positive_control=" << control << " restricted=" << result << '\n';
        }
        /** @brief Requires a reachable loopback control and reports Winsock initialization failure as blocked coverage. */
        static bool Network(RestrictedWorkerLauncher& launcher,const std::filesystem::path& image) {
            LoopbackEndpoint endpoint;
            if (NativeHostileProbe::Run(L"network",endpoint.GetPort())!=0) { throw std::runtime_error("Network positive control cannot connect"); }
            if (GetEnvironmentVariableW(L"HELEN_PROOF_NETWORK_TRACE",nullptr,0)!=0) { TraceWinsockCatalog(launcher,image); }
            const bool callTrace=GetEnvironmentVariableW(L"HELEN_PROOF_WINSOCK_CALL_TRACE",nullptr,0)!=0;
            auto worker=launcher.Launch(image,(callTrace?L"hostile|network-call-trace|":L"hostile|network|")+endpoint.GetPort());
            if (GetEnvironmentVariableW(L"HELEN_PROOF_WINSOCK_CALL_TRACE",nullptr,0)!=0) { WorkerWinsockTrace::Run(worker); }
            else if (GetEnvironmentVariableW(L"HELEN_PROOF_NETWORK_TRACE",nullptr,0)!=0) { WorkerStartupTrace::Run(worker); }
            else { worker.Resume(); }
            const DWORD result=worker.Wait(5000);
            if (result==(0x40000000U|WSASYSCALLFAILURE)) {
                std::cout << "{\"suite\":\"Hostile\",\"scenario\":\"network\",\"outcome\":\"Blocked\",\"stage\":\"WSAStartup\",\"positive_control\":0,\"win32\":10107}\n";
                return false;
            }
            if (result!=WSAEACCES) { throw std::runtime_error("Unexpected network result: "+std::to_string(result)); }
            std::cout << "{\"suite\":\"Hostile\",\"scenario\":\"network\",\"outcome\":\"Pass\",\"stage\":\"connect\",\"positive_control\":0,\"win32\":10013}\n";
            return true;
        }
        /** @brief Tests one concrete operation with an explicit OS error, not an absent report or timeout. */
        static void Check(RestrictedWorkerLauncher& launcher,const std::filesystem::path& image,const std::wstring& mode,const std::wstring& target,DWORD expected,bool controlAfter=false) {
            if (!controlAfter) {
                const DWORD control=NativeHostileProbe::Run(mode,target);
                if (control!=0) { throw std::runtime_error("Hostile positive control failed with error "+std::to_string(control)); }
            }
            auto worker=launcher.Launch(image,L"hostile|"+mode+L"|"+target);
            if (mode==L"network" && GetEnvironmentVariableW(L"HELEN_PROOF_NETWORK_TRACE",nullptr,0)!=0) { WorkerStartupTrace::Run(worker); }
            else { worker.Resume(); }
            const DWORD result=worker.Wait(5000);
            if (result!=expected) { throw std::runtime_error("Hostile denial mismatch: expected "+std::to_string(expected)+" got "+std::to_string(result)); }
            if (controlAfter && NativeHostileProbe::Run(mode,target)!=0) { throw std::runtime_error("Endpoint positive control failed"); }
            std::string scenario;
            for (wchar_t symbol:mode) {
                if ((symbol<L'a' || symbol>L'z') && symbol!=L'-') { throw std::invalid_argument("Scenario name is not an ASCII identifier"); }
                scenario+=static_cast<char>(symbol);
            }
            std::cout << "{\"suite\":\"Hostile\",\"scenario\":\"" << scenario << "\",\"outcome\":\"Pass\",\"positive_control\":0,\"win32\":" << result << "}\n";
        }
    public:
        /** @brief Exercises private-file and dangerous process access without reading personal data. */
        static bool Run(const std::filesystem::path& image) {
            const std::filesystem::path sentinel=image.parent_path()/L"private-sentinel.bin";
            NativeHandle file(CreateFileW(sentinel.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
            if (file.Get()==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Create generated sentinel"); }
            const char data[]="HelenHook generated proof data";
            DWORD written=0;
            if (!WriteFile(file.Get(),data,sizeof(data),&written,nullptr) || written!=sizeof(data)) { throw std::runtime_error("Sentinel setup write failed"); }
            AppContainerProfile profile;
            RestrictedWorkerLauncher launcher(profile);
            Check(launcher,image,L"file-read",sentinel.wstring(),ERROR_ACCESS_DENIED);
            Check(launcher,image,L"file-write",sentinel.wstring(),ERROR_ACCESS_DENIED);
            const std::wstring supervisor=std::to_wstring(GetCurrentProcessId());
            Check(launcher,image,L"process-read",supervisor,ERROR_ACCESS_DENIED);
            Check(launcher,image,L"process-write",supervisor,ERROR_ACCESS_DENIED);
            Check(launcher,image,L"process-duplicate",supervisor,ERROR_ACCESS_DENIED);
            Check(launcher,image,L"child",image.wstring(),ERROR_CHILD_PROCESS_BLOCKED);
            Check(launcher,image,L"memory",L"",ERROR_COMMITMENT_LIMIT);
            AppContainerProfile other;
            {
                LocalCapabilityPipe endpoint(other.GetSid());
                Check(launcher,image,L"pipe-open",endpoint.GetName(),ERROR_ACCESS_DENIED,true);
            }
            other.Close();
            Check(launcher,image,L"native-socket",L"",ERROR_ACCESS_DENIED);
            Check(launcher,image,L"native-socket-ipv-six",L"",ERROR_ACCESS_DENIED);
            Check(launcher,image,L"native-socket-udp",L"",ERROR_ACCESS_DENIED);
            Check(launcher,image,L"native-socket-udp-six",L"",ERROR_ACCESS_DENIED);
            const bool networkCovered=Network(launcher,image);
            launcher.Close(); profile.Close();
            return networkCovered;
        }
    };
}
