#include <HelenHook/StartupScriptProfile.h>
#include <HelenHook/JsonParser.h>
#include <cmath>
#include <limits>
#include <cctype>
#include <stdexcept>

namespace helen {
StartupScriptProfile StartupScriptProfile::Parse(std::string_view json) {
    if (json.empty() || json.size() > 16384) { throw std::invalid_argument("Startup profile exceeds its document budget"); }
    const auto root = JsonParser::Parse(json);
    if (!root || !root->IsObject() || root->AsObject()->size() != 12 || Number(*root, "schemaVersion") != 1.0) {
        throw std::invalid_argument("Startup profile requires the exact version-one schema");
    }
    return StartupScriptProfile(*root);
}

StartupScriptProfile::StartupScriptProfile(const JsonValue& root)
    : Id(String(root, "id")), PackId(String(root, "packId")), BuildId(String(root, "buildId")),
      InputConfigKey(String(root, "inputConfigKey")), RuntimeSlot(String(root, "runtimeSlot")),
      Minimum(Number(root, "minimum")), Maximum(Number(root, "maximum")), Source(String(root, "source")),
      Worker(String(root, "worker")), WorkerSha256(String(root, "workerSha256")), ContainerName(String(root, "containerName")) {
    if (Id.size() > 128 || Id.front() == '.' || Id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-") != std::string::npos) {
        throw std::invalid_argument("Startup profile identifier is invalid");
    }
    if (Minimum > Maximum || Minimum < static_cast<double>(std::numeric_limits<float>::lowest()) ||
        Maximum > static_cast<double>(std::numeric_limits<float>::max())) {
        throw std::invalid_argument("Startup profile requires ordered finite float32 bounds");
    }
    ValidateRelative(Source);
    ValidateRelative(Worker);
    if (!Source.ends_with(".js") || !Worker.ends_with(".exe")) { throw std::invalid_argument("Startup profile requires a JavaScript asset and executable worker"); }
    if (WorkerSha256.size() != 64 || WorkerSha256.find_first_not_of("0123456789ABCDEF") != std::string::npos) {
        throw std::invalid_argument("Startup profile worker approval is not an uppercase SHA-256");
    }
    constexpr std::string_view prefix = "HelenHook.Script.";
    if (!ContainerName.starts_with(prefix) || ContainerName.size() != prefix.size() + 32 ||
        ContainerName.find_first_not_of("0123456789abcdef", prefix.size()) != std::string::npos) {
        throw std::invalid_argument("Startup profile requires an installation-owned HelenHook script container");
    }
}

std::string StartupScriptProfile::String(const JsonValue& root, std::string_view name) {
    const JsonValue* member = root.FindMember(name);
    const std::string* text = member ? member->AsString() : nullptr;
    if (!text || text->empty() || text->size() > 512) { throw std::invalid_argument("Startup profile requires a nonempty bounded string: " + std::string(name)); }
    for (unsigned char character : *text) {
        if (character < 33 || character > 126) { throw std::invalid_argument("Startup profile names and paths require printable non-space ASCII"); }
    }
    return *text;
}

double StartupScriptProfile::Number(const JsonValue& root, std::string_view name) {
    const JsonValue* member = root.FindMember(name);
    if (!member || !member->IsNumber()) { throw std::invalid_argument("Startup profile requires a number: " + std::string(name)); }
    const double value = member->AsNumber().value();
    if (!std::isfinite(value)) { throw std::invalid_argument("Startup profile numbers must be finite"); }
    return value;
}

void StartupScriptProfile::ValidateRelative(std::string_view path) {
    if (path.empty() || path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/") != std::string_view::npos) {
        throw std::invalid_argument("Startup asset path contains unsupported characters");
    }
    std::size_t offset = 0;
    while (offset < path.size()) {
        const std::size_t end = path.find('/', offset);
        const std::string_view component = path.substr(offset, end == std::string_view::npos ? path.size() - offset : end - offset);
        if (component.empty() || component == "." || component == ".." || component.back() == '.') { throw std::invalid_argument("Startup asset path is not normalized"); }
        std::string stem(component.substr(0, component.find('.')));
        for (char& character : stem) { character = static_cast<char>(std::toupper(static_cast<unsigned char>(character))); }
        if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" ||
            (stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) && stem[3] >= '1' && stem[3] <= '9')) {
            throw std::invalid_argument("Startup asset path cannot name a Windows device");
        }
        if (end == std::string_view::npos) { return; }
        offset = end + 1;
    }
    throw std::invalid_argument("Startup asset path cannot end with a separator");
}
}
