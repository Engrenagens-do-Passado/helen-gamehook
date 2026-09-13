#include "LocalCapabilityPipe.h"
#include "ScalarSessionCodec.h"
#include "ScriptCompletionCodec.h"
#include "WorkerTokenPolicy.h"
#include "PipeIo.h"
#include <bcrypt.h>
#include <chrono>
#include <stdexcept>
#include <system_error>

namespace helen::sandbox {
    double LocalCapabilityPipe::ServeScalar(const WorkerProcess& worker, PSID container, std::span<const std::byte> envelope, double input) {
        if (envelope.size() != 4096) { throw std::invalid_argument("Scalar source requires a fixed transport envelope"); }
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(8);
        try {
            PipeIo::Connect(Pipe.Get());
            ULONG client = 0;
            if (!GetNamedPipeClientProcessId(Pipe.Get(), &client)) { throw std::system_error(GetLastError(), std::system_category(), "Scalar client identity"); }
            if (client != worker.ProcessId() || WaitForSingleObject(worker.ProcessHandle(), 0) != WAIT_TIMEOUT) {
                throw std::invalid_argument("Unexpected or exited scalar peer");
            }
            WorkerTokenPolicy::RequireRestricted(worker.ProcessHandle(), container);
            std::array<std::byte, 16> session{};
            if (BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(session.data()), static_cast<ULONG>(session.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
                throw std::runtime_error("Scalar session entropy unavailable");
            }
            const auto scalar = helen::script::ScalarSessionCodec::Encode(session, input, false);
            PipeIo::Write(Pipe.Get(), session, deadline);
            PipeIo::Write(Pipe.Get(), envelope, deadline);
            PipeIo::Write(Pipe.Get(), scalar, deadline);
            std::array<std::byte, helen::script::ScalarSessionCodec::WireSize> result{};
            PipeIo::Read(Pipe.Get(), result, deadline);
            if (ScriptCompletionCodec::IsHeader(result)) {
                const std::size_t length = ScriptCompletionCodec::ReadHeader(result, session);
                if (length == 0) { throw std::invalid_argument("Scalar worker omitted its numeric result"); }
                std::array<std::byte, ScriptCompletionCodec::PayloadSize> payload{};
                PipeIo::Read(Pipe.Get(), payload, deadline);
                throw std::runtime_error(ScriptCompletionCodec::LogRecord(ScriptCompletionCodec::ReadPayload(payload, length)));
            }
            return helen::script::ScalarSessionCodec::Decode(result, session, true);
        } catch (...) {
            if (!DisconnectNamedPipe(Pipe.Get()) && GetLastError() != ERROR_PIPE_NOT_CONNECTED) {
                throw std::system_error(GetLastError(), std::system_category(), "Disconnect rejected scalar pipe");
            }
            throw;
        }
    }
}
