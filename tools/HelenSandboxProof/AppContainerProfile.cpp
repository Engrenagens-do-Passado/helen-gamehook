#include "AppContainerProfile.h"
#include "WorkerTokenPolicy.h"
#include "FixtureJournal.h"
#include <userenv.h>
#include <bcrypt.h>
#include <array>
#include <iostream>
#include <system_error>
namespace helen::sandbox {
    AppContainerProfile::AppContainerProfile() : Name(L"HelenHookProof."),Sid(nullptr),Deleted(false) {
        WorkerTokenPolicy::RequireUnelevatedHost();
        std::array<unsigned char,16> random;
        if (BCryptGenRandom(nullptr,random.data(),static_cast<ULONG>(random.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0) { throw std::runtime_error("Profile identity generation failed"); }
        constexpr wchar_t digits[]=L"0123456789abcdef";
        for (unsigned char value : random) { Name.push_back(digits[value>>4]); Name.push_back(digits[value&15]); }
        FixtureJournal::Profile(Name);
        const HRESULT result=CreateAppContainerProfile(Name.c_str(),Name.c_str(),L"Temporary HelenHook isolation fixture",nullptr,0,&Sid);
        if (FAILED(result)) { throw std::system_error(static_cast<int>(result),std::system_category(),"CreateAppContainerProfile"); }
    }
    AppContainerProfile::~AppContainerProfile() {
        if (!Deleted) { try { Close(); } catch (const std::exception& error) { std::cerr << "PROFILE_CLEANUP_FAILURE " << error.what() << '\n'; } }
        if (Sid) { FreeSid(Sid); }
    }
    PSID AppContainerProfile::GetSid() const noexcept { return Sid; }
    void AppContainerProfile::Close() {
        if (Deleted) { return; }
        const HRESULT result=DeleteAppContainerProfile(Name.c_str());
        if (FAILED(result)) { throw std::system_error(static_cast<int>(result),std::system_category(),"DeleteAppContainerProfile"); }
        Deleted=true;
    }
}
