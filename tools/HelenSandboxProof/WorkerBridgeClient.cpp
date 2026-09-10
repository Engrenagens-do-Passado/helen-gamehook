#include "WorkerBridgeClient.h"
#include "PipeIo.h"
#include "NativeHandle.h"
#include "BridgeCodec.h"
#include <system_error>
#include <array>
namespace helen::sandbox {
    int WorkerBridgeClient::Run(const std::wstring& argument) {
        const size_t split=argument.find(L'|',7);
        if (!argument.starts_with(L"bridge|") || split==std::wstring::npos) { throw std::invalid_argument("Invalid bridge launch argument"); }
        const std::wstring identity=argument.substr(7,split-7);
        size_t consumed=0;
        const unsigned long expected=std::stoul(identity,&consumed);
        if (consumed!=identity.size() || expected==0) { throw std::invalid_argument("Invalid expected server PID"); }
        const size_t modeSplit=argument.find(L'|',split+1);
        const std::wstring name=argument.substr(split+1,modeSplit==std::wstring::npos?std::wstring::npos:modeSplit-split-1);
        const std::wstring mode=modeSplit==std::wstring::npos?L"valid":argument.substr(modeSplit+1);
        if (mode!=L"valid" && mode!=L"replay" && mode!=L"decrease" && mode!=L"wrong-session" && mode!=L"oversized" && mode!=L"disconnect" && mode!=L"hang" && mode!=L"unknown") { throw std::invalid_argument("Unknown fixture mode"); }
        if (!name.starts_with(L"\\\\.\\pipe\\HelenHookProof-") || name.size()>256) { throw std::invalid_argument("Bridge endpoint outside local namespace"); }
        NativeHandle pipe(CreateFileW(name.c_str(),FILE_READ_DATA|FILE_WRITE_DATA|FILE_READ_ATTRIBUTES|FILE_WRITE_ATTRIBUTES|SYNCHRONIZE,
            0,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_ANONYMOUS,nullptr));
        if (pipe.Get()==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Open capability pipe"); }
        ULONG server=0;
        if (!GetNamedPipeServerProcessId(pipe.Get(),&server)) { throw std::system_error(GetLastError(),std::system_category(),"Server PID query"); }
        if (server!=expected) { throw std::invalid_argument("Unexpected pipe server"); }
        DWORD readMode=PIPE_READMODE_MESSAGE;
        if (!SetNamedPipeHandleState(pipe.Get(),&readMode,nullptr,nullptr)) { throw std::system_error(GetLastError(),std::system_category(),"Client message mode"); }
        std::array<std::byte,16> session{};
        PipeIo::Read(pipe.Get(),session);
        if (mode==L"disconnect") { return 0; }
        if (mode==L"hang") { Sleep(INFINITE); }
        BridgeMessage request{1,BridgeOperation::ReadSnapshot,mode==L"decrease"?2ULL:1ULL,session,0};
        const unsigned count=(mode==L"replay" || mode==L"decrease")?2:1;
        for (unsigned index=0;index<count;++index) {
            if (mode==L"decrease" && index==1) { request.RequestId=1; }
            if (mode==L"wrong-session") { request.SessionId[0]^=std::byte{1}; }
            auto wire=BridgeCodec::Encode(request);
            if (mode==L"oversized") { wire.push_back(std::byte{0}); }
            if (mode==L"unknown") { wire[6]=std::byte{99}; }
            PipeIo::Write(pipe.Get(),wire);
            std::array<std::byte,40> bytes{};
            const bool expectRejection=mode!=L"valid" && (count==1 || index==1);
            try { PipeIo::Read(pipe.Get(),bytes); }
            catch (const std::system_error& error) {
                if (expectRejection && (error.code().value()==ERROR_BROKEN_PIPE || error.code().value()==ERROR_PIPE_NOT_CONNECTED)) { return 0; }
                throw;
            }
            if (expectRejection) { return 44; }
            const BridgeMessage response=BridgeCodec::Decode(bytes);
            if (response.Operation!=BridgeOperation::Snapshot || response.RequestId!=request.RequestId || response.SessionId!=session || response.Value!=42) { throw std::invalid_argument("Unexpected snapshot reply"); }
        }
        return 42;
    }
}
