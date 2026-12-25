#pragma once
#include "ApprovedOwnerTransaction.h"
#include "LiveWorkerSupervisor.h"
#include "PinnedWorkerImage.h"
#include "AppContainerProfile.h"
#include "ScopedFileGrant.h"
#include <array>
#include <fstream>

namespace helen::script {
/** @brief Owns an actual restricted worker for the native graphics fixture; required inputs are supplied only by its staging runner. */
class GraphicsWorkerDispatchFixture final {
public:
    /** @brief Keeps approval, profile and ACL ownership alive until supervisor shutdown; the caller supplies the exact graph contract without widening its authority. */
    static void Run(NativeEventMailbox& mailbox,ApprovedOwnerTransaction& registration,
        const LiveEventContract& contract,void (&exchange)(NativeEventMailbox&)) {
        const auto worker=RequiredEnvironment(L"HELEN_GRAPHICS_FIXTURE_WORKER");
        const auto wideHash=RequiredEnvironment(L"HELEN_GRAPHICS_FIXTURE_HASH");
        std::string hash;
        for (wchar_t symbol : wideHash) {
            if (symbol>127) { throw std::runtime_error("Fixture worker digest must be ASCII"); }
            hash.push_back(static_cast<char>(symbol));
        }
        std::ifstream stream(std::filesystem::path(RequiredEnvironment(L"HELEN_GRAPHICS_FIXTURE_SOURCE")),std::ios::binary);
        std::array<char,65536> bytes{};
        if (!stream) { throw std::runtime_error("Cannot open graphics fixture source"); }
        stream.read(bytes.data(),bytes.size());
        if (stream.bad() || !stream.eof()) { throw std::runtime_error("Graphics fixture source exceeds its bound"); }
        const std::string source(bytes.data(),static_cast<std::size_t>(stream.gcount()));
        PinnedWorkerImage image(worker,hash);
        sandbox::AppContainerProfile profile;
        sandbox::ScopedFileGrant grant(image.GetPath(),profile.GetSid());
        {
            std::vector<LiveEventContract> contracts;
            contracts.push_back(contract);
            LiveWorkerSupervisor supervisor(mailbox,image,profile.GetSid(),std::move(contracts),&registration);
            supervisor.Start(source);
            exchange(mailbox);
            supervisor.Stop();
        }
        grant.Close();
        profile.Close();
    }
private:
    /** @brief Requires explicit bounded fixture inputs; never selects an installed worker or guesses a source path. */
    static std::wstring RequiredEnvironment(const wchar_t* name) {
        std::array<wchar_t,32768> value{};
        const DWORD length=GetEnvironmentVariableW(name,value.data(),static_cast<DWORD>(value.size()));
        if (!length || length>=value.size()) { throw std::runtime_error("Missing or oversized graphics fixture input"); }
        return std::wstring(value.data(),length);
    }
};
}
