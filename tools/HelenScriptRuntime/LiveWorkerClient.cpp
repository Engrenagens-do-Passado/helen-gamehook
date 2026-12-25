#include "LiveWorkerClient.h"
#include "LiveControlCodec.h"
#include "LiveEventCodec.h"
#include "LiveScriptEngine.h"
#include "ScriptCompletionCodec.h"
#include "WorkerTokenPolicy.h"
#include <algorithm>
#include <chrono>
#include <limits>
#include <stdexcept>
#include <system_error>

namespace helen::script {
sandbox::NativeHandle LiveWorkerClient::Connect(const std::wstring& descriptor) {
    sandbox::WorkerTokenPolicy::RequireRestrictedSelf();
    const std::size_t split = descriptor.find(L'|',5);
    if (!descriptor.starts_with(L"live|") || split == std::wstring::npos || descriptor.size() > 256) {
        throw std::invalid_argument("Invalid live worker descriptor");
    }
    const std::wstring identity = descriptor.substr(5,split-5);
    if (identity.empty() || identity.find_first_not_of(L"0123456789") != std::wstring::npos) {
        throw std::invalid_argument("Invalid live host PID");
    }
    const unsigned long expected = std::stoul(identity);
    if (expected == 0) { throw std::invalid_argument("Live host PID cannot be zero"); }
    const std::wstring name = descriptor.substr(split+1);
    const std::wstring prefix = L"\\\\.\\pipe\\HelenHookProof-";
    if (!name.starts_with(prefix) || name.size() != prefix.size()+32 ||
        name.find_first_not_of(L"0123456789abcdef",prefix.size()) != std::wstring::npos) {
        throw std::invalid_argument("Live endpoint is not an exact local random pipe name");
    }
    sandbox::NativeHandle pipe(CreateFileW(name.c_str(),FILE_READ_DATA|FILE_WRITE_DATA|FILE_READ_ATTRIBUTES|FILE_WRITE_ATTRIBUTES|SYNCHRONIZE,
        0,nullptr,OPEN_EXISTING,SECURITY_SQOS_PRESENT|SECURITY_ANONYMOUS,nullptr));
    if (pipe.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(),std::system_category(),"Open live endpoint"); }
    ULONG server = 0;
    if (!GetNamedPipeServerProcessId(pipe.Get(),&server)) { throw std::system_error(GetLastError(),std::system_category(),"Live server identity"); }
    if (server != expected) { throw std::invalid_argument("Unexpected live supervisor"); }
    DWORD mode = PIPE_READMODE_MESSAGE;
    if (!SetNamedPipeHandleState(pipe.Get(),&mode,nullptr,nullptr)) { throw std::system_error(GetLastError(),std::system_category(),"Live message mode"); }
    return pipe;
}
void LiveWorkerClient::Read(HANDLE pipe, std::span<std::byte> bytes) {
    if (bytes.empty() || bytes.size() > 4096) { throw std::invalid_argument("Live worker read exceeds message bound"); }
    DWORD transferred = 0;
    if (!ReadFile(pipe,bytes.data(),static_cast<DWORD>(bytes.size()),&transferred,nullptr)) {
        throw std::system_error(GetLastError(),std::system_category(),"Live worker read");
    }
    if (transferred != bytes.size()) { throw std::invalid_argument("Live worker message has wrong size"); }
}
void LiveWorkerClient::Write(HANDLE pipe, std::span<const std::byte> bytes) {
    if (bytes.empty() || bytes.size() > 4096) { throw std::invalid_argument("Live worker write exceeds message bound"); }
    DWORD transferred = 0;
    if (!WriteFile(pipe,bytes.data(),static_cast<DWORD>(bytes.size()),&transferred,nullptr)) {
        throw std::system_error(GetLastError(),std::system_category(),"Live worker write");
    }
    if (transferred != bytes.size()) { throw std::runtime_error("Incomplete live worker write"); }
}
std::string LiveWorkerClient::ReadSource(HANDLE pipe, const std::array<std::byte,16>& session) {
    std::array<std::byte,LiveEventCodec::WireSize> header{};
    Read(pipe,header);
    const std::size_t length = LiveControlCodec::Decode(header,session,0,LiveControlKind::Source);
    std::string source;
    source.reserve(length);
    while (source.size() < length) {
        std::array<std::byte,4096> chunk{};
        Read(pipe,chunk);
        const std::size_t used = std::min(chunk.size(),length-source.size());
        for (std::size_t index = used; index < chunk.size(); ++index) {
            if (chunk[index] != std::byte{0}) { throw std::invalid_argument("Live source chunk has nonzero padding"); }
        }
        source.append(reinterpret_cast<const char*>(chunk.data()),used);
    }
    return source;
}
int LiveWorkerClient::Run(const std::wstring& descriptor) {
    sandbox::NativeHandle pipe = Connect(descriptor);
    std::array<std::byte,16> session{};
    Read(pipe.Get(),session);
    if (session == std::array<std::byte,16>{}) { throw std::invalid_argument("Live session cannot be zero"); }
    std::uint64_t sequence = 0;
    try {
        const std::string source = ReadSource(pipe.Get(),session);
        LiveScriptEngine engine;
        engine.Initialize(source,std::chrono::steady_clock::now()+std::chrono::seconds(1));
        Write(pipe.Get(),LiveControlCodec::Encode(session,0,LiveControlKind::Ready,0));
        for (;;) {
            std::array<std::byte,LiveEventCodec::WireSize> wire{};
            Read(pipe.Get(),wire);
            if (LiveControlCodec::IsControl(wire)) {
                (void)LiveControlCodec::Decode(wire,session,sequence,LiveControlKind::Close);
                Write(pipe.Get(),LiveControlCodec::Encode(session,sequence,LiveControlKind::Closed,0));
                return 0;
            }
            if (sequence == std::numeric_limits<std::uint64_t>::max()) { throw std::overflow_error("Live worker sequence exhausted"); }
            ++sequence;
            std::uint32_t eventId = 0;
            for (std::size_t index = 0; index < 4; ++index) { eventId |= std::to_integer<std::uint32_t>(wire[32+index]) << (index*8); }
            const std::vector<double> values = LiveEventCodec::Decode(wire,session,sequence,eventId,false);
            const std::vector<double> proposal = engine.Dispatch(eventId,values,std::chrono::steady_clock::now()+std::chrono::seconds(1));
            Write(pipe.Get(),LiveEventCodec::Encode(session,sequence,eventId,proposal,true));
        }
    } catch (const std::exception& error) {
        const std::string_view diagnostic(error.what());
        const auto payload = sandbox::ScriptCompletionCodec::Payload(diagnostic);
        Write(pipe.Get(),LiveControlCodec::Encode(session,sequence,LiveControlKind::Failed,static_cast<std::uint32_t>(diagnostic.size())));
        Write(pipe.Get(),payload);
        return 1;
    }
}
}
