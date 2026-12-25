#include "LiveScriptProfile.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <array>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Exercises parsed authority by using its native contracts and literal grant results, not by inspecting source text. */
class LiveScriptProfileTests final {
public:
    /** @brief Parses a bounded external candidate through the same strict native approval parser; never installs or authorizes it. */
    static void ValidateCandidate(const char* path) {
        std::ifstream input(path, std::ios::binary | std::ios::ate);
        if (!input) { throw std::invalid_argument("Candidate live profile cannot be opened"); }
        const std::streamoff size = input.tellg();
        if (size <= 0 || size > 65536) { throw std::invalid_argument("Candidate live profile exceeds its document budget"); }
        std::string json(static_cast<std::size_t>(size), '\0');
        input.seekg(0);
        if (!input.read(json.data(), static_cast<std::streamsize>(size))) {
            throw std::runtime_error("Candidate live profile could not be read completely");
        }
        const helen::script::LiveScriptProfile profile = helen::script::LiveScriptProfile::Parse(json);
        std::cout << "LIVE_PROFILE_CANDIDATE_PARSE_PASS " << profile.Id << '\n';
    }
    /** @brief Supplies an initialization-only scalar event whose numeric input comes from an independently named persistent setting. */
    static std::string InitializationEvent() {
        return R"({"id":24,"name":"font.initialize","inputs":[{"minimum":0,"maximum":1,"integerOnly":true},{"minimum":0,"maximum":10,"integerOnly":true}],
"outputs":[{"minimum":1,"maximum":8,"integerOnly":false}],"target":{"kind":"scalar","slot":"hud.scale","minimum":1,"maximum":8},
"initialize":{"kind":"persistent-ini","setting":"hud.font"}})";
    }
    /** @brief Rejects malformed startup-input authority without widening ordinary live event permissions. */
    static void InitializationApproval() {
        const auto json = helen::JsonParser::Parse(InitializationEvent());
        if (!json) { throw std::runtime_error("Initialization fixture JSON invalid"); }
        const helen::script::LiveEventProfile event(*json);
        if (!event.Initialization || event.Initialization->Setting != "hud.font") {
            throw std::runtime_error("Initialization input ownership was discarded");
        }
        event.Contract.ValidateInputs(std::array<double, 2>{0, 0});
        event.Contract.ValidateInputs(std::array<double, 2>{1, 7});
        const std::array<std::string, 5> replacements{
            "null", "{}", R"({"kind":"file","setting":"hud.font"})",
            R"({"kind":"persistent-ini","setting":"../file"})",
            R"({"kind":"persistent-ini","setting":"hud.font","path":"font.ini"})"};
        for (const std::string& replacement : replacements) {
            std::string text = InitializationEvent();
            const std::size_t start = text.find("\"initialize\":") + 13;
            text.replace(start, text.size() - start - 1, replacement);
            bool rejected = false;
            try {
                const auto changed = helen::JsonParser::Parse(text);
                if (!changed) { throw std::runtime_error("Initialization mutation produced invalid JSON"); }
                (void)helen::script::LiveEventProfile(*changed);
            } catch (const std::invalid_argument&) { rejected = true; }
            if (!rejected) { throw std::runtime_error("Invalid initialization authority accepted"); }
        }
        std::string wrongArity = InitializationEvent();
        const std::string secondInput = ",{\"minimum\":0,\"maximum\":10,\"integerOnly\":true}";
        wrongArity.erase(wrongArity.find(secondInput), secondInput.size());
        std::string writer = PersistentEvent();
        writer.pop_back();
        writer += R"(,"initialize":{"kind":"persistent-ini","setting":"hud.font"}})";
        for (const std::string& text : {wrongArity, writer}) {
            const auto changed = helen::JsonParser::Parse(text);
            if (!changed) { throw std::runtime_error("Initialization shape fixture JSON invalid"); }
            bool rejected = false;
            try { (void)helen::script::LiveEventProfile(*changed); }
            catch (const std::invalid_argument&) { rejected = true; }
            if (!rejected) { throw std::runtime_error("Initialization accepted a write target or wrong input arity"); }
        }
    }
    /** @brief Defines one independently installed bounded persistent-setting/scalar approval without any worker-selected file path. */
    static std::string PersistentEvent() {
        return R"({"id":23,"name":"subtitle.change","inputs":[{"minimum":0,"maximum":5,"integerOnly":true}],
"outputs":[{"minimum":5,"maximum":10,"integerOnly":true},{"minimum":1,"maximum":8,"integerOnly":false}],
"target":{"kind":"persistent-ini-scalar","setting":"subtitle.font","slot":"subtitle.scale","minimum":5,"maximum":10,"scalarMinimum":1,"scalarMaximum":8}})";
    }
    /** @brief Requires substituted or widened persistent approvals to fail without binding a native resource. */
    static void RejectPersistent(std::string_view from, std::string_view to) {
        std::string text = PersistentEvent();
        const auto position = text.rfind(from);
        if (position == std::string::npos) { throw std::runtime_error("Persistent approval mutation token missing"); }
        text.replace(position, from.size(), to);
        bool rejected = false;
        try {
            const auto json = helen::JsonParser::Parse(text);
            if (!json) { throw std::invalid_argument("Invalid JSON"); }
            (void)helen::script::LiveEventProfile(*json);
        } catch (const std::exception&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Invalid persistent approval accepted"); }
    }
    /** @brief Checks exact persistent schema, numeric conversion boundaries and the two-output protocol shape. */
    static void PersistentApproval() {
        using namespace helen::script;
        const auto json = helen::JsonParser::Parse(PersistentEvent());
        if (!json) { throw std::runtime_error("Persistent fixture JSON invalid"); }
        const LiveEventProfile event(*json);
        const auto& grant = std::get<LivePersistentScalarGrant>(event.Target);
        if (grant.Setting != "subtitle.font" || grant.Slot != "subtitle.scale" || grant.Minimum != 5 || grant.Maximum != 10 ||
            grant.ScalarMinimum != 1 || grant.ScalarMaximum != 8) { throw std::runtime_error("Persistent approval lost native bounds or ownership identifiers"); }
        std::string document = Document();
        const auto events = document.find("\"events\":[");
        if (events == std::string::npos) { throw std::runtime_error("Profile fixture lacks events"); }
        document.resize(events);
        const auto profile = LiveScriptProfile::Parse(document + "\"events\":[" + PersistentEvent() + "]}");
        if (profile.Events.size() != 1 || !std::holds_alternative<LivePersistentScalarGrant>(profile.Events[0].Target)) {
            throw std::runtime_error("Full profile parser lost persistent grant");
        }
        RejectPersistent("\"setting\":\"subtitle.font\"", "\"path\":\"settings.ini\"");
        RejectPersistent("\"setting\":\"subtitle.font\"", "\"setting\":\"../outside\"");
        RejectPersistent("\"slot\":\"subtitle.scale\"", "\"slot\":\"\"");
        RejectPersistent("\"minimum\":5,\"maximum\":10", "\"minimum\":5.5,\"maximum\":10");
        RejectPersistent("\"minimum\":5,\"maximum\":10", "\"minimum\":11,\"maximum\":10");
        RejectPersistent("\"minimum\":5,\"maximum\":10", "\"minimum\":-2147483649,\"maximum\":10");
        RejectPersistent("\"minimum\":5,\"maximum\":10", "\"minimum\":5,\"maximum\":2147483648");
        RejectPersistent("\"scalarMinimum\":1", "\"scalarMinimum\":\"1\"");
        RejectPersistent("\"scalarMaximum\":8", "\"scalarMaximum\":1e100");
        RejectPersistent("\"scalarMinimum\":1", "\"scalarMinimum\":9");
        RejectPersistent("\"scalarMaximum\":8", "\"scalarMaximum\":8,\"path\":\"outside.ini\"");
        RejectPersistent(",{\"minimum\":1,\"maximum\":8,\"integerOnly\":false}", "");
    }
    /** @brief Builds a neutral two-operation approval independent of a game or installed profile. */
    static std::string Document() {
        return R"({"schemaVersion":1,"id":"hud.live","packId":"neutral-pack","buildId":"retail",
"source":"scripts/handler.js","worker":"script-runtime/worker.exe","workerSha256":")" + std::string(64, 'A') + R"(",
"containerName":"HelenHook.Script.0123456789abcdef0123456789abcdef","events":[
{"id":9,"name":"hud.change","inputs":[{"minimum":0,"maximum":5,"integerOnly":true}],
"outputs":[{"minimum":1,"maximum":8,"integerOnly":false}],"target":{"kind":"scalar","slot":"hud.scale","minimum":1,"maximum":8}},
{"id":17,"name":"visual.change","inputs":[{"minimum":0,"maximum":1,"integerOnly":true}],
"outputs":[{"minimum":0,"maximum":1,"integerOnly":true},{"minimum":0,"maximum":1,"integerOnly":true}],
"target":{"kind":"session-ini","route":"preferences","allowedMask":1,"fields":[{"section":"Visual","key":"Enabled","minimum":0,"maximum":1,"format":"boolean"}]}}
]})";
    }
    /** @brief Mutates exactly one known input token and fails if the fixture mutation itself is ineffective. */
    static std::string Change(std::string_view from, std::string_view to) {
        std::string value = Document();
        const std::size_t position = value.find(from);
        if (position == std::string::npos) { throw std::runtime_error("Fixture mutation token missing"); }
        value.replace(position, from.size(), to);
        return value;
    }
    /** @brief Builds independently numbered events to exercise the real count bound without duplicate-identity rejection masking it. */
    static std::string EventSet(unsigned count) {
        std::string value = Document();
        const std::size_t start = value.find("\"events\":[");
        if (start == std::string::npos) { throw std::runtime_error("Fixture event member missing"); }
        value.resize(start);
        value += "\"events\":[";
        for (unsigned index = 1; index <= count; ++index) {
            if (index != 1) { value += ','; }
            value += "{\"id\":" + std::to_string(index) + ",\"name\":\"event-" + std::to_string(index) +
                "\",\"inputs\":[],\"outputs\":[{\"minimum\":1,\"maximum\":8,\"integerOnly\":false}],"
                "\"target\":{\"kind\":\"scalar\",\"slot\":\"hud.scale\",\"minimum\":1,\"maximum\":8}}";
        }
        return value + "]}";
    }
    /** @brief Requires invalid approval to be refused before any worker or resource can be bound. */
    static void Reject(const std::string& value) {
        bool rejected = false;
        try { (void)helen::script::LiveScriptProfile::Parse(value); }
        catch (const std::exception&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Invalid synthetic live profile accepted: " + value); }
    }
    /** @brief Adds explicit menu authority to a complete neutral native approval without altering event grants. */
    static std::string WithMenu(const std::string& menu) {
        std::string document = Document();
        document.pop_back();
        return document + ",\"menu\":" + menu + "}";
    }
    /** @brief Verifies exact callback authority, independent read targets, bounded names and refusal to expose startup-only events. */
    static void MenuApproval() {
        using namespace helen::script;
        const std::string read = R"({"name":"Helen_Read","kind":"read-scalar","target":"hud.scale"})";
        const std::string submit = R"({"name":"Helen_Change","kind":"submit","target":"hud.change"})";
        for (const std::string kind : {"capture-owner-catalog","read-owner-catalog"}) {
            const auto catalogJson=helen::JsonParser::Parse("{\"name\":\"Helen_Modes\",\"kind\":\""+kind+"\",\"target\":\"graphics.apply\",\"field\":0}");
            const LiveMenuBinding catalog(*catalogJson);
            if (catalog.Target!="graphics.apply" || catalog.Field!=0u) { throw std::runtime_error("Catalog authority was not retained"); }
            for (const std::string field : {"-1","64","1.5","null"}) {
                const auto invalid=helen::JsonParser::Parse("{\"name\":\"Helen_Modes\",\"kind\":\""+kind+"\",\"target\":\"graphics.apply\",\"field\":"+field+"}");
                bool rejected=false;
                try { const LiveMenuBinding ignored(*invalid); } catch (const std::invalid_argument&) { rejected=true; }
                if (!rejected) { throw std::runtime_error("Invalid catalog identity accepted"); }
            }
            Reject(WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":[{\"name\":\"Helen_Modes\",\"kind\":\""+kind+"\",\"target\":\"graphics.apply\",\"field\":0}]}"));
        }
        const auto ownerReadJson=helen::JsonParser::Parse(R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply","field":12})");
        const LiveMenuBinding ownerRead(*ownerReadJson);
        if (ownerRead.Kind!=LiveMenuBinding::Operation::ReadOwnerState || ownerRead.Target!="graphics.apply" || ownerRead.Field!=12u) {
            throw std::runtime_error("Owner menu field authority was not preserved");
        }
        const auto lifetime = LiveScriptProfile::Parse(WithMenu(R"({"interface":"menu.numeric","bindings":[{"name":"Helen_Status","kind":"status"},{"name":"Helen_Close","kind":"cancel"}]})"));
        if (!lifetime.Menu || lifetime.Menu->Bindings.size() != 2 ||
            lifetime.Menu->Bindings[0].Kind != LiveMenuBinding::Operation::Status || lifetime.Menu->Bindings[0].Target ||
            lifetime.Menu->Bindings[1].Kind != LiveMenuBinding::Operation::Cancel || lifetime.Menu->Bindings[1].Target) {
            throw std::runtime_error("Menu lifetime approval was not retained");
        }
        for (const std::string binding : {
            R"({"name":"Helen_Status","kind":"status","target":"hud.change"})",
            R"({"name":"Helen_Close","kind":"cancel","target":null})",
            R"({"name":"Helen_Read","kind":"read-scalar"})",
            R"({"name":"Helen_Change","kind":"submit"})"}) {
            Reject(WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":[" + binding + "]}"));
        }
        for (const std::string binding : {
            R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply"})",
            R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply","field":64})",
            R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply","field":-1})",
            R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply","field":1.5})",
            R"({"name":"Helen_Width","kind":"read-owner-state","target":"graphics.apply","field":12})"}) {
            Reject(WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":["+binding+"]}"));
        }
        const auto profile = LiveScriptProfile::Parse(WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":[" + read + "," + submit + "]}"));
        if (!profile.Menu || profile.Menu->InterfaceId != "menu.numeric" || profile.Menu->Bindings.size() != 2 ||
            profile.Menu->Bindings[0].Name != "Helen_Read" || profile.Menu->Bindings[0].Kind != LiveMenuBinding::Operation::ReadScalar ||
            profile.Menu->Bindings[0].Target != "hud.scale" || profile.Menu->Bindings[1].Kind != LiveMenuBinding::Operation::Submit ||
            profile.Menu->Bindings[1].Target != "hud.change" || LiveScriptProfile::Parse(Document()).Menu) {
            throw std::runtime_error("Menu approval changed callback ownership or invented default authority");
        }
        for (const std::string& invalid : {std::string("null"), std::string("{}"), std::string("[]"),
            std::string(R"({"interface":"menu.numeric","bindings":[]})"),
            std::string(R"({"interface":"../escape","bindings":[)") + read + "]}",
            std::string(R"({"interface":"Menu.numeric","bindings":[)") + read + "]}",
            std::string(R"({"interface":"menu.numeric","bindings":[)") + read + "," + read + "]}",
            std::string(R"({"interface":"menu.numeric","extra":0,"bindings":[)") + read + "]}"}) {
            Reject(WithMenu(invalid));
        }
        for (const std::string binding : {"null", "{}",
            R"({"name":"Helen_Read","kind":"native-call","target":"hud.scale"})",
            R"({"name":"Helen_Read","kind":"submit","target":"foreign.event"})",
            R"({"name":"../name","kind":"read-scalar","target":"hud.scale"})",
            R"({"name":"Helen_Read","kind":"read-scalar","target":"../slot"})",
            R"({"name":"Helen_Read","kind":"read-scalar","target":"hud.scale","address":1})",
            R"({"name":"Helen_Read","kind":"read-scalar","address":"hud.scale"})"}) {
            Reject(WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":[" + binding + "]}"));
        }
        for (unsigned count : {64U, 65U}) {
            std::string bindings;
            for (unsigned index = 0; index < count; ++index) {
                if (index != 0) { bindings += ','; }
                bindings += "{\"name\":\"Read" + std::to_string(index) + "\",\"kind\":\"read-scalar\",\"target\":\"hud.scale\"}";
            }
            const std::string document = WithMenu("{\"interface\":\"menu.numeric\",\"bindings\":[" + bindings + "]}");
            if (count == 65) { Reject(document); }
            else if (LiveScriptProfile::Parse(document).Menu->Bindings.size() != 64) { throw std::runtime_error("Exact callback budget lost bindings"); }
        }
        std::string initialization = WithMenu(R"({"interface":"menu.numeric","bindings":[{"name":"Helen_Init","kind":"submit","target":"font.initialize"}]})");
        const std::size_t eventBoundary = initialization.find("],\"menu\"");
        if (eventBoundary == std::string::npos) { throw std::runtime_error("Menu initialization fixture boundary missing"); }
        initialization.insert(eventBoundary, "," + InitializationEvent());
        if (!helen::JsonParser::Parse(initialization)) { throw std::runtime_error("Menu initialization fixture is invalid JSON"); }
        Reject(initialization);
    }
    /** @brief Checks retained profile identity, actual input/output enforcement, and independently approved target encodings. */
    static void Run() {
        using namespace helen::script;
        PersistentApproval();
        InitializationApproval();
        MenuApproval();
        const LiveScriptProfile profile = LiveScriptProfile::Parse(Document());
        if (profile.Id != "hud.live" || profile.PackId != "neutral-pack" || profile.BuildId != "retail" ||
            profile.Events.size() != 2 || profile.Events[0].Name != "hud.change" || profile.Events[0].Contract.Id() != 9) {
            throw std::runtime_error("Live approval identity or event ownership changed");
        }
        profile.Events[0].Contract.ValidateInputs(std::array<double, 1>{5});
        profile.Events[0].Contract.ValidateOutputs(std::array<double, 1>{1.5});
        bool rejected = false;
        try { profile.Events[0].Contract.ValidateInputs(std::array<double, 1>{6}); }
        catch (const std::invalid_argument&) { rejected = true; }
        if (!rejected) { throw std::runtime_error("Parsed input constraint did not restrict native admission"); }
        const auto& scalar = std::get<LiveScalarGrant>(profile.Events[0].Target);
        const auto& ini = std::get<LiveIniGrant>(profile.Events[1].Target);
        if (scalar.Slot != "hud.scale" || scalar.Minimum != 1 || scalar.Maximum != 8 || ini.Route != "preferences" ||
            ini.AllowedMask != 1 || ini.Fields.size() != 1 || ini.Fields[0].Encode(1).Value != L"True") {
            throw std::runtime_error("Parsed grant changed resource or numeric encoding");
        }
        Reject("{}");
        const auto maximum = LiveScriptProfile::Parse(EventSet(32));
        if (maximum.Events.size() != 32 || maximum.Events.back().Contract.Id() != 32) {
            throw std::runtime_error("Exact event budget lost native operations");
        }
        Reject(EventSet(0));
        Reject(EventSet(33));
        Reject(std::string(65537, ' '));
        Reject(Change("\"schemaVersion\":1", "\"schemaVersion\":2"));
        Reject(Change("\"schemaVersion\":1", "\"schemaVersion\":1,\"unknown\":0"));
        Reject(Change("\"schemaVersion\":1", "\"schemaVersion\":1,\"schemaVersion\":2"));
        Reject(Change("\"id\":17", "\"id\":9"));
        Reject(Change("visual.change", "hud.change"));
        Reject(Change("\"id\":9", "\"id\":0"));
        Reject(Change("\"id\":9", "\"id\":1.5"));
        Reject(Change("\"integerOnly\":true", "\"integerOnly\":1"));
        Reject(Change("\"maximum\":5", "\"maximum\":-1"));
        Reject(Change("\"kind\":\"scalar\"", "\"kind\":\"native-call\""));
        Reject(Change("\"slot\":\"hud.scale\",\"minimum\":1", "\"slot\":\"hud.scale\",\"minimum\":9"));
        Reject(Change("\"slot\":\"hud.scale\",\"minimum\":1,\"maximum\":8", "\"slot\":\"hud.scale\",\"minimum\":1,\"maximum\":1e300"));
        Reject(Change("\"outputs\":[{\"minimum\":1,\"maximum\":8,\"integerOnly\":false}]", "\"outputs\":[]"));
        Reject(Change("\"inputs\":[{\"minimum\":0,\"maximum\":1,\"integerOnly\":true}]", "\"inputs\":[]"));
        Reject(Change("\"outputs\":[{\"minimum\":0,\"maximum\":1,\"integerOnly\":true},{\"minimum\":0,\"maximum\":1,\"integerOnly\":true}]", "\"outputs\":[]"));
        Reject(Change("\"allowedMask\":1", "\"allowedMask\":2"));
        Reject(Change("\"allowedMask\":1", "\"allowedMask\":0"));
        Reject(Change("\"format\":\"boolean\"", "\"format\":\"raw\""));
        Reject(Change("\"maximum\":1,\"format\":\"boolean\"", "\"maximum\":2,\"format\":\"boolean\""));
        Reject(Change("\"fields\":[{\"section\":\"Visual\",\"key\":\"Enabled\",\"minimum\":0,\"maximum\":1,\"format\":\"boolean\"}]",
            "\"fields\":[{\"section\":\"Visual\",\"key\":\"Enabled\",\"minimum\":0,\"maximum\":1,\"format\":\"boolean\"},"
            "{\"section\":\"visual\",\"key\":\"enabled\",\"minimum\":0,\"maximum\":1,\"format\":\"boolean\"}]"));
        Reject(Change("\"key\":\"Enabled\"", "\"unknownKey\":\"Enabled\""));
        Reject(Change(std::string(64, 'A'), std::string(64, 'G')));
        Reject(Change("HelenHook.Script.", "Arbitrary.Profile."));
        for (const std::string path : {"../outside.js", "/absolute.js", "C:/outside.js", "scripts//handler.js", "scripts/NUL.js", "scripts/x.js:stream"}) {
            Reject(Change("scripts/handler.js", path));
        }
        if (!helen::JsonParser::Parse(std::string(63, '[') + "0" + std::string(63, ']')) ||
            helen::JsonParser::Parse(std::string(64, '[') + "0" + std::string(64, ']')) ||
            helen::JsonParser::Parse(std::string(100, '[') + "0" + std::string(100, ']'))) {
            throw std::runtime_error("Approval parser accepted excessive nesting");
        }
    }
};
}
/** @brief Runs strict host-approval parsing with native dialogs suppressed. */
int main(int argc, char** argv) {
    SetErrorMode(0x8003);
    try {
        if (argc != 1 && argc != 2) { throw std::invalid_argument("Supply zero arguments or one candidate profile path"); }
        LiveScriptProfileTests::Run();
        if (argc == 2) { LiveScriptProfileTests::ValidateCandidate(argv[1]); }
        std::cout << "LIVE_SCRIPT_PROFILE_PASS\n";
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
