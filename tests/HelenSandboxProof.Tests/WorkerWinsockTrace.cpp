#include "WorkerWinsockTrace.h"
#include "NativeHandle.h"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <winternl.h>
namespace helen::sandbox::tests {
    WorkerWinsockTrace::WorkerWinsockTrace(WorkerProcess& worker) : Worker(worker) {}

    void WorkerWinsockTrace::Read(uintptr_t address, void* destination, SIZE_T size) const {
        SIZE_T copied = 0;
        if (address == 0 || size == 0 || size > 4096 ||
            !ReadProcessMemory(Worker.ProcessHandle(), reinterpret_cast<const void*>(address),
                destination, size, &copied) || copied != size) {
            throw std::runtime_error("Winsock trace remote read failed");
        }
    }

    uintptr_t WorkerWinsockTrace::ExportAddress(const wchar_t* module, const char* symbol, uintptr_t remoteBase) const {
        const HMODULE local = GetModuleHandleW(module);
        if (!local) { throw std::runtime_error("Winsock trace system module is not loaded locally"); }
        const FARPROC procedure = GetProcAddress(local, symbol);
        if (!procedure) { throw std::runtime_error("Winsock trace export is absent"); }
        const uintptr_t localBase = reinterpret_cast<uintptr_t>(local);
        const IMAGE_DOS_HEADER& localDos = *reinterpret_cast<const IMAGE_DOS_HEADER*>(local);
        IMAGE_DOS_HEADER remoteDos{};
        Read(remoteBase, &remoteDos, sizeof(remoteDos));
        if (remoteDos.e_magic != IMAGE_DOS_SIGNATURE || remoteDos.e_lfanew != localDos.e_lfanew ||
            remoteDos.e_lfanew <= 0 || remoteDos.e_lfanew > 4096) {
            throw std::runtime_error("Winsock trace DOS header mismatch");
        }
        const IMAGE_NT_HEADERS64& localNt = *reinterpret_cast<const IMAGE_NT_HEADERS64*>(localBase + localDos.e_lfanew);
        IMAGE_NT_HEADERS64 remoteNt{};
        Read(remoteBase + remoteDos.e_lfanew, &remoteNt, sizeof(remoteNt));
        if (remoteNt.Signature != IMAGE_NT_SIGNATURE || remoteNt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
            remoteNt.FileHeader.TimeDateStamp != localNt.FileHeader.TimeDateStamp ||
            remoteNt.OptionalHeader.SizeOfImage != localNt.OptionalHeader.SizeOfImage) {
            throw std::runtime_error("Winsock trace system image mismatch");
        }
        const uintptr_t offset = reinterpret_cast<uintptr_t>(procedure) - localBase;
        if (offset >= remoteNt.OptionalHeader.SizeOfImage) {
            throw std::runtime_error("Winsock trace forwarded export is unsupported");
        }
        return remoteBase + offset;
    }

    void WorkerWinsockTrace::ImageLoaded(HANDLE image, uintptr_t remoteBase) {
#ifdef _WIN64
        if (!image || image == INVALID_HANDLE_VALUE) { throw std::runtime_error("Winsock trace image handle absent"); }
        std::array<wchar_t, 32768> path{};
        const DWORD length = GetFinalPathNameByHandleW(image, path.data(), static_cast<DWORD>(path.size()), 0);
        if (length == 0 || length >= path.size()) { throw std::runtime_error("Winsock trace module path unavailable"); }
        const std::wstring remotePath(path.data());
        const size_t separator = remotePath.find_last_of(L"\\");
        if (separator == std::wstring::npos) { throw std::runtime_error("Winsock trace module path invalid"); }
        const std::wstring name = remotePath.substr(separator + 1);
        if (_wcsicmp(name.c_str(), L"ntdll.dll") != 0 && _wcsicmp(name.c_str(), L"ws2_32.dll") != 0) { return; }
        const HMODULE local = GetModuleHandleW(name.c_str());
        std::array<wchar_t, 32768> localPath{};
        const DWORD localLength = GetModuleFileNameW(local, localPath.data(), static_cast<DWORD>(localPath.size()));
        if (!local || localLength == 0 || localLength >= localPath.size() ||
            _wcsicmp(remotePath.c_str(), (std::wstring(L"\\\\?\\") + localPath.data()).c_str()) != 0) {
            throw std::runtime_error("Winsock trace remote module is not the same system file");
        }
        if (_wcsicmp(name.c_str(), L"ntdll.dll") == 0) { NativeBase = remoteBase; return; }
        WinsockBase = remoteBase;
#else
        (void)image; (void)remoteBase;
        throw std::runtime_error("Winsock call trace requires an x64 supervisor");
#endif
    }

