#include "WinsockScope.h"
#include "SocketHandle.h"
#include "NativeHostileProbe.h"
#include "NativeSocketProbe.h"
#include "NativeCpuProbe.h"
#include <stdexcept>
#include "NativeHandle.h"
#include <system_error>
#include <memory>
#include <type_traits>
namespace helen::sandbox::tests {
    DWORD NativeHostileProbe::RunPreparedNetwork(const std::wstring& descriptor) {
        const size_t split=descriptor.find(L'|',5);
        if (!descriptor.starts_with(L"live|") || split==std::wstring::npos || split==5) {
            throw std::invalid_argument("Prepared network descriptor invalid");
        }
        const std::wstring process=descriptor.substr(5,split-5);
        size_t consumed=0;
        const unsigned long processId=std::stoul(process,&consumed);
        if (processId==0 || consumed!=process.size() || process.find_first_not_of(L"0123456789")!=std::wstring::npos) {
            throw std::invalid_argument("Prepared network supervisor identity invalid");
        }
        const std::wstring prefix=L"\\\\.\\pipe\\HelenHookProof-prepared-";
        const std::wstring endpoint=descriptor.substr(split+1);
        if (!endpoint.starts_with(prefix)) { throw std::invalid_argument("Prepared network fixture endpoint invalid"); }
        const std::wstring mode=endpoint.substr(prefix.size());
        if (mode==L"native-socket" || mode==L"native-socket-ipv-six" ||
            mode==L"native-socket-udp" || mode==L"native-socket-udp-six") { return Run(mode,L""); }
        if (mode.starts_with(L"network-")) { return Run(L"network",mode.substr(8)); }
        throw std::invalid_argument("Unknown prepared network fixture");
    }
    DWORD NativeHostileProbe::ReadWinsockCatalog() {
        HKEY opened=nullptr;
        const LSTATUS status=RegOpenKeyExW(HKEY_LOCAL_MACHINE,
            L"SYSTEM\\CurrentControlSet\\Services\\WinSock2\\Parameters",0,KEY_READ,&opened);
        if (status!=ERROR_SUCCESS) { return static_cast<DWORD>(status); }
        const std::unique_ptr<std::remove_pointer_t<HKEY>,decltype(&RegCloseKey)> key(opened,&RegCloseKey);
        return ERROR_SUCCESS;
    }
    DWORD NativeHostileProbe::Run(const std::wstring& mode,const std::wstring& target) {
        if (mode==L"cpu-burn") { return NativeCpuProbe::Run(); }
        else if (mode==L"winsock-catalog-read") { return ReadWinsockCatalog(); }
        else if (mode==L"native-socket") { return NativeSocketProbe::Open(false,false); }
        else if (mode==L"native-socket-ipv-six") { return NativeSocketProbe::Open(true,false); }
        else if (mode==L"native-socket-udp") { return NativeSocketProbe::Open(false,true); }
        else if (mode==L"native-socket-udp-six") { return NativeSocketProbe::Open(true,true); }
        else if (mode==L"file-read" || mode==L"file-write") {
            NativeHandle file(CreateFileW(target.c_str(),mode==L"file-read"?GENERIC_READ:GENERIC_WRITE,
                FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
            if (file.Get()==INVALID_HANDLE_VALUE) { return GetLastError(); }
            if (mode==L"file-read") {
                char value=0; DWORD read=0;
                if (!ReadFile(file.Get(),&value,1,&read,nullptr)) { return GetLastError(); }
                if (read!=1) { throw std::runtime_error("Sentinel was empty"); }
            }
            return ERROR_SUCCESS;
        } else if (mode==L"process-read" || mode==L"process-write" || mode==L"process-duplicate") {
            size_t consumed=0;
            const DWORD pid=std::stoul(target,&consumed);
            if (pid==0 || consumed!=target.size()) { throw std::invalid_argument("Fixture process ID invalid"); }
            const DWORD access=mode==L"process-read"?PROCESS_VM_READ:(mode==L"process-write"?PROCESS_VM_WRITE:PROCESS_DUP_HANDLE);
            NativeHandle process(OpenProcess(access,FALSE,pid));
            return process.Get()?ERROR_SUCCESS:GetLastError();
        } else if (mode==L"child") {
            if (target.find(L'"')!=std::wstring::npos) { throw std::invalid_argument("Fixture image quoting invalid"); }
            std::wstring command=L"\""+target+L"\" \"probe\"";
            STARTUPINFOW startup{}; startup.cb=sizeof(startup);
            PROCESS_INFORMATION created{};
            if (!CreateProcessW(target.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_SUSPENDED|DETACHED_PROCESS,nullptr,nullptr,&startup,&created)) { return GetLastError(); }
            NativeHandle process(created.hProcess);
            NativeHandle thread(created.hThread);
            if (!TerminateProcess(process.Get(),125) || WaitForSingleObject(process.Get(),5000)!=WAIT_OBJECT_0) { throw std::runtime_error("Positive-control child cleanup failed"); }
            return ERROR_SUCCESS;
        }
        else if (mode==L"pipe-open") {
            if (!target.starts_with(L"\\\\.\\pipe\\HelenHookProof-")) { throw std::invalid_argument("Hostile pipe target outside fixture namespace"); }
            NativeHandle pipe(CreateFileW(target.c_str(),FILE_READ_DATA|FILE_WRITE_DATA|FILE_READ_ATTRIBUTES|FILE_WRITE_ATTRIBUTES|SYNCHRONIZE,
                0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_ANONYMOUS,nullptr));
            return pipe.Get()==INVALID_HANDLE_VALUE?GetLastError():ERROR_SUCCESS;
        } else if (mode==L"memory") {
            void* allocation=VirtualAlloc(nullptr,192ULL*1024*1024,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
            if (!allocation) { return GetLastError(); }
            if (!VirtualFree(allocation,0,MEM_RELEASE)) { throw std::runtime_error("Memory control cleanup failed"); }
            return ERROR_SUCCESS;
        } else if (mode==L"network" || mode==L"network-call-trace") {
            size_t consumed=0;
            const unsigned long port=std::stoul(target,&consumed);
            if (port==0 || port>65535 || consumed!=target.size()) { throw std::invalid_argument("Invalid loopback probe port"); }
            if (mode==L"network-call-trace") { OutputDebugStringA("HELEN_WINSOCK_TRACE_READY"); }
            WinsockScope runtime;
            SocketHandle client(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP));
            if (client.Get()==INVALID_SOCKET) { throw std::system_error(WSAGetLastError(),std::system_category(),"Network socket creation"); }
            u_long nonblocking=1;
            if (ioctlsocket(client.Get(),FIONBIO,&nonblocking)!=0) { throw std::system_error(WSAGetLastError(),std::system_category(),"Nonblocking probe setup"); }
            sockaddr_in address{}; address.sin_family=AF_INET; address.sin_addr.s_addr=htonl(INADDR_LOOPBACK); address.sin_port=htons(static_cast<u_short>(port));
            if (connect(client.Get(),reinterpret_cast<const sockaddr*>(&address),sizeof(address))==0) { return ERROR_SUCCESS; }
            const int error=WSAGetLastError();
            if (error!=WSAEWOULDBLOCK) { return static_cast<DWORD>(error); }
            fd_set writable{}; fd_set failed{};
            FD_ZERO(&writable); FD_ZERO(&failed); FD_SET(client.Get(),&writable); FD_SET(client.Get(),&failed);
            timeval deadline{2,0};
            const int ready=select(0,nullptr,&writable,&failed,&deadline);
            if (ready==0) { return WSAETIMEDOUT; }
            if (ready==SOCKET_ERROR) { throw std::runtime_error("Network probe select failed"); }
            int result=0; int length=sizeof(result);
            if (getsockopt(client.Get(),SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&result),&length)!=0) { throw std::runtime_error("Network result query failed"); }
            return static_cast<DWORD>(result);
        }
        throw std::invalid_argument("Unknown native hostile fixture");
    }
}
