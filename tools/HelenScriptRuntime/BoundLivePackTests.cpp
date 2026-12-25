#include "BoundLivePack.h"
#include "PersistentSettingAdmission.h"
#include "PersistentScalarInitialization.h"
#include "LiveScalarTarget.h"
#include <HelenHook/RuntimeValueStore.h>
#include <HelenHook/FileWriteRouteResolver.h>
#include <HelenHook/ActivePackSet.h>
#include <HelenHook/JsonParser.h>
#include <fstream>
#include <iostream>
#include <array>
#include <stdexcept>

namespace {
/** @brief Exercises resource ownership through parsed host approval, real routing and atomic native slots. */
class BoundLivePackTests final {
public:
    /** @brief Fails an observable ownership, publication or isolation mismatch. */
    static void Require(bool condition, const char* message) { if (!condition) { throw std::runtime_error(message); } }
    /** @brief Persistent-only live packs require native file ownership and their declared root, without creating a session route. */
    static void FileDependencies() {
        helen::ActivePackSet active;
        Require(!active.RequiresFileWriteService() && !active.RequiresDocumentsRoot(), "Empty selection requested file dependencies");
        active.LoadedPacks.emplace_back();
        active.LoadedPacks[0].Build.PersistentIniSettings.emplace_back("font", "documents",
            std::vector<std::filesystem::path>{"font.ini"}, "HUD", "Font");
        Require(!active.RequiresFileWriteService() && !active.RequiresDocumentsRoot(), "An inert declaration requested live dependencies");
        active.LiveScriptIds = {"hud.live"};
        Require(active.RequiresFileWriteService() && active.RequiresDocumentsRoot(), "Persistent-only live selection lost native dependencies");
        active.LoadedPacks[0].Build.PersistentIniSettings[0].Root = "game";
        Require(active.RequiresFileWriteService() && !active.RequiresDocumentsRoot(), "Game-only persistence required Documents");
        active.LiveScriptIds.clear();
        active.FileWriteRoutes = {{"session", "documents", "file.ini", helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}};
        Require(active.RequiresFileWriteService() && active.RequiresDocumentsRoot(), "Session-only selection lost native dependencies");
    }
    /** @brief Initialization reads exact saved state, preserves original bytes, and rejects stale or reused publication authority. */
    static void SavedInitialization(const std::filesystem::path& root) {
        using namespace helen::script;
        const std::filesystem::path original = root / "initialize.ini";
        const std::string before = "[HUD]\r\nFont=8\r\n";
        std::ofstream(original, std::ios::binary) << before;
        PersistentIniSetting setting({original}, "HUD", "Font");
        helen::RuntimeValueStore store;
        Require(store.RegisterSlot({"init.scale", "float32", 1}), "Initializer slot setup failed");
        LiveScalarTarget target(store, "init.scale", 1, 8);
        const LiveEventContract contract(24, {{0, 1, true}, {-2147483648.0, 2147483647.0, true}}, {{1, 8, false}});
        PersistentScalarInitialization initial(setting, target, contract);
        Require(initial.Begin() == std::array<double, 2>{1, 8}, "Initializer lost saved value presence or exact number");
        initial.Apply(std::array<double, 1>{4});
        Require(store.TryGetDouble("init.scale") == 4 && helen::SessionIniOverlay::ReadBytes(original) == before,
            "Initialization wrote the INI or failed to publish scalar state");
        bool rejected = false;
        try { (void)initial.Begin(); } catch (const std::logic_error&) { rejected = true; }
        Require(rejected, "Initialization authority was reusable");
        const std::string absent = "[HUD]\r\nOther=8\r\n";
        std::ofstream(original, std::ios::binary) << absent;
        PersistentScalarInitialization missing(setting, target, contract);
        Require(missing.Begin() == std::array<double, 2>{0, 0}, "Missing saved key became a fabricated native value");
        missing.Apply(std::array<double, 1>{6});
        Require(helen::SessionIniOverlay::ReadBytes(original) == absent, "Missing-key initialization saved a default");
        for (const std::string& value : {"", "8.0", "8junk", "2147483648", "-2147483649", "NaN"}) {
            std::ofstream(original, std::ios::binary) << "[HUD]\r\nFont=" << value;
            PersistentScalarInitialization invalid(setting, target, contract);
            rejected = false;
            try { (void)invalid.Begin(); } catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected && store.TryGetDouble("init.scale") == 6, "Malformed saved text was coerced or published");
        }
        std::ofstream(original, std::ios::binary) << before;
        PersistentScalarInitialization staleFile(setting, target, contract);
        (void)staleFile.Begin();
        std::ofstream(original, std::ios::binary) << "[HUD]\r\nFont=9";
        rejected = false;
        try { staleFile.Apply(std::array<double, 1>{8}); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected && store.TryGetDouble("init.scale") == 6, "Changed saved baseline still initialized scalar");
        PersistentScalarInitialization staleScalar(setting, target, contract);
        (void)staleScalar.Begin();
        Require(store.SetDouble("init.scale", 2), "Stale scalar fixture update failed");
        rejected = false;
        try { staleScalar.Apply(std::array<double, 1>{8}); } catch (const std::runtime_error&) { rejected = true; }
        Require(rejected && store.TryGetDouble("init.scale") == 2, "Initialization overwrote changed scalar state");
        PersistentScalarInitialization cancelled(setting, target, contract);
        (void)cancelled.Begin();
        cancelled.Cancel();
        rejected = false;
        try { cancelled.Apply(std::array<double, 1>{8}); } catch (const std::logic_error&) { rejected = true; }
        Require(rejected && store.TryGetDouble("init.scale") == 2, "Cancelled initialization still published");
        PersistentScalarInitialization invalidReply(setting, target, contract);
        (void)invalidReply.Begin();
        rejected = false;
        try { invalidReply.Apply(std::array<double, 1>{9}); } catch (const std::invalid_argument&) { rejected = true; }
        Require(rejected && store.TryGetDouble("init.scale") == 2, "Initialization published an out-of-contract scalar");
    }
    /** @brief Resolves candidates without granting session routing and rejects paths whose Windows interpretation escapes the declared spelling. */
    static void ResolveCandidates(const std::filesystem::path& root) {
        const helen::FileWriteRouteResolver resolver(root, root / "missing-documents");
        Require(resolver.ResolvePath("game", "Config/preferences.ini") == root / "Config/preferences.ini",
            "Candidate resolution required an existing file or unrelated Documents root");
        const std::array<std::filesystem::path, 21> invalid = {"", "../outside.ini", "Config/../outside.ini",
            "C:/outside.ini", "/outside.ini", "config.ini:stream", "Config./file.ini", "Config /file.ini",
            "NUL.ini", "Config/COM1.ini", "Config/file?.ini", "Config/file*.ini", "Config/",
            "Config/file|name.ini", "Config/CONIN$.ini", "Config/CONOUT$.ini", L"Config/LPT\u00b2.ini",
            std::wstring(L"Config/a\0b.ini", 14), "Config/file\nname.ini", std::string(513, 'a'), "Config/./file.ini"};
        for (const std::filesystem::path& path : invalid) {
            bool rejected = false;
            try { (void)resolver.ResolvePath("game", path); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Unsafe native candidate spelling was accepted");
        }
        for (const std::string& logicalRoot : {std::string("documents"), std::string("foreign")}) {
            bool rejected = false;
            try { (void)resolver.ResolvePath(logicalRoot, "file.ini"); }
            catch (const std::invalid_argument&) { rejected = true; }
            Require(rejected, "Missing or unsupported selected root was accepted");
        }
        const helen::FileWriteRouteResolver documentsOnly(root / "missing-game", root);
        Require(documentsOnly.ResolvePath("documents", "Config/COM10.ini") == root / "Config/COM10.ini",
            "Documents resolution depended on the game root or rejected a non-device filename");
    }
    /** @brief Supplies a complete neutral host approval whose targets cannot be selected by worker output. */
    static std::string ProfileText() {
        return R"({"schemaVersion":1,"id":"neutral.live","packId":"neutral","buildId":"retail","source":"scripts/main.js",
"worker":"script-runtime/worker.exe","workerSha256":")" + std::string(64, 'A') + R"(",
"containerName":"HelenHook.Script.0123456789abcdef0123456789abcdef","events":[
{"id":9,"name":"scale.change","inputs":[],"outputs":[{"minimum":1,"maximum":8,"integerOnly":false}],
"target":{"kind":"scalar","slot":"hud.scale","minimum":1,"maximum":8}},
{"id":17,"name":"visual.change","inputs":[{"minimum":0,"maximum":1,"integerOnly":true}],
"outputs":[{"minimum":0,"maximum":1,"integerOnly":true},{"minimum":0,"maximum":1,"integerOnly":true}],
"target":{"kind":"session-ini","route":"preferences","allowedMask":1,"fields":[{"section":"Visual","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"}]}}
]})";
    }
    /** @brief Exercises independently approved persistence through the actual binding factory, not a directly constructed target. */
    static void PersistentBinding(const std::filesystem::path& root) {
        using namespace helen::script;
        const std::string before = "[HUD]\r\nFont=7\r\n";
        const std::filesystem::path original = root / "font.ini";
        std::ofstream(original, std::ios::binary) << before;
        std::string text = ProfileText();
        text.resize(text.find("\"events\""));
        text += R"("events":[{"id":23,"name":"font.change","inputs":[],"outputs":[
{"minimum":5,"maximum":10,"integerOnly":true},{"minimum":1,"maximum":8,"integerOnly":false}],
"target":{"kind":"persistent-ini-scalar","setting":"font","slot":"hud.scale","minimum":5,"maximum":10,"scalarMinimum":1,"scalarMaximum":8}}]})";
        const LiveScriptProfile profile = LiveScriptProfile::Parse(text);
        helen::LoadedBuildPack pack;
        pack.Pack.Id = "neutral";
        pack.Build.Id = "retail";
        pack.Build.LiveScriptIds = {"neutral.live"};
        pack.Build.RuntimeSlots = {{"hud.scale", "float32", 4}};
        pack.Build.PersistentIniSettings.emplace_back("font", "game", std::vector<std::filesystem::path>{"missing.ini", "font.ini"}, "HUD", "Font");
        helen::RuntimeValueStore values;
        Require(values.RegisterSlot(pack.Build.RuntimeSlots[0]), "Persistent slot setup failed");
        const helen::FileWriteRouteResolver resolver(root, root);
        helen::FileWriteRoutingService routing(root / "persistent-cache", root);
        DWORD error = 0;
        Require(routing.Initialize({}, error), "Persistent routing setup failed");
        auto bound = BoundLivePack::Create(profile, pack, values, resolver, &routing);
        auto invalid = pack;
        invalid.Build.PersistentIniSettings.clear();
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.PersistentIniSettings.push_back(invalid.Build.PersistentIniSettings[0]);
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.PersistentIniSettings[0].Paths = {"../font.ini"};
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.RuntimeSlots.clear();
        Reject(profile, invalid, values, resolver, &routing);
        Reject(profile, pack, values, resolver, nullptr);
        auto competing = pack;
        competing.Pack.Id = "other-pack";
        competing.Build.PersistentIniSettings[0].Root = "documents";
        competing.Build.PersistentIniSettings[0].Section = "hud";
        competing.Build.PersistentIniSettings[0].Key = "font";
        bool conflict = false;
        try { PersistentSettingAdmission::ValidateClaims(std::array{pack, competing}, resolver); }
        catch (const std::invalid_argument&) { conflict = true; }
        Require(conflict, "Different logical roots hid competing physical persistent-key claims");
        competing.Build.PersistentIniSettings[0].Key = "Other";
        PersistentSettingAdmission::ValidateClaims(std::array{pack, competing}, resolver);
        const std::filesystem::path linked = root / "linked.ini";
        Require(CreateHardLinkW(linked.c_str(), original.c_str(), nullptr) != FALSE, "Hardlink fixture setup failed");
        Reject(profile, pack, values, resolver, &routing);
        Require(std::filesystem::remove(linked), "Hardlink fixture cleanup failed");
        const std::filesystem::path unselectedDirectory = root / "unselected-directory";
        Require(std::filesystem::create_directory(unselectedDirectory), "Directory candidate fixture setup failed");
        invalid = pack; invalid.Build.PersistentIniSettings[0].Paths = {"font.ini", "unselected-directory"};
        Reject(profile, invalid, values, resolver, &routing);
        const std::filesystem::path unselectedMarker = root / "missing.ini.helenhook-recovery.json";
        std::ofstream(unselectedMarker, std::ios::binary) << "unresolved";
        Reject(profile, pack, values, resolver, &routing);
        Require(std::filesystem::remove(unselectedMarker), "Unselected marker fixture cleanup failed");
        const std::filesystem::path longName = root / "persistent long filename.ini";
        std::ofstream(longName, std::ios::binary) << before;
        std::array<wchar_t, 32768> shortName{};
        const DWORD shortLength = GetShortPathNameW(longName.c_str(), shortName.data(), static_cast<DWORD>(shortName.size()));
        Require(shortLength != 0 && shortLength < shortName.size(), "Short-name fixture inspection failed");
        const std::filesystem::path shortFile = std::filesystem::path(shortName.data()).filename();
        if (shortFile != longName.filename()) {
            invalid = pack; invalid.Build.PersistentIniSettings[0].Paths = {shortFile};
            Reject(profile, invalid, values, resolver, &routing);
            std::cout << "PERSISTENT_SHORT_ALIAS_REJECTED\n";
        } else {
            std::cout << "PERSISTENT_SHORT_ALIAS_NOT_AVAILABLE\n";
        }
        const std::filesystem::path marker = original.wstring() + L".helenhook-recovery.json";
        std::ofstream(marker, std::ios::binary) << "unresolved";
        Reject(profile, pack, values, resolver, &routing);
        Require(std::filesystem::remove(marker), "Fixture marker cleanup failed");
        Require(helen::SessionIniOverlay::ReadBytes(original) == before, "Binding validation changed persistent bytes");
        const NativeEventPacket request(23, 1, 1, {});
        bound->Target().Begin(request);
        bound->Target().Apply(request, std::array<double, 2>{10, 8});
        Require(values.TryGetDouble("hud.scale") == 8 &&
            helen::SessionIniOverlay::ReadBytes(original) == "[HUD]\r\nFont=10" && !std::filesystem::exists(marker),
            "Bound persistent grant did not publish and clean up its own setting and slot");
    }
    /** @brief Requires binding failure while all real resource bytes/values remain unchanged. */
    static void Reject(const helen::script::LiveScriptProfile& profile, const helen::LoadedBuildPack& pack,
        helen::RuntimeValueStore& values, const helen::FileWriteRouteResolver& resolver, helen::FileWriteRoutingService* routing) {
        bool rejected = false;
        try { (void)helen::script::BoundLivePack::Create(profile, pack, values, resolver, routing); }
        catch (const std::exception&) { rejected = true; }
        Require(rejected && values.TryGetDouble("hud.scale") == 4, "Invalid pack grant bound or changed a scalar");
    }
    /** @brief Exercises exact ownership and resolved route identity, including a forged route ID attached to another real file. */
    static void Run(const std::filesystem::path& root) {
        using namespace helen::script;
        ResolveCandidates(root);
        FileDependencies();
        SavedInitialization(root);
        PersistentBinding(root);
        const auto original = root / "preferences.ini";
        const auto other = root / "other.ini";
        const std::string before = "[Visual]\r\nEnabled=False\r\n";
        std::ofstream(original, std::ios::binary) << before;
        std::ofstream(other, std::ios::binary) << before;
        helen::FileWriteRoutingService routing(root / "cache", root);
        DWORD error = 0;
        Require(routing.Initialize({{"preferences", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Routing setup failed");
        helen::RuntimeValueStore values;
        Require(values.RegisterSlot({"hud.scale", "float32", 1}), "Slot setup failed");
        helen::LoadedBuildPack pack;
        pack.Pack.Id = "neutral";
        pack.Build.Id = "retail";
        pack.Build.LiveScriptIds = {"neutral.live"};
        pack.Build.RuntimeSlots = {{"hud.scale", "float32", 1}};
        pack.Build.FileWriteRoutes = {{"preferences", "game", "preferences.ini", helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}};
        const helen::FileWriteRouteResolver resolver(root, root);
        const LiveScriptProfile profile = LiveScriptProfile::Parse(ProfileText());
        auto bound = BoundLivePack::Create(profile, pack, values, resolver, &routing);
        Require(bound->FindEvent("scale.change") && bound->FindEvent("scale.change")->Contract.Id() == 9 &&
            !bound->FindEvent("other.operation") && bound->Contracts().size() == 2, "Bound callback lookup changed authority");
        const NativeEventPacket scale(9, 1, 1, {});
        bound->Target().Begin(scale);
        bound->Target().Apply(scale, std::array<double, 1>{4});
        const NativeEventPacket ini(17, 2, 1, std::array<double, 1>{1});
        bound->Target().Begin(ini);
        bound->Target().Apply(ini, std::array<double, 2>{1, 1});
        const auto overlay = routing.GetRouteDiagnostics()[0].OverlayPath;
        const std::string after = "[Visual]\r\nEnabled=True\r\n";
        Require(values.TryGetDouble("hud.scale") == 4 && helen::SessionIniOverlay::ReadBytes(original) == before &&
            helen::SessionIniOverlay::ReadBytes(overlay) == after, "Bound operations changed the wrong resource");
        auto invalid = pack;
        invalid.Pack.Id = "foreign";
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.Id = "foreign";
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.LiveScriptIds = {"foreign"};
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.RuntimeSlots.clear();
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.RuntimeSlots[0].Type = "pointer";
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.RuntimeSlots.push_back(invalid.Build.RuntimeSlots[0]);
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.StartupScriptIds = {"legacy.startup"};
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.FileWriteRoutes.clear();
        Reject(profile, invalid, values, resolver, &routing);
        invalid = pack; invalid.Build.FileWriteRoutes[0].ReadPolicy = helen::FileReadPolicy::Original;
        Reject(profile, invalid, values, resolver, &routing);
        Reject(profile, pack, values, resolver, nullptr);
        helen::FileWriteRoutingService foreign(root / "foreign-cache", root);
        Require(foreign.Initialize({{"preferences", other, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Redirected}}, error), "Foreign route setup failed");
        Reject(profile, pack, values, resolver, &foreign);
        helen::FileWriteRoutingService originalRead(root / "original-read-cache", root);
        Require(originalRead.Initialize({{"preferences", original, helen::FileWritePolicy::Redirect, helen::FileReadPolicy::Original}}, error), "Original-read setup failed");
        Reject(profile, pack, values, resolver, &originalRead);
        Require(helen::SessionIniOverlay::ReadBytes(original) == before && helen::SessionIniOverlay::ReadBytes(other) == before &&
            helen::SessionIniOverlay::ReadBytes(overlay) == after &&
            helen::SessionIniOverlay::ReadBytes(foreign.GetRouteDiagnostics()[0].OverlayPath) == before, "Rejected grant binding changed file bytes");
        std::string scalarProfile = ProfileText();
        const std::size_t secondEvent = scalarProfile.find(",\n{\"id\":17");
        Require(secondEvent != std::string::npos, "Scalar-only fixture boundary missing");
        scalarProfile.resize(secondEvent);
        scalarProfile += "]}";
        auto scalarOnly = BoundLivePack::Create(LiveScriptProfile::Parse(scalarProfile), pack, values, resolver, nullptr);
        scalarOnly->Target().Begin(scale);
        scalarOnly->Target().Apply(scale, std::array<double, 1>{6});
        Require(values.TryGetDouble("hud.scale") == 6 && helen::SessionIniOverlay::ReadBytes(original) == before,
            "Scalar-only pack required unrelated routing or changed a file");
        scalarProfile.pop_back();
        scalarProfile += R"(,"menu":{"interface":"menu.numeric","bindings":[{"name":"Helen_Read","kind":"read-scalar","target":"hud.scale"}]}})";
        Require(values.SetDouble("hud.scale", 4), "Menu rejection baseline setup failed");
        Reject(LiveScriptProfile::Parse(scalarProfile), pack, values, resolver, nullptr);
        const auto layout = helen::JsonParser::Parse(R"({"id":"menu.numeric","kind":"x86-vtable","arguments":{"recordSize":16,"tagOffset":0,"tagWidth":4,"numberOffset":8,"numberTag":3,"undefinedTag":0},"result":{"recordSize":16,"tagOffset":0,"tagWidth":1,"numberOffset":4,"numberTag":3,"undefinedTag":0},"resultOffset":32,"originalMethodIndex":1})");
        Require(layout.has_value(), "Menu descriptor fixture is invalid JSON");
        pack.Build.ExternalInterface = helen::X86ExternalInterfaceDefinition::Parse(*layout);
        const LiveScriptProfile menuProfile = LiveScriptProfile::Parse(scalarProfile);
        const auto menuBound = BoundLivePack::Create(menuProfile, pack, values, resolver, nullptr);
        Require(menuBound->Profile.Menu && menuBound->Profile.Menu->Bindings[0].Target == "hud.scale" &&
            values.TryGetDouble("hud.scale") == 4, "Menu admission lost read authority or mutated scalar");
        std::string wrongInterface = scalarProfile;
        wrongInterface.replace(wrongInterface.find("menu.numeric"), 12, "menu.other");
        Reject(LiveScriptProfile::Parse(wrongInterface), pack, values, resolver, nullptr);
        std::string foreignRead = scalarProfile;
        foreignRead.replace(foreignRead.rfind("hud.scale"), 9, "foreign.scale");
        Require(values.RegisterSlot({"foreign.scale", "float32", 2}), "Foreign menu slot setup failed");
        Reject(LiveScriptProfile::Parse(foreignRead), pack, values, resolver, nullptr);
        auto declared = pack;
        declared.Build.RuntimeSlots.push_back({"foreign.scale", "float32", 2});
        const auto ownRead = BoundLivePack::Create(LiveScriptProfile::Parse(foreignRead), declared, values, resolver, nullptr);
        Require(ownRead->Profile.Menu.has_value(), "Own read-only slot required an unrelated write grant");
        declared.Build.RuntimeSlots.back().Type = "int32";
        Reject(LiveScriptProfile::Parse(foreignRead), declared, values, resolver, nullptr);
        declared.Build.RuntimeSlots.back().Type = "float32";
        declared.Build.RuntimeSlots.push_back(declared.Build.RuntimeSlots.back());
        Reject(LiveScriptProfile::Parse(foreignRead), declared, values, resolver, nullptr);
        declared.Build.RuntimeSlots.pop_back();
        declared.Build.RuntimeSlots.back().Id = "missing.scale";
        foreignRead.replace(foreignRead.rfind("foreign.scale"), 13, "missing.scale");
        Reject(LiveScriptProfile::Parse(foreignRead), declared, values, resolver, nullptr);
    }
};
}
/** @brief Runs only in a fresh fixture directory, with native failure dialogs disabled. */
int wmain(int argc, wchar_t** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 2 || !std::filesystem::create_directory(argv[1])) { throw std::invalid_argument("Supply a fresh fixture directory"); }
        BoundLivePackTests::Run(std::filesystem::absolute(argv[1]));
        std::cout << "BOUND_LIVE_PACK_PASS\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
