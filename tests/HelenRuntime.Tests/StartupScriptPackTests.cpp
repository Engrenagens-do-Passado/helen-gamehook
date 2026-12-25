#include <HelenHook/PackRepository.h>
#include <HelenHook/ActivePackSetBuilder.h>
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {
/** @brief Exercises script opt-in using the real split-pack loader and multi-pack conflict validator. */
class StartupScriptPackTests final {
public:
    /** @brief Loads the deliverable through production pack selection and rejects legacy writers or missing pack-scoped assets. */
    static void RunBatman(const std::filesystem::path& root) {
        const auto loaded = helen::PackRepository().LoadPackSetForExecutable(root, "ShippingPC-BmGame.exe", 38758728,
            "4DAC1F5E2AC6710B7378FDCE74601F616F4753E3756CB5FDA63C7519CC2EB028", {"batman-aa-script-subtitles"});
        helen::ActivePackSet active;
        std::string failure;
        if (!loaded || !helen::ActivePackSetBuilder().TryBuild(*loaded, active, failure)) {
            throw std::runtime_error("Staged Batman script pack failed actual runtime loading: " + failure);
        }
        if (active.StartupScriptIds != std::vector<std::string>{"batman-aa-subtitle-startup"} ||
            !active.StartupCommandIds.empty() || !active.Commands.empty() || !active.StateObservers.empty() ||
            !active.ExternalBindings.empty() || !active.VirtualFiles.empty() || !active.FileWriteRoutes.empty()) {
            throw std::runtime_error("Staged Batman pack retained legacy writers or lost script startup ownership");
        }
        if (active.RuntimeSlots.size() != 1 || active.RuntimeSlots[0].Id != "subtitle.scale" ||
            active.RuntimeSlots[0].Type != "float32" || active.Hooks.size() != 1 ||
            active.TextureReplacements.size() != 1 || !active.EnableD3d9TextureReplacementHooks) {
            throw std::runtime_error("Staged Batman pack lost its native subtitle slot/hook/texture contract");
        }
        const auto blob = active.Hooks[0].AssetResolver.Resolve(active.Hooks[0].Definition.Blob.AssetPath);
        const auto texture = active.TextureReplacements[0].AssetResolver.Resolve(active.TextureReplacements[0].Definition.ReplacementPath);
        if (!blob || !texture || !std::filesystem::is_regular_file(*blob) || !std::filesystem::is_regular_file(*texture)) {
            throw std::runtime_error("Staged Batman pack cannot resolve its native recipe or font texture");
        }
        std::puts("{\"suite\":\"StagedBatmanStartupPack\",\"outcome\":\"Pass\",\"legacyWriters\":false}");
    }
    /** @brief Writes only fixture manifests under the fresh test directory supplied by the runner. */
    static void Write(const std::filesystem::path& path, const std::string& text) {
        std::ofstream stream(path, std::ios::binary | std::ios::trunc);
        if (!stream || !stream.write(text.data(), static_cast<std::streamsize>(text.size()))) { throw std::runtime_error("Fixture manifest write failed"); }
    }
    /** @brief Serializes the optional script field without changing the rest of the valid minimal fixture. */
    static void Build(const std::filesystem::path& root, const std::string& field) {
        Write(root / "startup-fixture/builds/test/build.json",
            "{\"id\":\"test\",\"executable\":\"fixture.exe\",\"match\":{\"fileSize\":123,\"sha256\":\"" + std::string(64, 'a') + "\"}" + field + "}");
    }
    /** @brief Loads exactly the named fixture, refusing malformed declarations rather than selecting another pack. */
    static std::optional<helen::LoadedBuildPackSet> Load(const std::filesystem::path& root) {
        return helen::PackRepository().LoadPackSetForExecutable(root, "fixture.exe", 123, std::string(64, 'a'), {"startup-fixture"});
    }
    /** @brief Catches the real loader dropping live requests, lifecycle ambiguity and cross-pack worker authority collisions. */
    static void Live(const std::filesystem::path& root) {
        Build(root, ",\"liveScripts\":[\"hud.live\"]");
        const auto loaded = Load(root);
        if (!loaded || loaded->Packs[0].Build.LiveScriptIds != std::vector<std::string>{"hud.live"}) {
            throw std::runtime_error("Actual pack loader discarded the live script declaration");
        }
        helen::ActivePackSet active;
        std::string failure;
        if (!helen::ActivePackSetBuilder().TryBuild(*loaded, active, failure) ||
            active.LiveScriptIds != std::vector<std::string>{"hud.live"} || active.LoadedPacks[0].Pack.Id != "startup-fixture") {
            throw std::runtime_error("Active pack merge lost live profile ownership");
        }
        auto conflicting = *loaded;
        conflicting.Packs.push_back(loaded->Packs[0]);
        conflicting.Packs[1].Pack.Id = "another-pack";
        if (helen::ActivePackSetBuilder().TryBuild(conflicting, active, failure)) {
            throw std::runtime_error("Duplicate live profile across packs accepted");
        }
        conflicting = *loaded;
        conflicting.Packs[0].Build.StartupScriptIds.push_back("hud.startup");
        if (helen::ActivePackSetBuilder().TryBuild(conflicting, active, failure)) {
            throw std::runtime_error("Programmatic mixed script lifecycles accepted");
        }
        conflicting = *loaded;
        conflicting.Packs[0].Build.LiveScriptIds.push_back("second.live");
        if (helen::ActivePackSetBuilder().TryBuild(conflicting, active, failure)) {
            throw std::runtime_error("Multiple live workers in one pack accepted");
        }
        conflicting = *loaded;
        conflicting.Packs.clear();
        for (unsigned index = 0; index < 8; ++index) {
            auto pack = loaded->Packs[0];
            pack.Pack.Id = "pack-" + std::to_string(index);
            pack.Build.LiveScriptIds = {"live-" + std::to_string(index)};
            conflicting.Packs.push_back(std::move(pack));
        }
        if (!helen::ActivePackSetBuilder().TryBuild(conflicting, active, failure) || active.LiveScriptIds.size() != 8) {
            throw std::runtime_error("Exact live worker budget was rejected");
        }
        auto excess = loaded->Packs[0];
        excess.Pack.Id = "startup-excess";
        excess.Build.LiveScriptIds.clear();
        excess.Build.StartupScriptIds = {"startup-excess"};
        conflicting.Packs.push_back(excess);
        if (helen::ActivePackSetBuilder().TryBuild(conflicting, active, failure)) {
            throw std::runtime_error("Mixed lifecycle aggregate worker budget was exceeded");
        }
        for (const std::string field : {",\"liveScripts\":null", ",\"liveScripts\":1", ",\"liveScripts\":[1]",
            ",\"liveScripts\":[\"\"]", ",\"liveScripts\":[\"../escape\"]", ",\"liveScripts\":[\"same\",\"same\"]",
            ",\"liveScripts\":[\"one\",\"two\"]", ",\"liveScripts\":[\"one\"],\"startupScripts\":[\"two\"]"}) {
            Build(root, field);
            if (Load(root)) { throw std::runtime_error("Malformed or ambiguous live declaration accepted"); }
        }
    }
    /** @brief Verifies real persistent-key declaration loading, unsafe-path refusal and independent same-file ownership. */
    static void PersistentSettings(const std::filesystem::path& root) {
        Build(root, R"(,"persistentIniSettings":[{"id":"hud.font","root":"documents","paths":["Example/Engine.ini","Example/Game.ini"],"section":"HUD","key":"FontSize"}])");
        const auto loaded = Load(root);
        if (!loaded || loaded->Packs[0].Build.PersistentIniSettings.size() != 1 ||
            loaded->Packs[0].Build.PersistentIniSettings[0].Paths.size() != 2 ||
            loaded->Packs[0].Build.PersistentIniSettings[0].Section != "HUD") {
            throw std::runtime_error("Actual pack loader discarded persistent setting ownership");
        }
        for (const std::string declaration : {"null", "{}", R"([{"id":"hud.font","root":"absolute","paths":["prefs.ini"],"section":"HUD","key":"FontSize"}])",
            R"([{"id":"hud.font","root":"game","paths":["../prefs.ini"],"section":"HUD","key":"FontSize"}])",
            R"([{"id":"hud.font","root":"game","paths":[],"section":"HUD","key":"FontSize"}])",
            R"([{"id":"hud.font","root":"game","paths":["prefs.ini","PREFS.INI"],"section":"HUD","key":"FontSize"}])",
            R"([{"id":"hud.font","root":"game","paths":["prefs.ini"],"section":"HUD]","key":"FontSize"}])",
            R"([{"id":"hud.font","root":"game","paths":["prefs.ini"],"section":"HUD","key":"FontSize","extra":1}])"}) {
            Build(root, ",\"persistentIniSettings\":" + declaration);
            if (Load(root)) { throw std::runtime_error("Unsafe persistent setting declaration accepted"); }
        }
        auto conflict = *loaded;
        conflict.Packs.push_back(loaded->Packs[0]);
        conflict.Packs[1].Pack.Id = "foreign";
        helen::ActivePackSet active;
        std::string failure;
        if (helen::ActivePackSetBuilder().TryBuild(conflict, active, failure)) {
            throw std::runtime_error("Cross-pack persistent key ownership conflict accepted");
        }
        conflict.Packs[1].Build.PersistentIniSettings[0].Key = "DifferentKey";
        if (!helen::ActivePackSetBuilder().TryBuild(conflict, active, failure)) {
            throw std::runtime_error("Independent persistent keys in the same file were conflated");
        }
        conflict.Packs[1].Build.PersistentIniSettings[0].Key = "FontSize";
        conflict.Packs[0].Build.PersistentIniSettings[0].Section = "HUD\\Part";
        conflict.Packs[1].Build.PersistentIniSettings[0].Section = "HUD/Part";
        if (!helen::ActivePackSetBuilder().TryBuild(conflict, active, failure)) {
            throw std::runtime_error("INI section names were incorrectly normalized as filesystem paths");
        }
        conflict.Packs[0].Build.PersistentIniSettings[0].Section = "HUD|Part";
        conflict.Packs[1].Build.PersistentIniSettings[0].Section = "HUD";
        conflict.Packs[1].Build.PersistentIniSettings[0].Key = "Part|FontSize";
        if (!helen::ActivePackSetBuilder().TryBuild(conflict, active, failure)) {
            throw std::runtime_error("Persistent ownership fields have ambiguous delimiter encoding");
        }
        for (const std::string path : {"CON.ini", "aux.cfg", "dir/LPT1.ini", "prefs.ini.", "prefs.ini ", "a?.ini", "prefs.ini:stream", "C:/prefs.ini"}) {
            Build(root, ",\"persistentIniSettings\":[{\"id\":\"hud.font\",\"root\":\"game\",\"paths\":[\"" + path +
                "\"],\"section\":\"HUD\",\"key\":\"FontSize\"}]");
            if (Load(root)) { throw std::runtime_error("Ambiguous Windows persistent candidate was accepted"); }
        }
        for (unsigned count : {8U, 9U}) {
            std::string candidates;
            for (unsigned index = 0; index < count; ++index) {
                if (index != 0) { candidates += ','; }
                candidates += "\"Example/" + std::to_string(index) + ".ini\"";
            }
            Build(root, ",\"persistentIniSettings\":[{\"id\":\"hud.font\",\"root\":\"game\",\"paths\":[" + candidates +
                "],\"section\":\"HUD\",\"key\":\"FontSize\"}]");
            if (Load(root).has_value() != (count == 8)) { throw std::runtime_error("Persistent candidate budget boundary is wrong"); }
        }
        for (unsigned count : {32U, 33U}) {
            std::string declarations;
            for (unsigned index = 0; index < count; ++index) {
                if (index != 0) { declarations += ','; }
                declarations += "{\"id\":\"setting." + std::to_string(index) +
                    "\",\"root\":\"game\",\"paths\":[\"prefs.ini\"],\"section\":\"HUD\",\"key\":\"Key" + std::to_string(index) + "\"}";
            }
            Build(root, ",\"persistentIniSettings\":[" + declarations + "]");
            if (Load(root).has_value() != (count == 32)) { throw std::runtime_error("Persistent setting budget boundary is wrong"); }
        }
        conflict = *loaded;
        conflict.Packs[0].Build.PersistentIniSettings[0].Root = "game";
        conflict.Packs[0].Build.MissingPaths.push_back("Example/Game.ini");
        if (helen::ActivePackSetBuilder().TryBuild(conflict, active, failure)) {
            throw std::runtime_error("Persistent candidate collided with an active missing-file declaration");
        }
    }
    /** @brief Replaces one explicit fixture token, rejecting a broken test rather than silently returning an unchanged case. */
    static std::string Replace(std::string text, const std::string& before, const std::string& after) {
        const std::size_t position = text.find(before);
        if (position == std::string::npos) { throw std::runtime_error("Missing descriptor fixture token"); }
        text.replace(position, before.size(), after);
        return text;
    }
    /** @brief Exercises exact layout loading and cross-pack equivalence through actual manifests, not generated expectations. */
    static void ExternalInterface(const std::filesystem::path& root) {
        const std::string descriptor = R"({"id":"menu.numeric","kind":"x86-vtable","arguments":{"recordSize":16,"tagOffset":0,"tagWidth":4,"numberOffset":8,"numberTag":3,"undefinedTag":0},"result":{"recordSize":16,"tagOffset":0,"tagWidth":1,"numberOffset":4,"numberTag":3,"undefinedTag":0},"resultOffset":2524,"originalMethodIndex":1})";
        Build(root, ",\"externalInterface\":" + descriptor);
        const auto loaded = Load(root);
        if (!loaded || !loaded->Packs[0].Build.ExternalInterface) { throw std::runtime_error("Pack lost numeric interface layout"); }
        const auto& bridge = *loaded->Packs[0].Build.ExternalInterface;
        if (bridge.Id != "menu.numeric" || bridge.ResultOffset != 2524 || bridge.OriginalMethodIndex != 1 ||
            bridge.Arguments.RecordSize != 16 || bridge.Arguments.TagOffset != 0 || bridge.Arguments.TagWidth != 4 ||
            bridge.Arguments.NumberOffset != 8 || bridge.Arguments.NumberTag != 3 || bridge.Arguments.UndefinedTag != 0 ||
            bridge.Result.RecordSize != 16 || bridge.Result.TagOffset != 0 || bridge.Result.TagWidth != 1 ||
            bridge.Result.NumberOffset != 4 || bridge.Result.NumberTag != 3 || bridge.Result.UndefinedTag != 0) {
            throw std::runtime_error("Pack numeric interface fields were coerced or discarded");
        }
        helen::ActivePackSet active;
        std::string failure;
        auto packs = *loaded;
        packs.Packs.push_back(loaded->Packs[0]);
        packs.Packs[1].Pack.Id = "other";
        if (!helen::ActivePackSetBuilder().TryBuild(packs, active, failure) || !active.ExternalInterface) {
            throw std::runtime_error("Identical shared numeric interface descriptions were rejected");
        }
        for (const std::string changed : {
            Replace(descriptor, "menu.numeric", "menu.other"),
            Replace(descriptor, "2524", "2525"), Replace(descriptor, "Index\":1", "Index\":2"),
            Replace(descriptor, "Size\":16", "Size\":24"), Replace(descriptor, "tagOffset\":0", "tagOffset\":1"),
            Replace(descriptor, "Width\":4", "Width\":2"), Replace(descriptor, "numberOffset\":8", "numberOffset\":7"),
            Replace(descriptor, "numberTag\":3", "numberTag\":4"), Replace(descriptor, "undefinedTag\":0", "undefinedTag\":1"),
            Replace(descriptor, "result\":{\"recordSize\":16", "result\":{\"recordSize\":24"),
            Replace(descriptor, "result\":{\"recordSize\":16,\"tagOffset\":0", "result\":{\"recordSize\":16,\"tagOffset\":1"),
            Replace(descriptor, "Width\":1", "Width\":2"), Replace(descriptor, "numberOffset\":4", "numberOffset\":5"),
            Replace(descriptor, "numberOffset\":4,\"numberTag\":3", "numberOffset\":4,\"numberTag\":4"),
            Replace(descriptor, "undefinedTag\":0},\"resultOffset", "undefinedTag\":1},\"resultOffset")}) {
            Build(root, ",\"externalInterface\":" + changed);
            const auto other = Load(root);
            if (!other) { throw std::runtime_error("Valid alternate numeric interface was rejected"); }
            packs.Packs[1].Build.ExternalInterface = other->Packs[0].Build.ExternalInterface;
            const auto previous = active.ExternalInterface;
            if (helen::ActivePackSetBuilder().TryBuild(packs, active, failure) || failure.find("external interface") == std::string::npos ||
                active.ExternalInterface != previous || active.LoadedPacks.size() != 2) {
                throw std::runtime_error("Conflicting interface accepted or failed merge changed published state");
            }
        }
        for (const std::string invalid : {std::string("null"), std::string("{}"), std::string("[]"),
            Replace(descriptor, "x86-vtable", "arbitrary-export"), Replace(descriptor, "menu.numeric", "../escape"),
            Replace(descriptor, "menu.numeric", ""), Replace(descriptor, "menu.numeric", std::string(129, 'a')),
            Replace(descriptor, "2524", "65536"), Replace(descriptor, "2524", "-1"), Replace(descriptor, "2524", "1.5"),
            Replace(descriptor, "2524", "\"2524\""), Replace(descriptor, "2524", "null"), Replace(descriptor, "2524", "true"),
            Replace(descriptor, "Index\":1", "Index\":64"), Replace(descriptor, "Width\":4", "Width\":3"),
            Replace(descriptor, "numberOffset\":8", "numberOffset\":2"), Replace(descriptor, "Size\":16", "Size\":257"),
            Replace(descriptor, "numberTag\":3", "numberTag\":4294967296"),
            Replace(descriptor, "undefinedTag\":0", "undefinedTag\":3"),
            Replace(descriptor, "numberOffset\":4,\"numberTag\":3", "numberOffset\":4,\"numberTag\":256"),
            Replace(descriptor, "\"kind\"", "\"unknown\""), Replace(descriptor, "\"recordSize\"", "\"unknown\""),
            Replace(descriptor, "\"resultOffset\"", "\"extra\":0,\"resultOffset\"")}) {
            Build(root, ",\"externalInterface\":" + invalid);
            if (Load(root)) { throw std::runtime_error("Unsafe numeric interface descriptor accepted: " + invalid); }
        }
        for (const std::string boundary : {
            Replace(Replace(descriptor, "2524", "65535"), "Index\":1", "Index\":63"),
            Replace(Replace(descriptor, "2524", "0"), "Index\":1", "Index\":0"),
            Replace(Replace(descriptor, "Size\":16", "Size\":256"), "numberTag\":3", "numberTag\":4294967295")}) {
            Build(root, ",\"externalInterface\":" + boundary);
            if (!Load(root)) { throw std::runtime_error("Valid numeric descriptor boundary rejected"); }
        }
        Build(root, "");
        const auto absent = Load(root);
        if (!absent || absent->Packs[0].Build.ExternalInterface) { throw std::runtime_error("Absent interface gained default authority"); }
    }
    /** @brief Requires identical explicitly shared hook declarations to produce one installed recipe across pack roots. */
    static void SharedHooks(const std::filesystem::path& root) {
        Build(root, "");
        const std::string hook = R"({"hooks":[{"id":"menu.shared","shared":true,"module":"fixture.exe","rva":16,"expectedBytes":"9090909090","action":"inline-jump-to-pack-blob","overwriteLength":5,"resumeOffsetFromTarget":5,"blob":{"assetPath":"blob.bin","entryOffset":0,"relocations":[]}}]})";
        Write(root / "startup-fixture/builds/test/hooks.json", hook);
        Write(root / "startup-fixture/builds/test/blob.bin", std::string(10, '\x90'));
        const auto loaded = Load(root);
        if (!loaded) { throw std::runtime_error("Valid shared hook manifest was rejected"); }
        auto packs = *loaded;
        packs.Packs.push_back(loaded->Packs[0]);
        packs.Packs[1].Pack.Id = "other";
        packs.Packs[1].PackDirectory = root / "other-pack";
        packs.Packs[1].BuildDirectory = root / "other-pack/builds/test";
        std::filesystem::create_directories(packs.Packs[1].BuildDirectory);
        packs.Packs[1].Build.Hooks[0].Blob.AssetPath = "alternate.bin";
        Write(packs.Packs[1].BuildDirectory / "alternate.bin", std::string(10, '\x90'));
        helen::ActivePackSet active;
        std::string failure;
        if (!helen::ActivePackSetBuilder().TryBuild(packs, active, failure) || active.Hooks.size() != 1) {
            throw std::runtime_error("Identical explicitly shared hooks did not merge: " + failure);
        }
        if (!active.Hooks[0].SharedBlob || *active.Hooks[0].SharedBlob != std::vector<std::uint8_t>(10, 0x90)) {
            throw std::runtime_error("Shared hook merge lost admitted asset bytes");
        }
        const auto original = packs.Packs[1].Build.Hooks[0];
        for (unsigned field = 0; field < 11; ++field) {
            auto& changed = packs.Packs[1].Build.Hooks[0];
            changed = original;
            switch (field) {
            case 0: changed.Shared = false; break;
            case 1: changed.ModuleName = "other.exe"; break;
            case 2: changed.SectionName = ".data"; break;
            case 3: changed.RelativeVirtualAddress = 17; break;
            case 4: changed.Pattern = "90 90"; break;
            case 5: changed.ExpectedBytes = "90909090CC"; break;
            case 6: changed.Action = "nop-range"; break;
            case 7: changed.OverwriteLength = 6; break;
            case 8: changed.ResumeOffsetFromTarget = 6; break;
            case 9: changed.Blob.EntryOffset = 1; break;
            case 10: changed.Blob.Relocations.emplace_back(); break;
            }
            const auto snapshot = active.Hooks[0].SharedBlob;
            if (helen::ActivePackSetBuilder().TryBuild(packs, active, failure) || active.Hooks.size() != 1 || active.Hooks[0].SharedBlob != snapshot) {
                throw std::runtime_error("Conflicting shared hook metadata was accepted or changed the published set");
            }
        }
        packs.Packs[1].Build.Hooks[0] = original;
        helen::HookBlobRelocationDefinition relocation;
        relocation.Offset = 1;
        relocation.Encoding = "rel32";
        relocation.Source.Kind = "module-export";
        relocation.Source.ModuleName = "kernel32.dll";
        relocation.Source.ExportName = "Sleep";
        packs.Packs[0].Build.Hooks[0].Blob.Relocations = {relocation};
        packs.Packs[1].Build.Hooks[0].Blob.Relocations = {relocation};
        if (!helen::ActivePackSetBuilder().TryBuild(packs, active, failure)) { throw std::runtime_error("Identical shared relocations were rejected"); }
        for (unsigned field = 0; field < 7; ++field) {
            auto& changed = packs.Packs[1].Build.Hooks[0].Blob.Relocations[0];
            changed = relocation;
            switch (field) {
            case 0: changed.Offset = 2; break;
            case 1: changed.Encoding = "abs32"; break;
            case 2: changed.Source.Kind = "hook-resume"; break;
            case 3: changed.Source.Slot = "foreign.slot"; break;
            case 4: changed.Source.ModuleName = "other.dll"; break;
            case 5: changed.Source.ExportName = "Other"; break;
            case 6: changed.Source.BlobOffset = 0; break;
            }
            if (helen::ActivePackSetBuilder().TryBuild(packs, active, failure)) { throw std::runtime_error("Different shared relocation authority was conflated"); }
        }
        packs.Packs[0].Build.Hooks[0].Blob.Relocations.clear();
        packs.Packs[1].Build.Hooks[0] = original;
        for (const std::string flag : {"null", "1", "\"true\""}) {
            Write(root / "startup-fixture/builds/test/hooks.json", Replace(hook, "\"shared\":true", "\"shared\":" + flag));
            if (Load(root)) { throw std::runtime_error("Malformed shared hook opt-in was silently accepted"); }
        }
        Write(root / "startup-fixture/builds/test/hooks.json", hook);
        Write(packs.Packs[1].BuildDirectory / "alternate.bin", std::string(10, '\xCC'));
        if (helen::ActivePackSetBuilder().TryBuild(packs, active, failure)) { throw std::runtime_error("Different shared blob bytes were accepted"); }
        packs.Packs.resize(1);
        for (const std::size_t size : {std::size_t{0}, std::size_t{1}, std::size_t{1048576}, std::size_t{1048577}}) {
            Write(root / "startup-fixture/builds/test/blob.bin", std::string(size, '\x90'));
            const bool accepted = helen::ActivePackSetBuilder().TryBuild(packs, active, failure);
            if (accepted != (size > 0 && size <= 1048576)) { throw std::runtime_error("Shared blob size bound was not enforced"); }
        }
        packs.Packs[0].Build.Hooks[0].Blob.AssetPath = "missing.bin";
        if (helen::ActivePackSetBuilder().TryBuild(packs, active, failure)) { throw std::runtime_error("Missing shared blob was silently admitted"); }
        Write(root / "startup-fixture/builds/test/hooks.json", Replace(hook, "\"relocations\":[]",
            R"("relocations":[{"offset":1,"encoding":"abs32","source":{"kind":"module-export","module":"HelenGameHook.dll","export":"HelenMenuDispatch"}}])"));
        if (Load(root)) { throw std::runtime_error("Menu export hook was accepted without a live-interface dependency"); }
        const std::string menuHook = Replace(Replace(hook, "\"shared\":true", "\"shared\":true,\"requiresLiveInterface\":\"menu.numeric\""),
            "\"relocations\":[]", R"("relocations":[{"offset":1,"encoding":"abs32","source":{"kind":"module-export","module":"HelenGameHook.dll","export":"HelenMenuDispatch"}}])");
        for (const std::string invalid : {"null", "1", "\"\"", "\"../escape\"", "\"Menu.numeric\""}) {
            Write(root / "startup-fixture/builds/test/hooks.json", Replace(menuHook, "\"requiresLiveInterface\":\"menu.numeric\"", "\"requiresLiveInterface\":" + invalid));
            if (Load(root)) { throw std::runtime_error("Malformed live hook dependency was accepted"); }
        }
        Write(root / "startup-fixture/builds/test/hooks.json", menuHook);
        Write(root / "startup-fixture/builds/test/blob.bin", std::string(10, '\x90'));
        Build(root, R"(,"liveScripts":["hud.live"],"externalInterface":{"id":"menu.numeric","kind":"x86-vtable","arguments":{"recordSize":16,"tagOffset":0,"tagWidth":4,"numberOffset":8,"numberTag":3,"undefinedTag":0},"result":{"recordSize":16,"tagOffset":0,"tagWidth":1,"numberOffset":4,"numberTag":3,"undefinedTag":0},"resultOffset":32,"originalMethodIndex":1})");
        const auto approved = Load(root);
        if (!approved || !helen::ActivePackSetBuilder().TryBuild(*approved, active, failure)) {
            throw std::runtime_error("Matching live hook metadata dependency was rejected");
        }
        for (unsigned invalid = 0; invalid < 4; ++invalid) {
            auto changed = *approved;
            if (invalid == 0) { changed.Packs[0].Build.ExternalInterface.reset(); }
            else if (invalid == 1) { changed.Packs[0].Build.LiveScriptIds.clear(); }
            else if (invalid == 2) { changed.Packs[0].Build.Hooks[0].RequiredLiveInterface = "other.numeric"; }
            else { changed.Packs[0].Build.Hooks[0].RequiredLiveInterface.reset(); }
            if (helen::ActivePackSetBuilder().TryBuild(changed, active, failure)) { throw std::runtime_error("Programmatic hook bypassed live interface dependency admission"); }
        }
    }
    /** @brief Verifies positive opt-in, legacy compatibility, malformed fields and duplicate cross-pack authority requests. */
    static void Run(const std::filesystem::path& root) {
        std::filesystem::create_directories(root / "startup-fixture/builds/test");
        Write(root / "startup-fixture/pack.json", "{\"schemaVersion\":1,\"id\":\"startup-fixture\",\"name\":\"Startup fixture\",\"targets\":[{\"executables\":[\"fixture.exe\"]}],\"builds\":[\"test\"]}");
        Write(root / "startup-fixture/builds/test/hooks.json", "{\"hooks\":[]}");
        Build(root, ",\"startupScripts\":[\"ui.scale\"]");
        const auto loaded = Load(root);
        if (!loaded || loaded->Packs.size() != 1 || loaded->Packs[0].Build.StartupScriptIds != std::vector<std::string>{"ui.scale"}) {
            throw std::runtime_error("Actual pack loader discarded the startup script declaration");
        }
        helen::ActivePackSet active;
        std::string failure;
        if (!helen::ActivePackSetBuilder().TryBuild(*loaded, active, failure) || active.StartupScriptIds != std::vector<std::string>{"ui.scale"} || active.LoadedPacks[0].Pack.Id != "startup-fixture") {
            throw std::runtime_error("Active pack merge discarded script order or ownership");
        }
        helen::LoadedBuildPackSet conflict = *loaded;
        conflict.Packs.push_back(loaded->Packs[0]);
        conflict.Packs[1].Pack.Id = "another-pack";
        if (helen::ActivePackSetBuilder().TryBuild(conflict, active, failure) || failure.find("startup script") == std::string::npos) {
            throw std::runtime_error("Duplicate startup profile across packs was not rejected explicitly");
        }
        for (const std::string field : {",\"startupScripts\":null", ",\"startupScripts\":1", ",\"startupScripts\":[1]", ",\"startupScripts\":[\"\"]", ",\"startupScripts\":[\"../escape\"]", ",\"startupScripts\":[\"same\",\"same\"]"}) {
            Build(root, field);
            if (Load(root)) { throw std::runtime_error("Malformed startup script declaration was accepted"); }
        }
        Build(root, "");
        const auto legacy = Load(root);
        if (!legacy || !legacy->Packs[0].Build.StartupScriptIds.empty()) { throw std::runtime_error("Non-script pack compatibility changed"); }
        Live(root);
        PersistentSettings(root);
        Build(root, R"(,"externalInterface":{"kind":"arbitrary-export"})");
        if (Load(root)) { throw std::runtime_error("Unsupported external interface descriptor was silently accepted"); }
        ExternalInterface(root);
        SharedHooks(root);
    }
};
}
/** @brief Runs isolated manifest tests without launching workers or a game. */
int wmain(int count, wchar_t** arguments) {
    SetErrorMode(0x8003);
    try {
        if (count != 2 && count != 3) { throw std::invalid_argument("Require a fresh fixture directory and optional staged Batman packs directory"); }
        StartupScriptPackTests::Run(arguments[1]);
        if (count == 3) { StartupScriptPackTests::RunBatman(arguments[2]); }
        std::puts("{\"suite\":\"StartupScriptPack\",\"outcome\":\"Pass\"}");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "STARTUP_PACK_FAILURE: %s\n", error.what());
        return 1;
    }
}