    void WorkerWinsockTrace::Arm() {
#ifdef _WIN64
        if (!WinsockBase || Entered) { throw std::runtime_error("Winsock trace ready event out of order"); }
        const uintptr_t remoteBase = *WinsockBase;
        if (!NativeBase || !InitialThread) { throw std::runtime_error("Winsock trace initialization order invalid"); }
        NativeHandle thread(OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, *InitialThread));
        if (!thread.Get() || GetProcessIdOfThread(thread.Get()) != Worker.ProcessId()) {
            throw std::runtime_error("Winsock trace initial-thread identity mismatch");
        }
        CONTEXT context{};
        context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
        if (!GetThreadContext(thread.Get(), &context) || (context.Dr7 & 0xff) != 0) {
            throw std::runtime_error("Winsock trace debug registers already owned");
        }
        context.Dr0 = ExportAddress(L"ws2_32.dll", "WSAStartup", remoteBase);
        context.Dr1 = ExportAddress(L"ntdll.dll", "NtOpenKey", *NativeBase);
        context.Dr2 = ExportAddress(L"ntdll.dll", "NtOpenKeyEx", *NativeBase);
        context.Dr3 = 0;
        context.Dr6 = 0;
        context.Dr7 = 1;
        if (!SetThreadContext(thread.Get(), &context)) { throw std::runtime_error("Winsock trace arm failed"); }
        std::cerr << "WINSOCK_TRACE_ARM ws2_base=0x" << std::hex << remoteBase << std::dec << '\n';
#else
        throw std::runtime_error("Winsock call trace requires an x64 supervisor");
#endif
    }

    void WorkerWinsockTrace::RegistryEntry(const CONTEXT& context, const char* operation) {
#ifdef _WIN64
        OBJECT_ATTRIBUTES attributes{};
        Read(context.R8, &attributes, sizeof(attributes));
        if (attributes.Length != sizeof(attributes) || !attributes.ObjectName) {
            throw std::runtime_error("Winsock trace registry attributes invalid");
        }
        UNICODE_STRING name{};
        Read(reinterpret_cast<uintptr_t>(attributes.ObjectName), &name, sizeof(name));
        if (name.Length == 0 || name.Length > 2048 || name.Length % sizeof(wchar_t) != 0 ||
            name.Length > name.MaximumLength || !name.Buffer) {
            throw std::runtime_error("Winsock trace registry name invalid");
        }
        std::wstring text(name.Length / sizeof(wchar_t), L'\0');
        Read(reinterpret_cast<uintptr_t>(name.Buffer), text.data(), name.Length);
        for (const wchar_t character : text) {
            if (character < 32) { throw std::runtime_error("Winsock trace registry name contains control characters"); }
        }
        uintptr_t caller = 0;
        Read(context.Rsp, &caller, sizeof(caller));
        std::cerr << "WINSOCK_REGISTRY_ENTER " << operation << " access=0x" << std::hex
            << context.Rdx << " root=0x" << reinterpret_cast<uintptr_t>(attributes.RootDirectory)
            << " caller=0x" << caller << std::dec << '\n';
        std::wcerr << L"WINSOCK_REGISTRY_PATH " << text << L'\n';
#else
        (void)context; (void)operation;
        throw std::runtime_error("Winsock call trace requires an x64 supervisor");
#endif
    }

    bool WorkerWinsockTrace::Exception(DWORD threadId) {
#ifdef _WIN64
        if (!InitialThread || threadId != *InitialThread) { return false; }
        NativeHandle thread(OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, threadId));
        if (!thread.Get() || GetProcessIdOfThread(thread.Get()) != Worker.ProcessId()) {
            throw std::runtime_error("Winsock trace exception-thread identity mismatch");
        }
        CONTEXT context{};
        context.ContextFlags = CONTEXT_DEBUG_REGISTERS | CONTEXT_CONTROL | CONTEXT_INTEGER;
        if (!GetThreadContext(thread.Get(), &context)) { throw std::runtime_error("Winsock trace context query failed"); }
        const DWORD64 hit = context.Dr6 & 15;
        if (hit == 1 && context.Rip == context.Dr0 && !Entered) {
            uintptr_t caller = 0;
            Read(context.Rsp, &caller, sizeof(caller));
            if (caller == 0) { throw std::runtime_error("Winsock trace startup return absent"); }
            Entered = true;
            context.Dr0 = caller;
            context.Dr7 = 0x15;
            std::cerr << "WINSOCK_STARTUP_ENTER version=0x" << std::hex << context.Rcx << std::dec << '\n';
        } else if (hit == 1 && context.Rip == context.Dr0 && Entered && !Completed) {
            if (RegistryPending) { throw std::runtime_error("Winsock trace registry return missing"); }
            Completed = true;
            context.Dr7 = 0;
            std::cerr << "WINSOCK_STARTUP_RETURN result=" << static_cast<DWORD>(context.Rax) << '\n';
        } else if ((hit == 2 || hit == 4) && Entered && !Completed &&
            context.Rip == (hit == 2 ? context.Dr1 : context.Dr2)) {
            if (RegistryPending) { throw std::runtime_error("Winsock trace nested registry syscall unsupported"); }
            RegistryEntry(context, hit == 2 ? "NtOpenKey" : "NtOpenKeyEx");
            uintptr_t caller = 0;
            Read(context.Rsp, &caller, sizeof(caller));
            if (caller == 0) { throw std::runtime_error("Winsock trace registry return absent"); }
            RegistryPending = true;
            context.Dr3 = caller;
            context.Dr7 |= 0x40;
        } else if (hit == 8 && RegistryPending && context.Rip == context.Dr3) {
            std::cerr << "WINSOCK_REGISTRY_RETURN ntstatus=0x" << std::hex
                << static_cast<DWORD>(context.Rax) << std::dec << '\n';
            RegistryPending = false;
            context.Dr3 = 0;
            context.Dr7 &= ~DWORD64{0x40};
        } else { return false; }
        context.Dr6 = 0;
        context.EFlags |= 0x10000;
        if (!SetThreadContext(thread.Get(), &context)) { throw std::runtime_error("Winsock trace context update failed"); }
        return true;
