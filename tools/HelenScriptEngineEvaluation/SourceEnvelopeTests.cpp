#include "ScriptSourceEnvelope.h"
#include "ScriptCapabilityClient.h"
#include "SuppliedScriptSource.h"
#include <windows.h>
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace {
/** @brief Fails the console suite immediately when an expected codec invariant does not hold. */
void Require(bool condition) {
    if (!condition) { throw std::runtime_error("Source envelope invariant failed"); }
}
/** @brief Requires encode to reject invalid source with its public validation error category. */
void RejectSource(std::string_view source) {
    bool rejected = false;
    try { (void)helen::sandbox::ScriptSourceEnvelope::Encode(source); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
}
/** @brief Requires decode to reject malformed wire bytes without engine entry or native side effects. */
void RejectWire(std::span<const std::byte> wire) {
    bool rejected = false;
    try { (void)helen::sandbox::ScriptSourceEnvelope::Decode(wire); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
}
/** @brief Requires malformed command-line source to fail before any supervisor launch work. */
void RejectBase64(std::string_view source) {
    bool rejected = false;
    try { (void)helen::sandbox::SuppliedScriptSource::Decode(source); }
    catch (const std::invalid_argument&) { rejected = true; }
    Require(rejected);
}
}

/** @brief Runs deterministic framing/encoding mutations with crash dialogs disabled. */
int main() {
    SetErrorMode(0x8003);
    try {
        using helen::sandbox::ScriptSourceEnvelope;
        Require(ScriptSourceEnvelope::Decode(helen::sandbox::SuppliedScriptSource::Decode("NDI=")) == "42");
        RejectBase64("");
        RejectBase64("NDI");
        RejectBase64("NDI=\n");
        RejectBase64("ND!=");
        RejectBase64("=AAA");
        RejectBase64("ND==");
        RejectBase64("wK8=");
        RejectBase64("AA==");
        RejectBase64(std::string(6000, 'A'));
        bool ordinaryRejected = false;
        try { helen::sandbox::ScriptCapabilityClient client(L"source|1|\\\\.\\pipe\\HelenHookProof-no-server"); }
        catch (const std::invalid_argument&) { ordinaryRejected = true; }
        Require(ordinaryRejected);
        const auto wire = ScriptSourceEnvelope::Encode("42");
        Require(ScriptSourceEnvelope::Decode(wire) == "42");
        const std::array<unsigned char, 10> expected{ 'H','H','J','S',1,0,2,0,'4','2' };
        for (std::size_t index = 0; index < expected.size(); ++index) {
            Require(wire[index] == static_cast<std::byte>(expected[index]));
        }
        const std::string unicode = "'\xF0\x9F\x98\x80'";
        Require(ScriptSourceEnvelope::Decode(ScriptSourceEnvelope::Encode(unicode)) == unicode);
        const std::string maximum(ScriptSourceEnvelope::MaximumSourceSize, 'a');
        Require(ScriptSourceEnvelope::Decode(ScriptSourceEnvelope::Encode(maximum)) == maximum);
        RejectSource("");
        RejectSource(std::string(ScriptSourceEnvelope::MaximumSourceSize + 1, 'a'));
        RejectSource(std::string("a\0b", 3));
        RejectSource("\xC0\xAF");
        RejectSource("\xED\xA0\x80");
        RejectSource("\xF4\x90\x80\x80");
        RejectSource("\xE2\x82");
        for (std::size_t length = 0; length < wire.size(); ++length) { RejectWire(std::span(wire).first(length)); }
        std::vector<std::byte> oversized(wire.begin(), wire.end());
        oversized.push_back(std::byte{0});
        RejectWire(oversized);
        for (std::size_t offset = 0; offset < 6; ++offset) {
            for (unsigned value = 0; value < 256; ++value) {
                if (static_cast<std::byte>(value) == wire[offset]) { continue; }
                auto changed = wire;
                changed[offset] = static_cast<std::byte>(value);
                RejectWire(changed);
            }
        }
        auto changed = wire;
        changed[6] = std::byte{0};
        RejectWire(changed);
        changed[6] = std::byte{255};
        changed[7] = std::byte{255};
        RejectWire(changed);
        for (std::size_t offset = 10; offset < wire.size(); ++offset) {
            changed = wire;
            changed[offset] = std::byte{1};
            RejectWire(changed);
        }
        changed = wire;
        changed[8] = std::byte{0};
        RejectWire(changed);
        changed[8] = std::byte{0xC0};
        changed[9] = std::byte{0xAF};
        RejectWire(changed);
        std::puts("{\"suite\":\"SourceEnvelope\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "SOURCE_ENVELOPE_FAILURE: %s\n", error.what());
        return 1;
    }
}
