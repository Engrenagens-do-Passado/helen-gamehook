#include "PreparedLiveHost.h"
#include "LiveControlCodec.h"
#ifndef HELEN_PROTON_WORKER
#include "PreparedWorkerLauncher.h"
#include "LocalCapabilityPipe.h"
#include "PipeIo.h"
#include "ScriptCompletionCodec.h"
#endif
#include <bcrypt.h>
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace helen::script {
PreparedLiveHost::PreparedLiveHost(const PinnedWorkerImage& image, LiveWorkerPrincipal principal, std::vector<LiveEventContract> contracts)
    : Owner(std::this_thread::get_id()), Image(image), Principal(std::move(principal)), Contracts(std::move(contracts)) {
#ifndef HELEN_PROTON_WORKER
    if (Principal == nullptr || !IsValidSid(Principal)) { throw std::invalid_argument("Prepared live host requires an existing container SID"); }
#endif
}
PreparedLiveHost::~PreparedLiveHost() = default;
HANDLE PreparedLiveHost::WorkerExitEvent() const {
    RequireOwner();
#ifdef HELEN_PROTON_WORKER
    if (State != Phase::Ready || !Channel) { throw std::logic_error("Linux worker is not ready"); }
    return Channel->ExitEvent();
#else
    if (State!=Phase::Ready || !Worker.has_value()) { throw std::logic_error("Live worker exit event requires a ready host"); }
    return Worker->ProcessHandle();
#endif
}
void PreparedLiveHost::RequireOwner() const {
    if (std::this_thread::get_id() != Owner) { throw std::logic_error("Live host requires its supervisor thread"); }
}
void PreparedLiveHost::RequireAlive() const {
#ifdef HELEN_PROTON_WORKER
    if (!Channel || WaitForSingleObject(Channel->ExitEvent(),0) != WAIT_TIMEOUT) {
#else
    if (!Worker.has_value() || WaitForSingleObject(Worker->ProcessHandle(),0) != WAIT_TIMEOUT) {
#endif
        throw std::runtime_error("Live worker exited before response admission");
    }
}
void PreparedLiveHost::Abort() {
    State = Phase::Failed;
    if (Admission) { Admission->Close(); }
#ifdef HELEN_PROTON_WORKER
    Channel.reset();
#else
    if (Worker.has_value()) {
        if (WaitForSingleObject(Worker->ProcessHandle(),0) != WAIT_OBJECT_0) { Worker->Terminate(); }
        (void)Worker->Wait(5000);
    }
#endif
}
void PreparedLiveHost::Write(std::span<const std::byte> wire, std::chrono::steady_clock::time_point deadline) {
#ifdef HELEN_PROTON_WORKER
    Channel->Write(wire,deadline);
#else
    sandbox::PipeIo::Write(Endpoint,wire,deadline);
#endif
}
std::array<std::byte,LiveEventCodec::WireSize> PreparedLiveHost::ReadReply(std::uint64_t sequence,
    std::chrono::steady_clock::time_point deadline) {
    std::array<std::byte,LiveEventCodec::WireSize> wire{};
#ifdef HELEN_PROTON_WORKER
    (void)sequence;
    Channel->Read(wire,deadline);
#else
    sandbox::PipeIo::Read(Endpoint,wire,deadline);
    if (LiveControlCodec::IsControl(wire) && wire[5] == static_cast<std::byte>(LiveControlKind::Failed)) {
        const std::size_t length = LiveControlCodec::Decode(wire,Session,sequence,LiveControlKind::Failed);
        std::array<std::byte,sandbox::ScriptCompletionCodec::PayloadSize> payload{};
        sandbox::PipeIo::Read(Endpoint,payload,deadline);
        throw std::runtime_error(sandbox::ScriptCompletionCodec::LogRecord(sandbox::ScriptCompletionCodec::ReadPayload(payload,length)));
    }
#endif
    return wire;
}
void PreparedLiveHost::Initialize(std::string_view source) {
    RequireOwner();
    try {
        if (State != Phase::Created) { throw std::logic_error("Live host initialization is one-shot"); }
        State = Phase::Initializing;
        if (source.empty() || source.size() > 65536 || source.find('\0') != std::string_view::npos ||
            MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,source.data(),static_cast<int>(source.size()),nullptr,0) == 0) {
            throw std::invalid_argument("Live host source requires bounded nonempty UTF-8 without NUL");
        }
        if (BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(Session.data()),static_cast<ULONG>(Session.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
            throw std::runtime_error("Live session entropy unavailable");
        }
        Admission = std::make_unique<LiveEventSession>(Session,Contracts);
        const auto deadline = std::chrono::steady_clock::now()+std::chrono::seconds(8);
#ifdef HELEN_PROTON_WORKER
        Channel = std::make_unique<ProtonChannel>();
        Channel->Open(Principal,deadline);
#else
        Pipe = std::make_unique<sandbox::LocalCapabilityPipe>(Principal);
        Worker.emplace(PreparedWorkerLauncher::Launch(Image,Principal,L"live|"+std::to_wstring(GetCurrentProcessId())+L"|"+Pipe->GetName()));
        Worker->Resume();
        Endpoint = Pipe->OpenAuthenticatedSession(*Worker,Principal);
#endif
        Write(Session,deadline);
        Write(LiveControlCodec::Encode(Session,0,LiveControlKind::Source,static_cast<std::uint32_t>(source.size())),deadline);
        for (std::size_t offset = 0; offset < source.size(); offset += 4096) {
            std::array<std::byte,4096> chunk{};
            const std::size_t used = std::min(chunk.size(),source.size()-offset);
            for (std::size_t index = 0; index < used; ++index) { chunk[index] = static_cast<std::byte>(static_cast<unsigned char>(source[offset+index])); }
            Write(chunk,deadline);
        }
        (void)LiveControlCodec::Decode(ReadReply(0,deadline),Session,0,LiveControlKind::Ready);
        RequireAlive();
        State = Phase::Ready;
    } catch (...) { Abort(); throw; }
}
std::vector<double> PreparedLiveHost::Dispatch(std::uint32_t eventId, std::span<const double> values) {
    RequireOwner();
    try {
        if (State != Phase::Ready) { throw std::logic_error("Live host is not ready or has failed"); }
        State = Phase::Exchanging;
        RequireAlive();
        const auto deadline = std::chrono::steady_clock::now()+std::chrono::seconds(8);
        const auto request = Admission->Begin(eventId,values);
        Write(request,deadline);
        const auto response = ReadReply(Admission->CurrentSequence(),deadline);
        RequireAlive();
        std::vector<double> result = Admission->Complete(response);
        State = Phase::Ready;
        return result;
    } catch (...) { Abort(); throw; }
}
void PreparedLiveHost::Close() {
    RequireOwner();
    try {
        if (State != Phase::Ready) { throw std::logic_error("Live host cannot close from this state"); }
        State = Phase::Closing;
        const std::uint64_t sequence = Admission->CurrentSequence();
        Admission->Close();
        const auto deadline = std::chrono::steady_clock::now()+std::chrono::seconds(8);
        Write(LiveControlCodec::Encode(Session,sequence,LiveControlKind::Close,0),deadline);
        (void)LiveControlCodec::Decode(ReadReply(sequence,deadline),Session,sequence,LiveControlKind::Closed);
#ifdef HELEN_PROTON_WORKER
        Channel->ConfirmExit(deadline);
        Channel.reset();
#else
        if (Worker->Wait(5000) != 0) { throw std::runtime_error("Live worker did not exit successfully after close"); }
#endif
        State = Phase::Closed;
    } catch (...) { Abort(); throw; }
}
}