#else
        (void)threadId;
        throw std::runtime_error("Winsock call trace requires an x64 supervisor");
#endif
    }

    void WorkerWinsockTrace::Observe() {
        const ULONGLONG deadline = GetTickCount64() + 5000;
        while (GetTickCount64() < deadline) {
            DEBUG_EVENT event{};
            if (!WaitForDebugEvent(&event, 250)) {
                if (GetLastError() == ERROR_SEM_TIMEOUT) { continue; }
                throw std::runtime_error("Winsock trace debug wait failed");
            }
            if (event.dwProcessId != Worker.ProcessId()) { throw std::runtime_error("Winsock trace foreign process event"); }
            DWORD disposition = DBG_CONTINUE;
            if (event.dwDebugEventCode == CREATE_PROCESS_DEBUG_EVENT) {
                NativeHandle image(event.u.CreateProcessInfo.hFile);
                NativeHandle process(event.u.CreateProcessInfo.hProcess);
                NativeHandle thread(event.u.CreateProcessInfo.hThread);
                if (InitialThread) { throw std::runtime_error("Winsock trace duplicate initial thread"); }
                InitialThread = event.dwThreadId;
                if (ResumeThread(thread.Get()) == static_cast<DWORD>(-1)) {
                    throw std::runtime_error("Winsock trace initial resume failed");
                }
            } else if (event.dwDebugEventCode == CREATE_THREAD_DEBUG_EVENT) {
                NativeHandle thread(event.u.CreateThread.hThread);
            } else if (event.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT) {
                NativeHandle image(event.u.LoadDll.hFile);
                ImageLoaded(image.Get(), reinterpret_cast<uintptr_t>(event.u.LoadDll.lpBaseOfDll));
            } else if (event.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
                const DWORD code = event.u.Exception.ExceptionRecord.ExceptionCode;
                if (code == EXCEPTION_SINGLE_STEP && Exception(event.dwThreadId)) { disposition = DBG_CONTINUE; }
                else if (code != EXCEPTION_BREAKPOINT) { disposition = DBG_EXCEPTION_NOT_HANDLED; }
            } else if (event.dwDebugEventCode == OUTPUT_DEBUG_STRING_EVENT) {
                const OUTPUT_DEBUG_STRING_INFO& output = event.u.DebugString;
                constexpr char ready[] = "HELEN_WINSOCK_TRACE_READY";
                if (!output.fUnicode && output.nDebugStringLength == sizeof(ready)) {
                    std::array<char, sizeof(ready)> text{};
                    Read(reinterpret_cast<uintptr_t>(output.lpDebugStringData), text.data(), text.size());
                    if (std::memcmp(text.data(), ready, sizeof(ready)) == 0) {
                        if (!InitialThread || event.dwThreadId != *InitialThread) {
                            throw std::runtime_error("Winsock trace ready event is on another thread");
                        }
                        Arm();
                    }
                }
            } else if (event.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
                std::cerr << "WINSOCK_TRACE_EXIT code=0x" << std::hex << event.u.ExitProcess.dwExitCode << std::dec << '\n';
                if (!ContinueDebugEvent(event.dwProcessId, event.dwThreadId, DBG_CONTINUE)) {
                    throw std::runtime_error("Winsock trace exit continuation failed");
                }
                if (!Completed) { throw std::runtime_error("Winsock trace did not observe startup return"); }
                return;
            }
            if (!ContinueDebugEvent(event.dwProcessId, event.dwThreadId, disposition)) {
                throw std::runtime_error("Winsock trace continuation failed");
            }
        }
        throw std::runtime_error("Winsock trace deadline expired");
    }

    void WorkerWinsockTrace::Run(WorkerProcess& worker) {
#ifdef _WIN64
        BOOL wow64 = FALSE;
        if (!IsWow64Process(worker.ProcessHandle(), &wow64) || wow64) {
            throw std::runtime_error("Winsock call trace requires x64 supervisor and worker");
        }
        if (!DebugActiveProcess(worker.ProcessId())) { throw std::runtime_error("Winsock trace attach failed"); }
        try {
            WorkerWinsockTrace trace(worker);
            trace.Observe();
        } catch (...) {
            worker.Terminate();
            if (!DebugActiveProcessStop(worker.ProcessId())) { std::cerr << "WINSOCK_TRACE_DETACH_FAILURE\n"; }
            (void)worker.Wait(5000);
            throw;
        }
#else
        (void)worker;
        throw std::runtime_error("Winsock call trace requires x64 supervisor and worker");
#endif
    }
}
