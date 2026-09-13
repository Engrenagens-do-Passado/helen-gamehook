#include <HelenHook/StartupScriptProfile.h>
#include <windows.h>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {
/** @brief Verifies explicit host authority parsing without reading a pack or executing a script. */
class StartupScriptProfileTests final {
public:
    /** @brief Returns one complete game-neutral profile with no script-selected native or filesystem authority. */
    static std::string Document() {
        return "{\"schemaVersion\":1,\"id\":\"hud.scale\",\"packId\":\"generic-pack\",\"buildId\":\"build1\","
            "\"inputConfigKey\":\"ui.size\",\"runtimeSlot\":\"hud.scale\",\"minimum\":1,\"maximum\":8,"
            "\"source\":\"scripts/handler.js\",\"worker\":\"script-runtime/worker.exe\",\"workerSha256\":\"" + std::string(64, 'A') + "\","
            "\"containerName\":\"HelenHook.Script.0123456789abcdef0123456789abcdef\"}";
    }
    /** @brief Changes one exact fixture token while refusing an accidental ineffective test mutation. */
    static std::string Change(const std::string& from, const std::string& to) {
        std::string text = Document();
        const std::size_t position = text.find(from);
        if (position == std::string::npos) { throw std::runtime_error("Missing profile mutation token"); }
        text.replace(position, from.size(), to);
        return text;
    }
    /** @brief Requires invalid authority to fail before any process or native slot can be selected. */
    static void Reject(const std::string& text) {
        bool refused = false;
        try { (void)helen::StartupScriptProfile::Parse(text); }
        catch (const std::exception&) { refused = true; }
        if (!refused) { throw std::runtime_error("Invalid startup profile was accepted"); }
    }
    /** @brief Checks exact values, required fields, bounds, source confinement and independently declared worker identity. */
    static void Run() {
        const auto profile = helen::StartupScriptProfile::Parse(Document());
        if (profile.Id != "hud.scale" || profile.PackId != "generic-pack" || profile.BuildId != "build1" || profile.InputConfigKey != "ui.size" ||
            profile.RuntimeSlot != "hud.scale" || profile.Minimum != 1 || profile.Maximum != 8 || profile.Source != "scripts/handler.js" ||
            profile.Worker != "script-runtime/worker.exe" || profile.WorkerSha256 != std::string(64, 'A') ||
            profile.ContainerName != "HelenHook.Script.0123456789abcdef0123456789abcdef") { throw std::runtime_error("Required profile values changed"); }
        Reject("{}");
        Reject(Change("\"minimum\":1", "\"minimum\":9"));
        Reject(Change("\"maximum\":8", "\"maximum\":1e300"));
        Reject(Change("\"minimum\":1", "\"minimum\":\"1\""));
        Reject(Change("\"schemaVersion\":1", "\"schemaVersion\":2"));
        Reject(Change("\"id\":\"hud.scale\"", "\"id\":\"../outside\""));
        Reject(Change("\"packId\":\"generic-pack\"", "\"packId\":\"\""));
        Reject(Change(std::string(64, 'A'), std::string(64, 'Z')));
        Reject(Change("HelenHook.Script.", "ArbitraryProfile."));
        for (const std::string path : {"../secret.js", "/absolute.js", "C:/secret.js", "scripts/../secret.js", "scripts//handler.js", "scripts/NUL", "scripts/a.js:stream", "scripts/handler.js."}) {
            Reject(Change("scripts/handler.js", path));
        }
        Reject(Change("\"schemaVersion\":1", "\"extra\":true,\"schemaVersion\":1"));
        Reject(std::string(16385, ' '));
    }
};
}
/** @brief Runs host-profile validation with native failure dialogs disabled. */
int main() {
    SetErrorMode(0x8003);
    try { StartupScriptProfileTests::Run(); std::puts("{\"suite\":\"StartupScriptProfile\",\"outcome\":\"Pass\"}"); return 0; }
    catch (const std::exception& error) { std::fprintf(stderr, "STARTUP_PROFILE_FAILURE: %s\n", error.what()); return 1; }
}
