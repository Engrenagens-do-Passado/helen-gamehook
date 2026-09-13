#include "StartupScriptRuntime.h"
#include <HelenHook/ActivePackSet.h>
#include <HelenHook/CommandDispatcher.h>
#include <HelenHook/EntryPointBootstrap.h>
#include <HelenHook/Log.h>
#include <HelenHook/RuntimeLayout.h>
#include <HelenHook/StartupScalarCommit.h>
#include <HelenHook/StartupScriptProfile.h>
#include "PinnedWorkerImage.h"
#include "PreparedScalarHost.h"
#include "ScriptSourceEnvelope.h"
#include "NativeHandle.h"
#include <userenv.h>
#include <memory>
#include <set>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace helen {
std::string StartupScriptRuntime::ReadBounded(const std::filesystem::path& path, unsigned long maximum) {
    if (!path.is_absolute() || path != path.lexically_normal() || path.root_name().wstring().size() != 2) {
        throw std::invalid_argument("Startup asset requires a normalized local absolute path");
    }
    std::vector<sandbox::NativeHandle> ancestors;
    std::filesystem::path current = path.root_path();
    std::vector<std::filesystem::path> directories{current};
    for (const std::filesystem::path& part : path.parent_path().relative_path()) {
        current /= part;
        directories.push_back(current);
    }
    for (const std::filesystem::path& directory : directories) {
        sandbox::NativeHandle handle(CreateFileW(directory.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
        BY_HANDLE_FILE_INFORMATION info{};
        if (handle.Get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(handle.Get(), &info)) {
            throw std::system_error(GetLastError(), std::system_category(), "Pin startup asset ancestor");
        }
        if ((info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            throw std::invalid_argument("Startup asset ancestor is not an ordinary directory");
        }
        ancestors.push_back(std::move(handle));
    }
    sandbox::NativeHandle file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    BY_HANDLE_FILE_INFORMATION info{};
    if (file.Get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.Get(), &info)) {
        throw std::system_error(GetLastError(), std::system_category(), "Open startup asset");
    }
    if ((info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) ||
        info.nNumberOfLinks != 1 || info.nFileSizeHigh != 0 || info.nFileSizeLow == 0 || info.nFileSizeLow > maximum) {
        throw std::invalid_argument("Startup asset must be a bounded ordinary single-link file");
    }
    std::string content(info.nFileSizeLow, '\0');
    DWORD read = 0;
    if (!ReadFile(file.Get(), content.data(), info.nFileSizeLow, &read, nullptr) || read != info.nFileSizeLow) {
        throw std::runtime_error("Startup asset read was incomplete");
    }
    return content;
}

void StartupScriptRuntime::Initialize(const RuntimeLayout& layout, const ActivePackSet& packs,
    const CommandDispatcher& commands, RuntimeValueStore& values) {
    if (packs.StartupScriptIds.empty()) { return; }
    if (!EntryPointBootstrap::IsInitializingOnCurrentThread()) {
        throw std::logic_error("Startup scripts require the unpublished process-entry initialization thread");
    }
    std::set<std::string> claimedSlots;
    for (const LoadedBuildPack& pack : packs.LoadedPacks) {
        for (const std::string& id : pack.Build.StartupScriptIds) {
            const StartupScriptProfile profile = StartupScriptProfile::Parse(
                ReadBounded(layout.ConfigDirectory / "startup-profiles" / (id + ".json"), 16384));
            if (profile.Id != id || profile.PackId != pack.Pack.Id || profile.BuildId != pack.Build.Id) {
                throw std::invalid_argument("Startup profile does not authorize the requesting pack and build");
            }
            if (!claimedSlots.insert(profile.RuntimeSlot).second) {
                throw std::invalid_argument("Multiple startup scripts claim the same native slot");
            }
            const std::optional<int> input = commands.TryGetInt(profile.InputConfigKey);
            if (!input.has_value()) { throw std::invalid_argument("Startup profile requires a registered integer input"); }
            StartupScalarCommit commit(values, profile.RuntimeSlot, profile.Minimum, profile.Maximum);
            const auto source = sandbox::ScriptSourceEnvelope::Encode(ReadBounded(pack.PackDirectory / profile.Source,
                static_cast<unsigned long>(sandbox::ScriptSourceEnvelope::MaximumSourceSize)));
            const script::PinnedWorkerImage image(layout.HelenRoot / profile.Worker, profile.WorkerSha256);
            const std::wstring containerName(profile.ContainerName.begin(), profile.ContainerName.end());
            PSID rawSid = nullptr;
            const HRESULT result = DeriveAppContainerSidFromAppContainerName(containerName.c_str(), &rawSid);
            if (FAILED(result)) { throw std::system_error(result, std::system_category(), "Resolve installed script container"); }
            const std::unique_ptr<void, decltype(&FreeSid)> sid(rawSid, FreeSid);
            const double proposal = script::PreparedScalarHost::Evaluate(image, sid.get(), source, static_cast<double>(*input));
            commit.Commit(proposal);
            Logf(L"[startup-script] profile=%hs committed scalar=%g before hook publication", id.c_str(), proposal);
        }
    }
}
}
