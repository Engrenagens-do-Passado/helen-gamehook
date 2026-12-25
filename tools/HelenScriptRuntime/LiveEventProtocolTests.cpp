#include "LiveEventCodec.h"
#include "LiveEventSession.h"
#include <windows.h>
#include <array>
#include <bit>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
/** @brief Verifies literal framing and adversarial wire mutations against the actual live codec. */
class LiveEventProtocolTests final {
public:
    /** @brief Fails the suite with the violated protocol invariant. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires exact expected-message decoding to reject a hostile or stale frame. */
    static void Reject(std::span<const std::byte> wire, const std::array<std::byte,16>& session,
        std::uint64_t sequence = 1, std::uint32_t eventId = 9, bool result = false) {
        bool rejected = false;
        try { (void)helen::script::LiveEventCodec::Decode(wire, session, sequence, eventId, result); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Malformed, stale or wrong-identity live frame accepted");
    }
    /** @brief Uses an independently authored little-endian fixture, then exercises every non-payload byte and size bound. */
    static void Codec() {
        std::array<std::byte,16> session{};
        session[0] = std::byte{7};
        std::array<std::byte,552> literal{};
        literal[0] = std::byte{'H'}; literal[1] = std::byte{'H'};
        literal[2] = std::byte{'L'}; literal[3] = std::byte{'V'};
        literal[4] = std::byte{1}; literal[5] = std::byte{1}; literal[8] = std::byte{7};
        literal[24] = std::byte{1}; literal[32] = std::byte{9}; literal[36] = std::byte{1};
        literal[46] = std::byte{0xf8}; literal[47] = std::byte{0x3f};
        const std::array<double,1> input{1.5};
        Require(helen::script::LiveEventCodec::Encode(session, 1, 9, input, false) == literal, "Live wire differs from literal contract");
        Require(helen::script::LiveEventCodec::Decode(literal, session, 1, 9, false) == std::vector<double>({1.5}), "Literal payload changed");
        Reject(literal, session, 2);
        Reject(literal, session, 1, 10);
        Reject(literal, session, 1, 9, true);
        auto other = session; other[1] = std::byte{1};
        Reject(literal, other);
        Reject(literal, {});
        Reject(literal, session, 0);
        Reject(literal, session, 1, 0);
        for (std::size_t index = 0; index < literal.size(); ++index) {
            if (index >= 36 && index <= 37) { continue; }
            if (index >= 40 && index <= 47) { continue; }
            auto changed = literal;
            changed[index] ^= std::byte{0x80};
            Reject(changed, session);
        }
        for (const unsigned count : {0u, 65u, 255u, 65535u}) {
            auto changed = literal;
            changed[36] = static_cast<std::byte>(count & 255);
            changed[37] = static_cast<std::byte>(count >> 8);
            Reject(changed, session);
        }
        Reject(std::span(literal).first(551), session);
        const std::vector<std::byte> oversized(553);
        Reject(oversized, session);
        auto hostile = literal;
        hostile[46] = std::byte{0xf0}; hostile[47] = std::byte{0x7f};
        Reject(hostile, session);
        hostile[40] = std::byte{1};
        Reject(hostile, session);
        const std::vector<double> boundary(64, -std::numeric_limits<double>::max());
        const auto maximum = helen::script::LiveEventCodec::Encode(session, UINT64_MAX, UINT32_MAX, boundary, true);
        Require(helen::script::LiveEventCodec::Decode(maximum, session, UINT64_MAX, UINT32_MAX, true) == boundary, "Valid wire limits rejected");
        const std::array<double,1> negativeZero{-0.0};
        const auto zero = helen::script::LiveEventCodec::Encode(session, 1, 9, negativeZero, true);
        Require(zero[47] == std::byte{0x80}, "Signed zero lost its sign bit");
        Require(std::bit_cast<std::uint64_t>(helen::script::LiveEventCodec::Decode(zero, session, 1, 9, true)[0]) == 0x8000000000000000ull,
            "Decoded signed zero lost its sign bit");
        for (const double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
            bool rejected = false;
            const std::array<double,1> values{value};
            try { (void)helen::script::LiveEventCodec::Encode(session, 1, 9, values, false); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Nonfinite local payload accepted");
        }
        bool oversizedRejected = false;
        try { (void)helen::script::LiveEventCodec::Encode(session, 1, 9, std::vector<double>(65), false); }
        catch (const std::exception&) { oversizedRejected = true; }
        Require(oversizedRejected, "Oversized local payload accepted");
        const auto empty = helen::script::LiveEventCodec::Encode(session, 1, 9, {}, false);
        Require(helen::script::LiveEventCodec::Decode(empty, session, 1, 9, false).empty(), "Valid zero-argument event rejected");
    }

    /** @brief Constructs a host-only scalar contract independent of any script-provided metadata. */
    static std::vector<helen::script::LiveEventContract> Contracts() {
        return {helen::script::LiveEventContract(9,
            {helen::script::LiveNumberConstraint(0, 5, true)},
            {helen::script::LiveNumberConstraint(1, 8, false)})};
    }

    /** @brief Requires a terminal session to refuse all further work rather than resetting sequence or authority. */
    static void RequireClosed(helen::script::LiveEventSession& session) {
        bool rejected = false;
        const std::array<double,1> input{3};
        try { (void)session.Begin(9, input); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Closed live session was reused");
    }

    /** @brief Validates monotonic operation identity, host contracts, once-only completion and independent owner-thread access. */
    static void Sessions() {
        std::array<std::byte,16> identity{};
        identity[0] = std::byte{7};
        const std::array<double,1> input{3};
        const std::array<double,1> output{4};
        const auto firstReply = helen::script::LiveEventCodec::Encode(identity, 1, 9, output, true);
        helen::script::LiveEventSession session(identity, Contracts());
        const auto first = session.Begin(9, input);
        Require(helen::script::LiveEventCodec::Decode(first, identity, 1, 9, false) == std::vector<double>({3}), "First admitted input changed");
        Require(session.Complete(firstReply) == std::vector<double>({4}), "Valid admitted output changed");
        const auto second = session.Begin(9, input);
        Require(helen::script::LiveEventCodec::Decode(second, identity, 2, 9, false) == std::vector<double>({3}), "Operation sequence did not advance");
        bool stale = false;
        try { (void)session.Complete(firstReply); }
        catch (const std::exception&) { stale = true; }
        Require(stale, "Previous operation reply accepted for a new operation");
        RequireClosed(session);

        for (unsigned mode = 0; mode < 10; ++mode) {
            helen::script::LiveEventSession rejected(identity, Contracts());
            bool failed = false;
            try {
                if (mode == 0) { (void)rejected.Begin(10, input); }
                else if (mode == 1) { (void)rejected.Begin(9, {}); }
                else if (mode == 2) { const std::array<double,1> bad{6}; (void)rejected.Begin(9, bad); }
                else if (mode == 3) { const std::array<double,1> bad{0.5}; (void)rejected.Begin(9, bad); }
                else if (mode == 4) { (void)rejected.Complete(firstReply); }
                else {
                    (void)rejected.Begin(9, input);
                    if (mode == 5) { (void)rejected.Begin(9, input); }
                    else if (mode == 6) { rejected.Close(); (void)rejected.Complete(firstReply); }
                    else if (mode == 7) {
                        const std::array<double,1> bad{9};
                        (void)rejected.Complete(helen::script::LiveEventCodec::Encode(identity, 1, 9, bad, true));
                    } else if (mode == 8) {
                        (void)rejected.Complete(helen::script::LiveEventCodec::Encode(identity, 1, 9, {}, true));
                    } else {
                        (void)rejected.Complete(firstReply);
                        (void)rejected.Complete(firstReply);
                    }
                }
            } catch (const std::exception&) { failed = true; }
            Require(failed, "Invalid submission or completion accepted");
            RequireClosed(rejected);
        }
        helen::script::LiveEventSession owner(identity, Contracts());
        bool foreignRejected = false;
        std::thread foreign([&owner, &foreignRejected, &input]() {
            try { (void)owner.Begin(9, input); }
            catch (const std::exception&) { foreignRejected = true; }
        });
        foreign.join();
        Require(foreignRejected, "Foreign-thread session entry accepted");
        (void)owner.Begin(9, input);
        Require(owner.Complete(firstReply) == std::vector<double>({4}), "Foreign rejection corrupted owner session");
        std::vector<helen::script::LiveEventContract> multiple = Contracts();
        multiple.emplace_back(41, std::vector<helen::script::LiveNumberConstraint>{},
            std::vector<helen::script::LiveNumberConstraint>{helen::script::LiveNumberConstraint(-2, 2, false), helen::script::LiveNumberConstraint(1, 3, true)});
        helen::script::LiveEventSession vectorSession(identity, multiple);
        (void)vectorSession.Begin(41, {});
        const std::array<double,2> vectorResult{-1.5, 3};
        Require(vectorSession.Complete(helen::script::LiveEventCodec::Encode(identity, 1, 41, vectorResult, true)) == std::vector<double>({-1.5, 3}),
            "Selected vector event did not apply its own arity and constraints");
    }

    /** @brief Rejects malformed trusted configuration before any session or script request can use it. */
    static void ContractValidation() {
        for (unsigned mode = 0; mode < 8; ++mode) {
            bool rejected = false;
            try {
                std::array<std::byte,16> identity{}; identity[0] = std::byte{1};
                if (mode == 0) { (void)helen::script::LiveNumberConstraint(2, 1, false); }
                else if (mode == 1) { (void)helen::script::LiveNumberConstraint(0, std::numeric_limits<double>::infinity(), false); }
                else if (mode == 2) { (void)helen::script::LiveNumberConstraint(std::numeric_limits<double>::quiet_NaN(), 1, false); }
                else if (mode == 3) { (void)helen::script::LiveNumberConstraint(0.1, 0.9, true); }
                else if (mode == 4) { (void)helen::script::LiveEventContract(0, {}, {}); }
                else if (mode == 5) { (void)helen::script::LiveEventSession({}, Contracts()); }
                else if (mode == 6) { (void)helen::script::LiveEventSession(identity, {}); }
                else { auto contracts = Contracts(); contracts.push_back(contracts[0]); (void)helen::script::LiveEventSession(identity, contracts); }
            } catch (const std::exception&) { rejected = true; }
            Require(rejected, "Malformed host contract accepted");
        }
        helen::script::LiveNumberConstraint integral(-2.5, 2.5, true);
        integral.Validate(-2); integral.Validate(2);
        for (const double value : {2.5, -3.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()}) {
            bool rejected = false;
            try { integral.Validate(value); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Numeric constraint accepted invalid value");
        }
        for (unsigned side = 0; side < 2; ++side) {
            bool rejected = false;
            std::vector<helen::script::LiveNumberConstraint> tooMany(65, helen::script::LiveNumberConstraint(0, 1, true));
            try {
                if (side == 0) { (void)helen::script::LiveEventContract(9, tooMany, {}); }
                else { (void)helen::script::LiveEventContract(9, {}, tooMany); }
            } catch (const std::exception&) { rejected = true; }
            Require(rejected, "Oversized host contract accepted");
        }
        std::array<std::byte,16> identity{}; identity[0] = std::byte{1};
        std::vector<helen::script::LiveEventContract> contracts;
        for (std::uint32_t id = 1; id <= 32; ++id) { contracts.emplace_back(id, std::vector<helen::script::LiveNumberConstraint>{}, std::vector<helen::script::LiveNumberConstraint>{}); }
        helen::script::LiveEventSession full(identity, contracts);
        (void)full.Begin(32, {});
        Require(full.Complete(helen::script::LiveEventCodec::Encode(identity, 1, 32, {}, true)).empty(), "Maximum contract count rejected");
        contracts.emplace_back(33, std::vector<helen::script::LiveNumberConstraint>{}, std::vector<helen::script::LiveNumberConstraint>{});
        bool tooManyContracts = false;
        try { (void)helen::script::LiveEventSession(identity, contracts); }
        catch (const std::exception&) { tooManyContracts = true; }
        Require(tooManyContracts, "Oversized host event allowlist accepted");
    }
};
}

/** @brief Runs actual live protocol tests with console-only error reporting and no game process. */
int main() {
    SetErrorMode(0x8003);
    try {
        LiveEventProtocolTests::Codec();
        LiveEventProtocolTests::Sessions();
        LiveEventProtocolTests::ContractValidation();
        std::puts("{\"suite\":\"LiveEventProtocol\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "LIVE_PROTOCOL_FAILURE: %s\n", error.what());
        return 1;
    }
}
