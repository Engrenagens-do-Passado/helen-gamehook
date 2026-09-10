#pragma once
#include "WorkerProcess.h"
#include "NativeHandle.h"
#include <array>
#include <iostream>
#include <stdexcept>
#include <winternl.h>
namespace helen::sandbox::tests {
    /** @brief Opt-in diagnostic debugger for this fixture's owned, still-suspended worker only. */
    class WorkerStartupTrace {
        /** @brief Enables loader-only diagnostics in the owned fixture PEB; no game or security fields are changed. */
        static void EnableLoaderDetails(WorkerProcess& worker) {
            BOOL hostWow64=FALSE;
            BOOL workerWow64=FALSE;
            if (!IsWow64Process(GetCurrentProcess(),&hostWow64) || !IsWow64Process(worker.ProcessHandle(),&workerWow64) || hostWow64!=workerWow64) {
                throw std::runtime_error("Fixture loader details require matching supervisor and worker architectures");
            }
            PROCESS_BASIC_INFORMATION information{};
            if (NtQueryInformationProcess(worker.ProcessHandle(),ProcessBasicInformation,&information,sizeof(information),nullptr)!=0) {
                throw std::runtime_error("Fixture PEB query failed");
            }
            // Architecture-specific NtGlobalFlag offset, used only in this opt-in diagnostic.
            constexpr size_t flagOffset=sizeof(void*)==8?0xbc:0x68;
            auto* address=reinterpret_cast<unsigned char*>(information.PebBaseAddress)+flagOffset;
            ULONG flags=0;
            SIZE_T copied=0;
            if (!ReadProcessMemory(worker.ProcessHandle(),address,&flags,sizeof(flags),&copied) || copied!=sizeof(flags)) {
                throw std::runtime_error("Fixture loader flag read failed");
            }
            flags|=2;
            if (!WriteProcessMemory(worker.ProcessHandle(),address,&flags,sizeof(flags),&copied) || copied!=sizeof(flags)) {
                throw std::runtime_error("Fixture loader flag write failed");
            }
        }
    public:
        /** @brief Captures loader events for at most five seconds, without changing worker permissions. */
        static void Run(WorkerProcess& worker) {
            EnableLoaderDetails(worker);
            if (!DebugActiveProcess(worker.ProcessId())) { throw std::runtime_error("Fixture debugger attach failed"); }
            try {
                const ULONGLONG deadline=GetTickCount64()+5000;
                while (GetTickCount64()<deadline) {
                    DEBUG_EVENT event{};
                    if (!WaitForDebugEvent(&event,500)) {
                        if (GetLastError()==ERROR_SEM_TIMEOUT) { continue; }
                        throw std::runtime_error("Fixture debugger wait failed");
                    }
                    DWORD disposition=DBG_CONTINUE;
                    if (event.dwDebugEventCode==CREATE_PROCESS_DEBUG_EVENT) {
                        NativeHandle image(event.u.CreateProcessInfo.hFile);
                        NativeHandle process(event.u.CreateProcessInfo.hProcess);
                        NativeHandle thread(event.u.CreateProcessInfo.hThread);
                        const DWORD suspended=ResumeThread(thread.Get());
                        if (suspended==static_cast<DWORD>(-1)) { throw std::runtime_error("Fixture debugger initial-thread resume failed"); }
                        std::cerr << "LOADER_INITIAL_SUSPEND_COUNT " << suspended << '\n';
                    } else if (event.dwDebugEventCode==CREATE_THREAD_DEBUG_EVENT) {
                        NativeHandle thread(event.u.CreateThread.hThread);
                    } else if (event.dwDebugEventCode==LOAD_DLL_DEBUG_EVENT) {
                        NativeHandle image(event.u.LoadDll.hFile);
                        std::array<wchar_t,32768> path{};
                        const DWORD length=GetFinalPathNameByHandleW(image.Get(),path.data(),static_cast<DWORD>(path.size()),0);
                        if (length>0 && length<path.size()) { std::wcerr << L"LOADER_IMAGE " << path.data() << L'\n'; }
                    } else if (event.dwDebugEventCode==OUTPUT_DEBUG_STRING_EVENT) {
                        const auto& output=event.u.DebugString;
                        std::array<char,8192> bytes{};
                        const SIZE_T requested=static_cast<SIZE_T>(output.nDebugStringLength)*(output.fUnicode?sizeof(wchar_t):1);
                        SIZE_T received=0;
                        if (requested>0 && requested<bytes.size() && ReadProcessMemory(worker.ProcessHandle(),output.lpDebugStringData,bytes.data(),requested,&received) && received==requested) {
                            if (!output.fUnicode) { std::cerr << "LOADER_TEXT " << bytes.data() << '\n'; }
                        }
                    } else if (event.dwDebugEventCode==EXCEPTION_DEBUG_EVENT) {
                        const DWORD code=event.u.Exception.ExceptionRecord.ExceptionCode;
                        std::cerr << "LOADER_EXCEPTION " << std::hex << code << std::dec << '\n';
                        if (code!=EXCEPTION_BREAKPOINT) { disposition=DBG_EXCEPTION_NOT_HANDLED; }
                    } else if (event.dwDebugEventCode==EXIT_PROCESS_DEBUG_EVENT) {
                        std::cerr << "LOADER_EXIT " << std::hex << event.u.ExitProcess.dwExitCode << std::dec << '\n';
                        if (!ContinueDebugEvent(event.dwProcessId,event.dwThreadId,DBG_CONTINUE)) { throw std::runtime_error("Fixture debugger exit continuation failed"); }
                        return;
                    }
                    if (!ContinueDebugEvent(event.dwProcessId,event.dwThreadId,disposition)) { throw std::runtime_error("Fixture debugger continuation failed"); }
                }
                throw std::runtime_error("Fixture debugger deadline expired");
            } catch (...) {
                if (!DebugActiveProcessStop(worker.ProcessId())) { std::cerr << "DEBUGGER_CLEANUP_FAILURE\n"; }
                throw;
            }
        }
    };
}
