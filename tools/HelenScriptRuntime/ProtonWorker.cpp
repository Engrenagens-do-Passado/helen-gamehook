#include "LiveControlCodec.h"
#include "LiveScriptEngine.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace {
using namespace helen::script;
using Frame = std::array<std::byte, LiveEventCodec::WireSize>;
using Identity = std::array<std::byte, 16>;

/** @brief Consumes one complete binary field. Closing the input terminates a disconnected helper. */
void Read(std::span<std::byte> bytes) {
    while (!bytes.empty()) {
        const ssize_t count = read(STDIN_FILENO, bytes.data(), bytes.size());
        if (count < 0 && errno == EINTR) { continue; }
        if (count <= 0) { throw std::runtime_error("Live input disconnected"); }
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}

/** @brief Emits only bounded wire records on stdout, keeping diagnostics separate from replies. */
void Write(std::span<const std::byte> bytes) {
    while (!bytes.empty()) {
        const ssize_t count = write(STDOUT_FILENO, bytes.data(), bytes.size());
        if (count < 0 && errno == EINTR) { continue; }
        if (count <= 0) { throw std::runtime_error("Live output disconnected"); }
        bytes = bytes.subspan(static_cast<std::size_t>(count));
    }
}

/** @brief Verifies the standard HelenHook source envelope before exposing code to the interpreter. */
std::string ReadSource(const Identity& session) {
    Frame header{};
    Read(header);
    const std::size_t length = LiveControlCodec::Decode(header, session, 0, LiveControlKind::Source);
    std::string source;
    source.reserve(length);
    while (source.size() < length) {
        std::array<std::byte, 4096> part{};
        Read(part);
        const auto used = std::min(length - source.size(), part.size());
        for (std::size_t i = used; i < part.size(); ++i) {
            if (part[i] != std::byte{}) { throw std::invalid_argument("Unexpected source padding"); }
        }
        source.append(reinterpret_cast<const char*>(part.data()), used);
    }
    return source;
}

/** @brief Runs a single sealed interpreter for one client, accepting only sequential canonical requests. */
void Serve() {
    using namespace std::chrono_literals;
    Identity session{};
    Read(session);
    LiveScriptEngine engine;
    engine.Initialize(ReadSource(session), std::chrono::steady_clock::now() + 1s);
    Write(LiveControlCodec::Encode(session, 0, LiveControlKind::Ready, 0));
    std::uint64_t sequence = 0;
    for (;;) {
        Frame frame{};
        Read(frame);
        if (LiveControlCodec::IsControl(frame)) {
            LiveControlCodec::Decode(frame, session, sequence, LiveControlKind::Close);
            Write(LiveControlCodec::Encode(session, sequence, LiveControlKind::Closed, 0));
            return;
        }
        if (sequence == std::numeric_limits<std::uint64_t>::max()) { throw std::overflow_error("Live sequence exhausted"); }
        ++sequence;
        std::uint32_t event = 0;
        for (unsigned index = 0; index < 4; ++index) {
            event |= std::to_integer<std::uint32_t>(frame[32 + index]) << (8 * index);
        }
        const auto inputs = LiveEventCodec::Decode(frame, session, sequence, event, false);
        const auto proposal = engine.Dispatch(event, inputs, std::chrono::steady_clock::now() + 1s);
        Write(LiveEventCodec::Encode(session, sequence, event, proposal, true));
    }
}
}

/** @brief Entry point for the Linux worker launched by the isolated Proton supervisor. */
int main() {
    try {
        Serve();
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "HelenHook Linux worker failed: %.512s\n", error.what());
        return 1;
    }
}
