#include "LiveScriptProfile.h"
#include "LiveProfileReader.h"
#include <HelenHook/JsonParser.h>
#include <stdexcept>
namespace helen::script {
LiveScriptProfile LiveScriptProfile::Parse(std::string_view json) {
    if (json.empty() || json.size() > 65536) { throw std::invalid_argument("Live profile exceeds its document budget"); }
    const auto value = JsonParser::Parse(json);
    if (!value) { throw std::invalid_argument("Live profile is not valid bounded JSON"); }
    LiveProfileReader::Object(*value, value->FindMember("menu") ? 10 : 9);
    if (LiveProfileReader::Integer(*value, "schemaVersion", 1, 1) != 1) { throw std::invalid_argument("Unsupported live profile schema"); }
    return LiveScriptProfile(*value);
}
LiveScriptProfile::LiveScriptProfile(const JsonValue& value)
    : Id(LiveProfileReader::Identifier(value, "id")), PackId(LiveProfileReader::Identifier(value, "packId")),
      BuildId(LiveProfileReader::Identifier(value, "buildId")), Source(LiveProfileReader::Text(value, "source")),
      Worker(LiveProfileReader::Text(value, "worker")), WorkerSha256(LiveProfileReader::Text(value, "workerSha256")),
      ContainerName(LiveProfileReader::Text(value, "containerName")), Events(ReadEvents(value)),
      Menu(value.FindMember("menu") ? std::optional<LiveMenuProfile>(std::in_place, *value.FindMember("menu"), Events) : std::nullopt) {
    if (Id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Live profile ID must match the lower-case request namespace");
    }
    LiveProfileReader::RelativePath(Source);
    LiveProfileReader::RelativePath(Worker);
    if (!Source.ends_with(".js")) { throw std::invalid_argument("Live profile requires JavaScript and executable assets"); }
    if (WorkerSha256.size() != 64 || WorkerSha256.find_first_not_of("0123456789ABCDEF") != std::string::npos) {
        throw std::invalid_argument("Live worker approval requires uppercase SHA-256");
    }
#ifdef HELEN_PROTON_WORKER
    if (Worker != "script-runtime/HelenLiveWorker" || ContainerName != "HelenHook.Proton.Bubblewrap") {
        throw std::invalid_argument("Proton requires a dedicated isolated Linux worker profile");
    }
#else
    if (!Worker.ends_with(".exe")) { throw std::invalid_argument("Live profile requires a Windows executable"); }
    constexpr std::string_view prefix = "HelenHook.Script.";
    if (!ContainerName.starts_with(prefix) || ContainerName.size() != prefix.size() + 32 ||
        ContainerName.find_first_not_of("0123456789abcdef", prefix.size()) != std::string::npos) {
        throw std::invalid_argument("Live worker requires an installed HelenHook container identity");
    }
#endif
}
std::vector<LiveEventProfile> LiveScriptProfile::ReadEvents(const JsonValue& value) {
    std::vector<LiveEventProfile> events;
    for (const JsonValue& entry : LiveProfileReader::Array(value, "events", 32)) {
        const LiveEventProfile event(entry);
        for (const LiveEventProfile& previous : events) {
            if (event.Name == previous.Name || event.Contract.Id() == previous.Contract.Id()) {
                throw std::invalid_argument("Live profile has duplicate event identity or callback name");
            }
        }
        events.push_back(event);
    }
    if (events.empty()) { throw std::invalid_argument("Live profile requires native event approvals"); }
    return events;
}
}
