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
#include "ScriptAssetReader.h"
#include <userenv.h>
#include <memory>
#include <set>
#include <stdexcept>
#include <system_error>

namespace helen {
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
                script::ScriptAssetReader::Read(layout.ConfigDirectory / "startup-profiles" / (id + ".json"), 16384));
            if (profile.Id != id || profile.PackId != pack.Pack.Id || profile.BuildId != pack.Build.Id) {
                throw std::invalid_argument("Startup profile does not authorize the requesting pack and build");
            }
            if (!claimedSlots.insert(profile.RuntimeSlot).second) {
                throw std::invalid_argument("Multiple startup scripts claim the same native slot");
            }
            const std::optional<int> input = commands.TryGetInt(profile.InputConfigKey);
            if (!input.has_value()) { throw std::invalid_argument("Startup profile requires a registered integer input"); }
            StartupScalarCommit commit(values, profile.RuntimeSlot, profile.Minimum, profile.Maximum);
            const auto source = sandbox::ScriptSourceEnvelope::Encode(script::ScriptAssetReader::Read(pack.PackDirectory / profile.Source,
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
