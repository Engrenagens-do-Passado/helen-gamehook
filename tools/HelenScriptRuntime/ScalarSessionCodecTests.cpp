#include "ScalarSessionCodec.h"
#include <windows.h>
#include <cstdio>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Exercises canonical scalar frames and hostile peer data without trusting encode/decode round trips alone. */
class ScalarSessionCodecTests final {
public:
    /** @brief Reports the exact failed framing invariant using a console-only exception. */
    static void Require(bool condition, const char* message) {
        if (!condition) { throw std::runtime_error(message); }
    }
    /** @brief Requires malformed or wrong-session wire input to fail closed. */
    static void Reject(std::span<const std::byte> wire, const std::array<std::byte, 16>& session, bool result) {
        bool rejected = false;
        try { (void)helen::script::ScalarSessionCodec::Decode(wire, session, result); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Malformed scalar frame was accepted");
    }
    /** @brief Verifies literal wire bytes, session/direction separation, padding and hostile IEEE-754 payloads. */
    static void Run() {
        std::array<std::byte, 16> session{};
        session[0] = std::byte{7};
        const auto input = helen::script::ScalarSessionCodec::Encode(session, 1.5, false);
        Require(input[0] == std::byte{'H'} && input[1] == std::byte{'H'} && input[2] == std::byte{'S'} &&
            input[3] == std::byte{'C'} && input[4] == std::byte{1} && input[5] == std::byte{1} &&
            input[8] == std::byte{7} && input[30] == std::byte{0xf8} && input[31] == std::byte{0x3f},
            "Scalar input did not use its documented little-endian wire format");
        Require(helen::script::ScalarSessionCodec::Decode(input, session, false) == 1.5, "Input scalar changed");
        const auto output = helen::script::ScalarSessionCodec::Encode(session, -2.0, true);
        Require(output[5] == std::byte{2} && helen::script::ScalarSessionCodec::Decode(output, session, true) == -2.0,
            "Result scalar changed or lost its direction");
        Reject(input, session, true);
        Reject(output, session, false);
        auto another = session;
        another[1] = std::byte{1};
        Reject(input, another, false);
        Reject(input, {}, false);
        Reject(std::span(input).first(39), session, false);
        for (std::size_t index : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 32u, 33u, 34u, 35u, 36u, 37u, 38u, 39u}) {
            auto changed = input;
            changed[index] ^= std::byte{0x80};
            Reject(changed, session, false);
        }
        for (double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()}) {
            bool rejected = false;
            try { (void)helen::script::ScalarSessionCodec::Encode(session, value, true); }
            catch (const std::exception&) { rejected = true; }
            Require(rejected, "Nonfinite local scalar accepted");
        }
        auto hostile = input;
        hostile[30] = std::byte{0xf0};
        hostile[31] = std::byte{0x7f};
        Reject(hostile, session, false);
        hostile[24] = std::byte{1};
        Reject(hostile, session, false);
        bool empty = false;
        try { (void)helen::script::ScalarSessionCodec::Encode({}, 1.0, false); }
        catch (const std::exception&) { empty = true; }
        Require(empty, "Empty scalar session accepted");
    }
};
}
/** @brief Runs transport validation without launching a process or showing crash dialogs. */
int main() {
    SetErrorMode(0x8003);
    try {
        ScalarSessionCodecTests::Run();
        std::puts("{\"suite\":\"ScalarSessionCodec\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SCALAR_CODEC_FAILURE: %s\n", error.what());
        return 1;
    }
}
