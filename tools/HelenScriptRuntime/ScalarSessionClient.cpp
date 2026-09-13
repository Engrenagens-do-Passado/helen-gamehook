#include "ScalarSessionClient.h"
#include "ScalarSessionCodec.h"
#include "ScriptSourceEnvelope.h"
#include "ScriptCompletionCodec.h"
#include "WorkerTokenPolicy.h"
#include "PipeIo.h"
#include <stdexcept>
#include <system_error>

namespace helen::script {
sandbox::NativeHandle ScalarSessionClient::Connect(const std::wstring& argument) {
    sandbox::WorkerTokenPolicy::RequireRestrictedSelf();
    const std::size_t split = argument.find(L'|', 7);
    if (!argument.starts_with(L"scalar|") || split == std::wstring::npos) { throw std::invalid_argument("Invalid scalar launch descriptor"); }
    const std::wstring identity = argument.substr(7, split - 7);
    if (identity.empty() || identity.find_first_not_of(L"0123456789") != std::wstring::npos) { throw std::invalid_argument("Invalid scalar supervisor PID"); }
    std::size_t consumed = 0;
    const unsigned long expected = std::stoul(identity, &consumed);
    if (consumed != identity.size() || expected == 0) { throw std::invalid_argument("Invalid scalar supervisor identity"); }
    const std::wstring name = argument.substr(split + 1);
    if (!name.starts_with(L"\\\\.\\pipe\\HelenHookProof-") || name.size() > 256 || name.find(L'|') != std::wstring::npos) {
        throw std::invalid_argument("Scalar endpoint outside local namespace");
    }
    sandbox::NativeHandle pipe(CreateFileW(name.c_str(), FILE_READ_DATA | FILE_WRITE_DATA | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
        0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED | SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS, nullptr));
    if (pipe.Get() == INVALID_HANDLE_VALUE) { throw std::system_error(GetLastError(), std::system_category(), "Open scalar endpoint"); }
    ULONG server = 0;
    if (!GetNamedPipeServerProcessId(pipe.Get(), &server)) { throw std::system_error(GetLastError(), std::system_category(), "Scalar server identity"); }
    if (server != expected) { throw std::invalid_argument("Unexpected scalar supervisor"); }
    DWORD mode = PIPE_READMODE_MESSAGE;
    if (!SetNamedPipeHandleState(pipe.Get(), &mode, nullptr, nullptr)) { throw std::system_error(GetLastError(), std::system_category(), "Scalar message mode"); }
    return pipe;
}

std::array<std::byte, 16> ScalarSessionClient::ReadSession(HANDLE pipe, std::chrono::steady_clock::time_point deadline) {
    std::array<std::byte, 16> session{};
    sandbox::PipeIo::Read(pipe, session, deadline);
    if (session == std::array<std::byte, 16>{}) { throw std::invalid_argument("Scalar session cannot be zero"); }
    return session;
}

std::string ScalarSessionClient::ReadSource(HANDLE pipe, std::chrono::steady_clock::time_point deadline) {
    std::array<std::byte, sandbox::ScriptSourceEnvelope::WireSize> source{};
    sandbox::PipeIo::Read(pipe, source, deadline);
    return sandbox::ScriptSourceEnvelope::Decode(source);
}

double ScalarSessionClient::ReadInput(HANDLE pipe, const std::array<std::byte, 16>& session, std::chrono::steady_clock::time_point deadline) {
    std::array<std::byte, ScalarSessionCodec::WireSize> wire{};
    sandbox::PipeIo::Read(pipe, wire, deadline);
    return ScalarSessionCodec::Decode(wire, session, false);
}

ScalarSessionClient::ScalarSessionClient(const std::wstring& argument)
    : InputDeadline(std::chrono::steady_clock::now() + std::chrono::milliseconds(2500)), Pipe(Connect(argument)),
      Session(ReadSession(Pipe.Get(), InputDeadline)), Source(ReadSource(Pipe.Get(), InputDeadline)),
      Input(ReadInput(Pipe.Get(), Session, InputDeadline)) {}

const std::string& ScalarSessionClient::GetSource() const noexcept { return Source; }
double ScalarSessionClient::GetInput() const noexcept { return Input; }

void ScalarSessionClient::Complete(double proposal) {
    if (Completed) { throw std::logic_error("Scalar session already completed"); }
    Completed = true;
    const auto wire = ScalarSessionCodec::Encode(Session, proposal, true);
    sandbox::PipeIo::Write(Pipe.Get(), wire, std::chrono::steady_clock::now() + std::chrono::milliseconds(2500));
}

void ScalarSessionClient::Fail(std::string_view diagnostic) {
    if (Completed) { throw std::logic_error("Scalar session already completed"); }
    Completed = true;
    const auto header = sandbox::ScriptCompletionCodec::Header(Session, diagnostic.size());
    const auto payload = sandbox::ScriptCompletionCodec::Payload(diagnostic);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(2500);
    sandbox::PipeIo::Write(Pipe.Get(), header, deadline);
    sandbox::PipeIo::Write(Pipe.Get(), payload, deadline);
}
}
