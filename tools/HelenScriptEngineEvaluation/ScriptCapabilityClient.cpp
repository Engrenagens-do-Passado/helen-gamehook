#include "ScriptCapabilityClient.h"
#include "ScriptSourceEnvelope.h"
#include "PipeIo.h"
#include "BridgeCodec.h"
#include "WorkerTokenPolicy.h"
#include "OperationDeadline.h"
#include "ScriptCompletionCodec.h"
#include <stdexcept>
#include <system_error>

namespace helen::sandbox {
NativeHandle ScriptCapabilityClient::Connect(const std::wstring& argument) {
    WorkerTokenPolicy::RequireRestrictedSelf();
    const std::size_t split = argument.find(L'|', 7);
    if (!argument.starts_with(L"source|") || split == std::wstring::npos) { throw std::invalid_argument("Invalid source-mode launch descriptor"); }
    const std::wstring identity = argument.substr(7, split - 7);
    if (identity.empty() || identity.find_first_not_of(L"0123456789") != std::wstring::npos) { throw std::invalid_argument("Invalid supervisor PID"); }
    std::size_t consumed = 0;
    const unsigned long expected = std::stoul(identity, &consumed);
    if (consumed != identity.size() || expected == 0) { throw std::invalid_argument("Invalid supervisor identity"); }
    const std::wstring name = argument.substr(split + 1);
    if (!name.starts_with(L"\\\\.\\pipe\\HelenHookProof-") || name.size() > 256 || name.find(L'|') != std::wstring::npos) {
        throw std::invalid_argument("Source endpoint outside local proof namespace");
    }
    NativeHandle pipe(CreateFileW(name.c_str(), FILE_READ_DATA | FILE_WRITE_DATA | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
        0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr));
    if (pipe.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(), std::system_category(), "Open source endpoint"); }
    ULONG server = 0;
    if (!GetNamedPipeServerProcessId(pipe.Get(), &server)) { throw std::system_error(GetLastError(), std::system_category(), "Source server identity"); }
    if (server != expected) { throw std::invalid_argument("Unexpected source supervisor"); }
    DWORD mode = PIPE_READMODE_MESSAGE;
    if (!SetNamedPipeHandleState(pipe.Get(), &mode, nullptr, nullptr)) { throw std::system_error(GetLastError(), std::system_category(), "Source client message mode"); }
    return pipe;
}

ScriptCapabilityClient::ScriptCapabilityClient(const std::wstring& argument) : Pipe(Connect(argument)) {
    PipeIo::Read(Pipe.Get(), Session);
    if (Session == std::array<std::byte, 16>{}) {
        throw std::invalid_argument("Source session identity cannot be zero");
    }
    std::array<std::byte, ScriptSourceEnvelope::WireSize> envelope{};
    PipeIo::Read(Pipe.Get(), envelope);
    Source = ScriptSourceEnvelope::Decode(envelope);
}

const std::string& ScriptCapabilityClient::GetSource() const noexcept { return Source; }

std::uint32_t ScriptCapabilityClient::ReadSnapshot(std::chrono::steady_clock::time_point deadline) {
    if (Consumed || Completed) { throw std::invalid_argument("Snapshot request budget exhausted or session completed"); }
    Consumed = true;
    OperationDeadline::Require(deadline);
    const BridgeMessage request{1, BridgeOperation::ReadSnapshot, 1, Session, 0};
    PipeIo::Write(Pipe.Get(), BridgeCodec::Encode(request), deadline);
    std::array<std::byte, BridgeCodec::WireSize> bytes{};
    PipeIo::Read(Pipe.Get(), bytes, deadline);
    const BridgeMessage reply = BridgeCodec::Decode(bytes);
    if (reply.Operation != BridgeOperation::Snapshot || reply.RequestId != request.RequestId || reply.SessionId != Session) {
        throw std::invalid_argument("Unexpected source-session capability response");
    }
    OperationDeadline::Require(deadline);
    return reply.Value;
}

void ScriptCapabilityClient::Complete(std::string_view diagnostic) {
    if (Completed) { throw std::invalid_argument("Source session already completed"); }
    Completed = true;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(2500);
    const auto header = ScriptCompletionCodec::Header(Session, diagnostic.size());
    if (diagnostic.empty()) {
        PipeIo::Write(Pipe.Get(), header, deadline);
    } else {
        const auto payload = ScriptCompletionCodec::Payload(diagnostic);
        PipeIo::Write(Pipe.Get(), header, deadline);
        PipeIo::Write(Pipe.Get(), payload, deadline);
    }
}
}
