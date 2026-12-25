#include "LiveControlCodec.h"
#include <windows.h>
#include <cstdio>
#include <stdexcept>

namespace {
/** @brief Verifies control lifecycle framing independently of any worker or JavaScript implementation. */
class LiveControlCodecTests final {
public:
    /** @brief Reports the exact control invariant that failed. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires a wire message to fail exact expected-kind/session/sequence validation. */
    static void Reject(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
        std::uint64_t sequence = 0, helen::script::LiveControlKind kind = helen::script::LiveControlKind::Source) {
        bool rejected = false;
        try { (void)helen::script::LiveControlCodec::Decode(wire, session, sequence, kind); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Invalid live control message accepted");
    }
    /** @brief Exercises literal encoding, all byte mutations outside detail, lifecycle types and detail limits. */
    static void Run() {
        using helen::script::LiveControlCodec;
        using helen::script::LiveControlKind;
        std::array<std::byte,16> session{}; session[0] = std::byte{7};
        std::array<std::byte,552> literal{};
        literal[0] = std::byte{'H'}; literal[1] = std::byte{'H'}; literal[2] = std::byte{'L'}; literal[3] = std::byte{'C'};
        literal[4] = std::byte{1}; literal[5] = std::byte{1}; literal[8] = std::byte{7};
        literal[32] = std::byte{1}; literal[33] = std::byte{16};
        Require(LiveControlCodec::Encode(session, 0, LiveControlKind::Source, 4097) == literal, "Source control differs from literal wire contract");
        Require(LiveControlCodec::Decode(literal, session, 0, LiveControlKind::Source) == 4097, "Source length changed");
        Require(LiveControlCodec::IsControl(literal), "Control magic was not recognized");
        for (std::size_t index = 0; index < literal.size(); ++index) {
            if (index >= 32 && index < 36) { continue; }
            auto changed = literal; changed[index] ^= std::byte{0x80};
            Reject(changed, session);
        }
        Reject(literal, {});
        Reject(literal, session, 1);
        Reject(literal, session, 0, LiveControlKind::Ready);
        Reject(std::span(literal).first(551), session);
        for (const LiveControlKind kind : {LiveControlKind::Ready, LiveControlKind::Close, LiveControlKind::Closed}) {
            const auto wire = LiveControlCodec::Encode(session, 0, kind, 0);
            Require(LiveControlCodec::Decode(wire, session, 0, kind) == 0, "Valid control kind rejected");
            bool rejected = false;
            try { (void)LiveControlCodec::Encode(session, 0, kind, 1); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Reserved control detail accepted");
        }
        const auto failed = LiveControlCodec::Encode(session, 12, LiveControlKind::Failed, 3500);
        Require(LiveControlCodec::Decode(failed, session, 12, LiveControlKind::Failed) == 3500, "Bounded failure detail rejected");
        for (const unsigned detail : {0u, 65537u}) {
            bool rejected = false;
            try { (void)LiveControlCodec::Encode(session, 0, LiveControlKind::Source, detail); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Invalid source bound accepted");
        }
        for (const unsigned detail : {0u, 3501u}) {
            bool rejected = false;
            try { (void)LiveControlCodec::Encode(session, 1, LiveControlKind::Failed, detail); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Invalid failure bound accepted");
        }
        bool unknown = false;
        try { (void)LiveControlCodec::Encode(session, 0, static_cast<LiveControlKind>(6), 0); }
        catch (const std::exception&) { unknown = true; }
        Require(unknown, "Unknown control kind accepted");
    }
};
}
/** @brief Runs fixed control-wire tests with failures confined to the console. */
int main() {
    SetErrorMode(0x8003);
    try { LiveControlCodecTests::Run(); std::puts("{\"suite\":\"LiveControlCodec\",\"outcome\":\"Pass\"}"); return 0; }
    catch (const std::exception& error) { std::fprintf(stderr, "LIVE_CONTROL_FAILURE: %s\n", error.what()); return 1; }
}
