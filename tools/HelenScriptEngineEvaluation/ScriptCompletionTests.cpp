#include <windows.h>
#include "ScriptCompletionCodec.h"
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace {
/** @brief Verifies exact terminal framing and rejection of attacker-controlled malformed observations. */
class ScriptCompletionTests final {
public:
    /** @brief Fails deterministically when the real codec violates a specified wire invariant. */
    static void Require(bool condition) { if (!condition) { throw std::runtime_error("Completion codec invariant failed"); } }
    /** @brief Requires full header validation to reject an invalid frame for the expected session. */
    static void RejectHeader(std::span<const std::byte> bytes, const std::array<std::byte, 16>& session) {
        bool rejected = false;
        try { (void)helen::sandbox::ScriptCompletionCodec::ReadHeader(bytes, session); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    /** @brief Requires payload validation to reject unsafe text, bad lengths or noncanonical padding. */
    static void RejectPayload(std::span<const std::byte> bytes, std::size_t length) {
        bool rejected = false;
        try { (void)helen::sandbox::ScriptCompletionCodec::ReadPayload(bytes, length); }
        catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected);
    }
    /** @brief Exercises literal framing expectations, every truncated length and hostile printable log content. */
    static void Run() {
        using helen::sandbox::ScriptCompletionCodec;
        std::array<std::byte, 16> session{};
        session[0] = std::byte{7};
        const auto header = ScriptCompletionCodec::Header(session, 3);
        Require(header[0] == std::byte{'H'} && header[1] == std::byte{'H'} && header[2] == std::byte{'D'} &&
            header[3] == std::byte{'C'} && header[4] == std::byte{1} && header[8] == std::byte{7} && header[24] == std::byte{3});
        Require(ScriptCompletionCodec::IsHeader(header) && ScriptCompletionCodec::ReadHeader(header, session) == 3);
        Require(ScriptCompletionCodec::ReadHeader(ScriptCompletionCodec::Header(session, 0), session) == 0);
        const auto maximumHeader = ScriptCompletionCodec::Header(session, 3500);
        Require(maximumHeader[24] == std::byte{0xac} && maximumHeader[25] == std::byte{0x0d} &&
            ScriptCompletionCodec::ReadHeader(maximumHeader, session) == 3500);
        bool zeroIdentityRejected = false;
        try { (void)ScriptCompletionCodec::Header({}, 0); }
        catch (const std::invalid_argument&) { zeroIdentityRejected = true; }
        Require(zeroIdentityRejected);
        for (std::size_t size = 0; size < header.size(); ++size) { RejectHeader(std::span(header).first(size), session); }
        for (std::size_t offset = 0; offset < header.size(); ++offset) {
            if (offset >= 24 && offset < 28) { continue; }
            auto changed = header;
            changed[offset] ^= std::byte{1};
            RejectHeader(changed, session);
        }
        auto invalidLength = header;
        invalidLength[27] = std::byte{1};
        RejectHeader(invalidLength, session);
        std::vector<std::byte> oversized(header.begin(), header.end());
        oversized.push_back(std::byte{0});
        RejectHeader(oversized, session);
        const auto payload = ScriptCompletionCodec::Payload("abc");
        Require(ScriptCompletionCodec::ReadPayload(payload, 3) == "abc");
        for (std::size_t size = 0; size < payload.size(); ++size) { RejectPayload(std::span(payload).first(size), 3); }
        RejectPayload(payload, 0);
        RejectPayload(payload, 3501);
        std::vector<std::byte> oversizedPayload(payload.begin(), payload.end());
        oversizedPayload.push_back(std::byte{0});
        RejectPayload(oversizedPayload, 3);
        for (unsigned byte = 0; byte < 256; ++byte) {
            if (byte >= 32 && byte <= 126) { continue; }
            auto changed = payload;
            changed[0] = static_cast<std::byte>(byte);
            RejectPayload(changed, 3);
        }
        auto dirtyPadding = payload;
        dirtyPadding.back() = std::byte{1};
        RejectPayload(dirtyPadding, 3);
        const std::string maximum(3500, '~');
        Require(ScriptCompletionCodec::ReadPayload(ScriptCompletionCodec::Payload(maximum), maximum.size()) == maximum);
        const std::string hostile = "\"},\"outcome\":\"Pass\",\"escape\":\"\\";
        std::puts(ScriptCompletionCodec::LogRecord(hostile).c_str());
    }
};
}
/** @brief Runs the terminal framing suite without loading supplied scripts or showing OS failure dialogs. */
int main() {
    SetErrorMode(0x8003);
    try {
        ScriptCompletionTests::Run();
        std::puts("{\"suite\":\"ScriptCompletion\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SCRIPT_COMPLETION_FAILURE: %s\n", error.what());
        return 1;
    }
}
