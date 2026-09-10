#pragma once
#include "LocalCapabilityPipe.h"
#include "RestrictedWorkerLauncher.h"
#include <filesystem>
#include <stdexcept>
#include <iostream>
#include "ProofCapabilityService.h"
namespace helen::sandbox::tests {
    /** @brief Exercises real LPAC-to-supervisor transport; missing communication cannot count as denial. */
    class BridgeTests {
        /** @brief Tests PID and container checks independently while both candidates are real restricted workers. */
        static void WrongPeer(const std::filesystem::path& image,bool wrongContainer) {
            AppContainerProfile profile;
            AppContainerProfile other;
            RestrictedWorkerLauncher launcher(profile);
            {
                LocalCapabilityPipe pipe(profile.GetSid());
                auto expected=launcher.Launch(image,L"hang");
                auto actual=launcher.Launch(image,L"bridge|"+std::to_wstring(GetCurrentProcessId())+L"|"+pipe.GetName());
                actual.Resume();
                bool rejected=false;
                try { pipe.Serve(wrongContainer?actual:expected,wrongContainer?other.GetSid():profile.GetSid()); }
                catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) { throw std::runtime_error("Wrong process/container received capability authority"); }
                const DWORD exitCode=actual.Wait(5000);
                if (exitCode!=1000+ERROR_BROKEN_PIPE && exitCode!=1000+ERROR_PIPE_NOT_CONNECTED) { throw std::runtime_error("Rejected peer did not observe closed handshake"); }
                expected.Terminate(); (void)expected.Wait(5000);
            }
            launcher.Close(); profile.Close(); other.Close();
        }
        /** @brief Ensures the worker refuses a real endpoint whose server does not match the launch identity. */
        static void WrongServer(const std::filesystem::path& image) {
            AppContainerProfile profile;
            RestrictedWorkerLauncher launcher(profile);
            {
                LocalCapabilityPipe pipe(profile.GetSid());
                auto worker=launcher.Launch(image,L"bridge|"+std::to_wstring(GetCurrentProcessId()+1)+L"|"+pipe.GetName());
                worker.Resume();
                bool closed=false;
                DWORD closeError=0;
                try { pipe.Serve(worker,profile.GetSid()); }
                catch (const std::system_error& error) { closeError=static_cast<DWORD>(error.code().value()); closed=closeError==ERROR_BROKEN_PIPE || closeError==ERROR_PIPE_NOT_CONNECTED || closeError==ERROR_NO_DATA; }
                // The server can also observe that the peer exited before issuing the handshake.
                catch (const std::invalid_argument&) { closed=true; }
                const DWORD exitCode=worker.Wait(5000);
                if (!closed || exitCode!=3) { throw std::runtime_error("Mismatched-server result: pipe error "+std::to_string(closeError)+" worker exit "+std::to_string(exitCode)); }
            }
            launcher.Close(); profile.Close();
        }
        /** @brief Requires the exact rejection category and confirms the worker observes closure, not a response. */
        static void Rejection(const std::filesystem::path& image,const std::wstring& mode,unsigned requests,DWORD expected) {
            AppContainerProfile profile;
            RestrictedWorkerLauncher launcher(profile);
            {
                LocalCapabilityPipe pipe(profile.GetSid());
                auto worker=launcher.Launch(image,L"bridge|"+std::to_wstring(GetCurrentProcessId())+L"|"+pipe.GetName()+L"|"+mode);
                worker.Resume();
                DWORD observed=0;
                try { pipe.Serve(worker,profile.GetSid(),requests); }
                catch (const std::invalid_argument&) { observed=ERROR_INVALID_DATA; }
                catch (const std::system_error& error) { observed=static_cast<DWORD>(error.code().value()); }
                if (observed!=expected) { throw std::runtime_error("Bridge rejection mismatch: expected "+std::to_string(expected)+" got "+std::to_string(observed)); }
                if (mode==L"hang") {
                    if (WaitForSingleObject(worker.ProcessHandle(),0)!=WAIT_TIMEOUT) { throw std::runtime_error("Hang fixture unexpectedly exited"); }
                    std::array<std::byte,16> identity{}; identity[0]=std::byte{1};
                    const BridgeMessage local{1,BridgeOperation::ReadSnapshot,1,identity,0};
                    if (ProofCapabilityService::Execute(local).Value!=42) { throw std::runtime_error("Local callback depends on hung worker"); }
                    worker.Terminate(); if (worker.Wait(5000)!=125) { throw std::runtime_error("Hung worker teardown failed"); }
                }
                else if (worker.Wait(5000)!=0) { throw std::runtime_error("Hostile worker did not observe connection closure"); }
            }
            launcher.Close(); profile.Close();
        }
    public:
        /** @brief Requires an authenticated worker to receive the literal snapshot result and exit successfully. */
        static void Run(const std::filesystem::path& image) {
            AppContainerProfile profile;
            RestrictedWorkerLauncher launcher(profile);
            {
                LocalCapabilityPipe pipe(profile.GetSid());
                auto worker=launcher.Launch(image,L"bridge|"+std::to_wstring(GetCurrentProcessId())+L"|"+pipe.GetName());
                worker.Resume();
                try { pipe.Serve(worker,profile.GetSid()); }
                catch (...) {
                    DWORD exitCode=0;
                    if (GetExitCodeProcess(worker.ProcessHandle(),&exitCode)) { std::cerr << "BRIDGE_WORKER_EXIT " << exitCode << '\n'; }
                    throw;
                }
                if (worker.Wait(5000)!=42) { throw std::runtime_error("Worker did not receive authenticated snapshot"); }
            }
            launcher.Close();
            profile.Close();
            Rejection(image,L"replay",2,ERROR_INVALID_DATA);
            Rejection(image,L"decrease",2,ERROR_INVALID_DATA);
            Rejection(image,L"wrong-session",1,ERROR_INVALID_DATA);
            Rejection(image,L"unknown",1,ERROR_INVALID_DATA);
            Rejection(image,L"oversized",1,ERROR_MORE_DATA);
            Rejection(image,L"disconnect",1,ERROR_BROKEN_PIPE);
            Rejection(image,L"hang",1,ERROR_TIMEOUT);
            WrongPeer(image,false);
            WrongPeer(image,true);
            WrongServer(image);
        }
    };
}
