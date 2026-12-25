#include "LiveIniTarget.h"
#include <array>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
/** @brief Exercises actual session files and native operation authority, without replacing routing or publication with mocks. */
class LiveIniTargetTests final {
public:
    /** @brief Turns an observable isolation or publication mismatch into a console-only failure. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Writes fixture bytes under the caller's newly created directory. */
    static void Write(const std::filesystem::path& path, const std::string& bytes) {
        std::ofstream file(path, std::ios::binary);
        file << bytes;
        file.close();
        Require(!file.fail(), "Fixture write failed");
    }
    /** @brief Checks native descriptor admission rather than trusting valid test declarations to cover authorization. */
    static void Bindings(helen::SessionIniOverlay& overlay) {
        using namespace helen::script;
        const std::vector<std::vector<IniNumericBinding>> invalid{
            {}, {{L"Visual", L"Value", 0, 1, IniNumberFormat::Integer}, {L"visual", L"value", 0, 1, IniNumberFormat::Integer}}};
        for (const auto& bindings : invalid) {
            bool rejected = false;
            try { LiveIniTarget target(overlay, bindings, 1); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Empty or duplicate native bindings accepted");
        }
        for (const std::uint32_t mask : {0u, 2u, 0x80000000u}) {
            bool rejected = false;
            try { LiveIniTarget target(overlay, {{L"Visual", L"Value", 0, 1, IniNumberFormat::Integer}}, mask); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Native mask escaped declared field count");
        }
        const IniNumericBinding integer(L"Visual", L"Value", -2147483647 - 1, 2147483647, IniNumberFormat::Integer);
        Require(integer.Encode(-2147483648.0).Value == L"-2147483648" && integer.Encode(2147483647).Value == L"2147483647",
            "Signed integer boundaries lost precision or formatting");
        LiveIniTarget discrete(overlay, {IniNumericBinding(L"Visual", L"Enabled", 0, 1, IniNumberFormat::Boolean,
            std::vector<std::int32_t>{1})}, 1);
        const NativeEventPacket request(13, 1, 1, std::array<double, 1>{1});
        const std::string before = overlay.ReadBytes(overlay.RequirePath());
        discrete.Begin(request);
        bool rejectedChoice = false;
        try { discrete.Apply(request, std::array<double, 2>{1, 0}); }
        catch (const std::invalid_argument&) { rejectedChoice = true; }
        Require(rejectedChoice && overlay.ReadBytes(overlay.RequirePath()) == before, "Sparse target ignored discrete choice authority");
    }
    /** @brief Requires refusal to leave both routed and persistent bytes intact, and to consume pending authority. */
    static void Reject(helen::script::LiveIniTarget& target, helen::SessionIniOverlay& overlay,
        const std::filesystem::path& original, const helen::script::NativeEventPacket& request, std::span<const double> proposal) {
        const std::string originalBytes = overlay.ReadBytes(original);
        const std::string sessionBytes = overlay.ReadBytes(overlay.RequirePath());
        bool rejected = false;
        try { target.Apply(request, proposal); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected, "Invalid INI proposal accepted");
        rejected = false;
        try { target.Apply(request, std::array<double, 3>{1, 1, 0}); }
        catch (const std::logic_error&) { rejected = true; }
        Require(rejected && overlay.ReadBytes(original) == originalBytes && overlay.ReadBytes(overlay.RequirePath()) == sessionBytes,
            "Refused operation retained authority or changed a file");
    }
    /** @brief Catches unbounded field authority, ignored identity/cancellation and recapturing stale bytes after evaluation. */
    static void Run(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto original = root / "preferences.ini";
        const std::string before = "[Visual]\r\nEnabled=False\r\n";
        const std::string after = "[Visual]\r\nEnabled=True\r\n";
        Write(original, before);
        helen::FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"preferences", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Route initialization failed");
        helen::SessionIniOverlay overlay(routing, original);
        Bindings(overlay);
        LiveIniTarget target(overlay, {{L"Visual", L"Enabled", 0, 1, IniNumberFormat::Boolean},
            {L"Visual", L"Quality", 1, 4, IniNumberFormat::Integer}}, 3);
        const NativeEventPacket request(7, 1, 1, std::array<double, 1>{1});
        target.Begin(request);
        bool overlapping = false;
        try { target.Begin(request); }
        catch (const std::logic_error&) { overlapping = true; }
        Require(overlapping, "Overlapping Begin replaced the captured operation");
        target.Apply(request, std::array<double, 3>{1, 1, 0});
        Require(overlay.ReadBytes(original) == before && overlay.ReadBytes(overlay.RequirePath()) == after,
            "Partial INI apply failed or touched persistent file");
        Reject(target, overlay, original, request, std::array<double, 3>{1, 0, 0});
        const std::array<std::array<double, 3>, 8> invalid{{
            {2, 0, 2}, {1, 2, 0}, {1, 0.5, 0}, {1, 0, 1}, {1.5, 0, 0},
            {4, 0, 0}, {1, std::numeric_limits<double>::infinity(), 0}, {0, 0, 2}}};
        for (const auto& values : invalid) {
            target.Begin(request);
            Reject(target, overlay, original, request, values);
        }
        target.Begin(request);
        Reject(target, overlay, original, request, std::array<double, 1>{0});
        target.Begin(request);
        target.Cancel();
        Reject(target, overlay, original, request, std::array<double, 3>{1, 0, 0});
        target.Begin(request);
        const NativeEventPacket other(7, 2, 1, std::array<double, 1>{1});
        Reject(target, overlay, original, other, std::array<double, 3>{1, 0, 0});
        target.Begin(request);
        overlay.Stage(std::vector<helen::IniValueEdit>{{L"Visual", L"Enabled", L"False"}});
        Reject(target, overlay, original, request, std::array<double, 3>{1, 1, 0});
        target.Begin(request);
        target.Apply(request, std::array<double, 3>{0, 0, 0});
        Require(overlay.ReadBytes(original) == before && overlay.ReadBytes(overlay.RequirePath()) == before, "No-op mutated files");
        Write(original, "[Visual]\r\nEnabled=False\r\nQuality=1\r\n");
        target.Begin(request);
        Write(original, before);
        Reject(target, overlay, original, request, std::array<double, 3>{1, 1, 0});
    }
};
}
/** @brief Uses a fresh caller-owned directory and suppresses native crash dialogs in automated runs. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Supply a fresh fixture directory"); }
        LiveIniTargetTests::Run(std::filesystem::absolute(argv[1]));
        std::cout << "LIVE_INI_TARGET_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
