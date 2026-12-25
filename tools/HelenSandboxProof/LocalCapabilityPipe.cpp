#include "LocalCapabilityPipe.h"
#include "WorkerTokenPolicy.h"
#include "BridgeCodec.h"
#include "ProofCapabilityService.h"
#include "WorkerSession.h"
#include "PipeIo.h"
#include "ScriptCompletionCodec.h"
#include <sddl.h>
#include <bcrypt.h>
#include <memory>
#include <array>
#include <system_error>
namespace {
    /** @brief Converts a valid SID without retaining the API allocation. */
    std::wstring SidText(PSID sid) {
        LPWSTR raw=nullptr;
        if (!ConvertSidToStringSidW(sid,&raw)) { throw std::system_error(GetLastError(),std::system_category(),"SID text"); }
        std::unique_ptr<void,decltype(&LocalFree)> owner(raw,LocalFree);
        return raw;
    }
    /** @brief Creates an unpredictable local name independent of peer authentication. */
    std::wstring NewName() {
        std::array<unsigned char,16> bytes{};
        if (BCryptGenRandom(nullptr,bytes.data(),static_cast<ULONG>(bytes.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0) { throw std::runtime_error("Pipe name entropy unavailable"); }
        std::wstring name=L"\\\\.\\pipe\\HelenHookProof-";
        for (unsigned char value:bytes) { name+=L"0123456789abcdef"[value>>4]; name+=L"0123456789abcdef"[value&15]; }
        return name;
    }
    /** @brief Creates a single local message endpoint with precise client rights and a low-integrity label. */
    HANDLE CreateEndpoint(const std::wstring& name,PSID container) {
        HANDLE raw=nullptr;
        if (!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&raw)) { throw std::system_error(GetLastError(),std::system_category(),"Pipe owner token"); }
        helen::sandbox::NativeHandle token(raw);
        DWORD size=0;
        GetTokenInformation(token.Get(),TokenUser,nullptr,0,&size);
        if (GetLastError()!=ERROR_INSUFFICIENT_BUFFER || size==0) { throw std::runtime_error("Pipe owner size query failed"); }
        std::vector<unsigned char> user(size);
        if (!GetTokenInformation(token.Get(),TokenUser,user.data(),size,&size)) { throw std::system_error(GetLastError(),std::system_category(),"Pipe owner query"); }
        const std::wstring descriptor=L"D:P(A;;GA;;;"+SidText(reinterpret_cast<TOKEN_USER*>(user.data())->User.Sid)+L")(A;;0x00100183;;;"+SidText(container)+L")S:(ML;;NW;;;LW)";
        PSECURITY_DESCRIPTOR rawDescriptor=nullptr;
        if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(descriptor.c_str(),SDDL_REVISION_1,&rawDescriptor,nullptr)) { throw std::system_error(GetLastError(),std::system_category(),"Pipe descriptor"); }
        std::unique_ptr<void,decltype(&LocalFree)> owner(rawDescriptor,LocalFree);
        SECURITY_ATTRIBUTES attributes{sizeof(attributes),rawDescriptor,FALSE};
        HANDLE pipe=CreateNamedPipeW(name.c_str(),PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|FILE_FLAG_FIRST_PIPE_INSTANCE,
            PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE|PIPE_WAIT|PIPE_REJECT_REMOTE_CLIENTS,1,256,256,2000,&attributes);
        if (pipe==INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Create capability pipe"); }
        return pipe;
    }
}
namespace helen::sandbox {
    LocalCapabilityPipe::LocalCapabilityPipe(PSID container) : Name(NewName()),Pipe(CreateEndpoint(Name,container)) {}
    const std::wstring& LocalCapabilityPipe::GetName() const noexcept { return Name; }
    HANDLE LocalCapabilityPipe::OpenAuthenticatedSession(const WorkerProcess& worker, PSID container) {
        if (SessionOpened) { throw std::logic_error("Worker pipe session is already consumed"); }
        SessionOpened=true;
        PipeIo::Connect(Pipe.Get());
        ULONG client=0;
        if (!GetNamedPipeClientProcessId(Pipe.Get(),&client)) { throw std::system_error(GetLastError(),std::system_category(),"Pipe client identity"); }
        if (client!=worker.ProcessId() || WaitForSingleObject(worker.ProcessHandle(),0)!=WAIT_TIMEOUT) {
            throw std::invalid_argument("Unexpected or exited pipe peer");
        }
        WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(),container);
        return Pipe.Get();
    }
    void LocalCapabilityPipe::Serve(const WorkerProcess& worker,PSID container,unsigned requests) {
        (void)ServeSession(worker,container,requests,{});
    }
    std::string LocalCapabilityPipe::ServeSource(const WorkerProcess& worker,PSID container,std::span<const std::byte> envelope) {
        if (envelope.size()!=4096) { throw std::invalid_argument("Source mode requires one fixed transport envelope"); }
        return ServeSession(worker,container,1,envelope);
    }
    std::string LocalCapabilityPipe::ServeSession(const WorkerProcess& worker,PSID container,unsigned requests,std::span<const std::byte> initialMessage) {
        if (requests==0 || requests>8) { throw std::invalid_argument("Request budget outside proof limit"); }
        try {
            (void)OpenAuthenticatedSession(worker,container);
            std::array<std::byte,16> session{};
            if (BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(session.data()),static_cast<ULONG>(session.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0) { throw std::runtime_error("Session entropy unavailable"); }
            PipeIo::Write(Pipe.Get(),session);
            if (!initialMessage.empty()) { PipeIo::Write(Pipe.Get(),initialMessage); }
            WorkerSession authorization(session);
            const bool sourceMode=!initialMessage.empty();
            for (unsigned index=0;index<requests+(sourceMode ? 1u : 0u);++index) {
                std::array<std::byte,BridgeCodec::WireSize> bytes{};
                PipeIo::Read(Pipe.Get(),bytes);
                if (sourceMode && ScriptCompletionCodec::IsHeader(bytes)) {
                    const std::size_t length=ScriptCompletionCodec::ReadHeader(bytes,session);
                    if (length==0) {
                        if (index!=requests) { throw std::invalid_argument("Source success without the required snapshot exchange"); }
                        return {};
                    }
                    std::array<std::byte,ScriptCompletionCodec::PayloadSize> payload{};
                    PipeIo::Read(Pipe.Get(),payload);
                    return ScriptCompletionCodec::ReadPayload(payload,length);
                }
                if (index>=requests) { throw std::invalid_argument("Source request repeated instead of terminal completion"); }
                const BridgeMessage request=BridgeCodec::Decode(bytes);
                PipeIo::Write(Pipe.Get(),BridgeCodec::Encode(authorization.Execute(request)));
            }
            if (sourceMode) { throw std::invalid_argument("Source session omitted terminal completion"); }
            return {};
        } catch (...) {
            if (!DisconnectNamedPipe(Pipe.Get()) && GetLastError()!=ERROR_PIPE_NOT_CONNECTED) { throw std::system_error(GetLastError(),std::system_category(),"Disconnect rejected pipe"); }
            throw;
        }
    }
}
