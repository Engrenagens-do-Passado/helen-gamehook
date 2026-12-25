#include "PersistentIniSetting.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <windows.h>

namespace {
/** @brief Exercises native-only saved setting selection and stale/foreign snapshot refusal on actual files. */
class PersistentIniSettingTests final {
public:
    /** @brief Writes exact fixture bytes; no game or installed configuration is selected. */
    static void Write(const std::filesystem::path& path, const std::string& bytes) {
        std::ofstream stream(path, std::ios::binary | std::ios::trunc);
        if (!stream || !stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()))) { throw std::runtime_error("INI fixture write failed"); }
    }
    /** @brief Checks first existing key, explicit key absence, capture identity and earlier-candidate changes. */
    static void Run(const std::filesystem::path& root) {
        using namespace helen::script;
        const auto engine = root / "Engine.ini";
        const auto game = root / "Game.ini";
        Write(engine, "[Other]\r\nKeep=1\r\n");
        Write(game, "[HUD]\r\nSize=9\r\n");
        PersistentIniSetting setting({engine, game}, "HUD", "Size");
        const auto saved = setting.Capture();
        if (saved.Path != game || saved.Value != "9") { throw std::runtime_error("Native candidate preference was lost"); }
        setting.RequireCurrent(saved);
        PersistentIniSetting foreign({engine, game}, "HUD", "Size");
        bool rejected = false;
        try { foreign.RequireCurrent(saved); } catch (const std::invalid_argument&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Foreign saved snapshot was accepted"); }
        Write(engine, "[HUD]\r\nSize=8\r\n");
        rejected = false;
        try { setting.RequireCurrent(saved); } catch (const std::runtime_error&) { rejected = true; }
        if (!rejected || setting.Capture().Value != "8") { throw std::runtime_error("Changed candidate selection was not detected"); }
        const auto baseline = setting.Capture();
        Write(engine, "[HUD]\r\nSize=8\r\n;unrelated change\r\n");
        rejected = false;
        try { setting.RequireCurrent(baseline); } catch (const std::runtime_error&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Same-value changed file bytes were accepted"); }
        const auto beforeReplacement = setting.Capture();
        std::filesystem::rename(engine, root / "displaced.ini");
        Write(engine, beforeReplacement.Bytes);
        rejected = false;
        try { setting.RequireCurrent(beforeReplacement); } catch (const std::runtime_error&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Same-byte replacement file was accepted as the captured original"); }
        Write(engine, "");
        Write(game, "[Other]\r\nKeep=2\r\n");
        const auto absent = setting.Capture();
        if (absent.Path != game || absent.Value.has_value()) { throw std::runtime_error("Missing key invented a saved value or chose the wrong existing fallback"); }
        std::filesystem::remove(game);
        const auto onlyEngine = setting.Capture();
        if (onlyEngine.Path != engine || !onlyEngine.Bytes.empty() || onlyEngine.Value.has_value()) {
            throw std::runtime_error("Empty sole candidate was not retained for explicit upsert");
        }
        const std::string utf16("\xff\xfe[\0H\0U\0D\0]\0\r\0\n\0S\0i\0z\0e\0=\0\x31\0\x30\0\r\0\n\0", 34);
        Write(engine, utf16);
        const auto unicode = setting.Capture();
        if (unicode.Bytes != utf16 || unicode.Value != "10") { throw std::runtime_error("UTF-16 saved state was not decoded with exact original bytes"); }
        setting.RequireCurrent(unicode);
        Write(engine, std::string("\xff\xfe\x00", 3));
        rejected = false;
        try { (void)setting.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Unreadable preferred candidate was silently bypassed"); }
        std::filesystem::remove(engine);
        rejected = false;
        try { (void)setting.Capture(); } catch (const std::runtime_error&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Missing candidates invented a persistent target"); }
    }
};
}
/** @brief Uses one fresh explicit fixture directory and console-only diagnostics. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Require a fresh fixture directory"); }
        PersistentIniSettingTests::Run(std::filesystem::absolute(argv[1]));
        std::cout << "PERSISTENT_INI_SETTING_CAPTURE_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
