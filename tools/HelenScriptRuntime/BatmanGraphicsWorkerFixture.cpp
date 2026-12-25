#include "BatmanGraphicsWorkerFixture.h"
#include "OwnedX86GraphicsTransaction.h"
#include "GraphicsWorkerDispatchFixture.h"
#include "GraphicsDispatchFixture.h"
#include "CountedStringFixture.h"
#include "EngineThreadFixture.h"
#include "VerifiedOwnerOperation.h"
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <source_location>

namespace {
/** @brief Full retail-sized receiver; the payload starts after its fixture-only owner header. */
std::array<std::int32_t,183> Settings{};
/** @brief Retail mirror order: motion blur, ambient occlusion, shadows, fog and samples. */
std::array<std::int32_t,5> Mirrors{};
/** @brief Fixture-owned application gate remains idle. */
std::int32_t Control=0;
/** @brief Separately owned PhysX field and its receiver evidence. */
std::array<std::int32_t,2> Scalar{19,1};
/** @brief Stable pointer slot used by the native scalar binding. */
void* ScalarOwner=Scalar.data();
/** @brief Fifteen config values plus DirectionalLightmaps guard. */
std::array<std::int32_t,16> Cached{0,0,1,0,0,0,0,0,1,0,1,0,64,64,0,1};
/** @brief Stable config cache receiver slot. */
void* CacheOwner=Cached.data();
/** @brief Stable counted user-root receiver slot. */
void* RootOwner=nullptr;
/** @brief Logical cache filename never escapes into script data. */
wchar_t Filename[32]=L"../Game/Engine.ini";
/** @brief Session-only redirected file read by the fixture reload ABI. */
std::filesystem::path Redirected;
/** @brief Literal config names independently define the native cache storage. */
const std::array<const wchar_t*,16> Keys{L"Fullscreen",L"UseVsync",L"MaxMultisamples",L"Bloom",L"DynamicShadows",
    L"MotionBlur",L"Distortion",L"FogVolumes",L"DisableSphericalHarmonicLights",L"AmbientOcclusion",L"PhysXLevel",
    L"Stereo",L"ResX",L"ResY",L"DetailMode",L"DirectionalLightmaps"};
/** @brief Hand-checked retail payload byte offsets; scalar and auxiliary fields are not in this payload. */
const std::array<std::size_t,14> Offsets{580,540,584,52,588,40,60,72,96,48,0,680,572,576};
/** @brief Counts actual no-save engine application calls. */
unsigned Applies=0;
/** @brief Checks optimized fixture behavior with a useful source location. */
void Require(bool value,const std::source_location location=std::source_location::current()) {
    if (!value) { throw std::runtime_error("Batman graphics fixture failed at line "+std::to_string(location.line())); }
}
/** @brief Immutable type evidence for the counted root and scalar binding. */
__declspec(noinline) int Method() { return Scalar[1]; }
/** @brief Immutable root-object method table. */
int (*const Table[])()={&Method};
/** @brief Converts only fixture-owned addresses to main-image binding coordinates. */
std::string Rva(std::uintptr_t address) { return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Pins exact compiled fixture ABI entry bytes. */
std::string Code(std::uintptr_t address) {
    std::array<unsigned char,16> bytes; std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Reads complete pack data without inventing defaults for missing assets. */
std::string Read(const std::filesystem::path& path) {
    std::ifstream stream(path,std::ios::binary); Require(stream.is_open());
    std::string result((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>());
    Require(!stream.bad() && !result.empty()); return result;
}
/** @brief Identifies PhysX's separate engine section, with all other keys in SystemSettings. */
const wchar_t* Section(std::size_t index) { return index==10 ? L"Engine.Engine" : L"SystemSettings"; }
/** @brief Validates exact native cache ABI arguments and returns the independently held raw value. */
__declspec(noinline) int __fastcall Getter(void* receiver,void*,const wchar_t* section,const wchar_t* key,int* value,const wchar_t* filename) {
    Require(receiver==Cached.data() && std::wstring(filename)==Filename);
    for (std::size_t index=0; index<Keys.size(); ++index) {
        if (std::wstring(key)==Keys[index]) { Require(std::wstring(section)==Section(index)); *value=Cached[index]; return 1; }
    }
    throw std::runtime_error("Unexpected Batman fixture cache key");
}
/** @brief Refuses cache file creation, preserving the production find-existing contract. */
__declspec(noinline) void* __fastcall Find(void* receiver,void*,const wchar_t* filename,int create) {
    Require(receiver==Cached.data() && std::wstring(filename)==Filename && create==0); return Cached.data();
}
/** @brief Reloads actual redirected INI values, including textual booleans, without consulting worker proposals. */
__declspec(noinline) void __fastcall Reload(void* receiver,void*,const wchar_t* filename) {
    Require(receiver==Cached.data() && std::wstring(filename)==Filename);
    for (std::size_t index=0; index<Keys.size(); ++index) {
        std::array<wchar_t,64> value{};
        const DWORD count=GetPrivateProfileStringW(Section(index),Keys[index],L"",value.data(),static_cast<DWORD>(value.size()),Redirected.c_str());
        Require(count>0 && count<value.size()-1);
        if (_wcsicmp(value.data(),L"True")==0) { Cached[index]=1; }
        else if (_wcsicmp(value.data(),L"False")==0) { Cached[index]=0; }
        else {
            wchar_t* end=nullptr;
            const long parsed=wcstol(value.data(),&end,10);
            Require(end!=value.data() && *end==L'\0' && parsed>=0);
            Cached[index]=parsed;
        }
    }
}
/** @brief Checks complete native input against reloaded cache and updates payload/mirrors while forbidding saving. */
__declspec(noinline) void __fastcall Apply(void* receiver,void*,const void* bytes,int save) {
    Require(receiver==Settings.data() && save==0 && Scalar[1]==Cached[10]);
    const auto* incoming=static_cast<const std::int32_t*>(bytes);
    for (std::size_t index=0; index<Offsets.size(); ++index) {
        if (index!=10) { Require(incoming[Offsets[index]/4]==Cached[index]); }
    }
    Require(incoming[9]==1);
    std::memcpy(Settings.data()+1,bytes,684);
    Mirrors={Cached[5],Cached[9],Cached[4],Cached[7],Cached[2]};
    ++Applies;
}
/** @brief Real cdecl barrier entry required by the native transaction. */
__declspec(noinline) void __cdecl Flush() { Require(Control==0); }
/** @brief Applies and restores each independent effects/scalar/display field with literal expected normalized readback. */
void Exchange(helen::script::NativeEventMailbox& mailbox) {
    using namespace helen::script;
    const std::array<double,14> baseline{0,0,0,0,0,0,0,0,0,0,1,0,64,64};
    std::uint64_t ticket=0;
    std::array<double,30> unchanged{};
    unchanged[0]=14335;
    std::copy(baseline.begin(),baseline.end(),unchanged.begin()+1);
    std::copy(baseline.begin(),baseline.end(),unchanged.begin()+15);
    const std::string initialIni=helen::SessionIniOverlay::ReadBytes(Redirected);
    GraphicsDispatchFixture::Exchange(mailbox,unchanged,std::array<double,15>{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0},++ticket);
    Require(Applies==0 && helen::SessionIniOverlay::ReadBytes(Redirected)==initialIni);
    std::cout<<"BATMAN_GRAPHICS_NOOP_PASS\n";
    for (const std::uint32_t field : {3u,4u,5u,6u,7u,8u,9u,10u,12u,13u,1u,2u}) {
        auto draft=baseline;
        draft[field]=field==10 ? 2 : field==12 ? 73 : field==13 ? 80 : 1;
        const double detail=field==9 ? 2 : field>=3 && field<=8 ? 1 : 0;
        std::array<double,30> request{};
        request[0]=14335;
        std::copy(baseline.begin(),baseline.end(),request.begin()+1);
        std::copy(draft.begin(),draft.end(),request.begin()+15);
        std::array<double,15> expected{};
        std::copy(draft.begin(),draft.end(),expected.begin()); expected[14]=detail;
        GraphicsDispatchFixture::Exchange(mailbox,request,expected,++ticket);
        std::copy(draft.begin(),draft.end(),request.begin()+1);
        std::copy(baseline.begin(),baseline.end(),request.begin()+15); request[29]=detail;
        std::copy(baseline.begin(),baseline.end(),expected.begin()); expected[14]=0;
        GraphicsDispatchFixture::Exchange(mailbox,request,expected,++ticket);
        std::cout<<"BATMAN_GRAPHICS_FIELD_RESTORED "<<field<<'\n';
    }
    Require(Applies==24);
}
}

namespace helen::script {
void BatmanGraphicsWorkerFixture::Run(const std::filesystem::path& parent,const std::filesystem::path& definitions,
    const std::map<std::string,std::string>& displayAssets) {
    const auto root=parent/"batman-worker";
    Require(std::filesystem::create_directory(root) && std::filesystem::create_directory(root/"Config"));
    const auto original=root/"Config/Engine.ini";
    const std::string before="[SystemSettings]\nFullscreen=False\nUseVsync=False\nMaxMultisamples=1\nBloom=False\nDynamicShadows=False\nMotionBlur=False\nDistortion=False\nFogVolumes=False\nDisableSphericalHarmonicLights=True\nAmbientOcclusion=False\nStereo=False\nResX=64\nResY=64\nDetailMode=0\nDirectionalLightmaps=True\n[Engine.Engine]\nPhysXLevel=1\n";
    { std::ofstream file(original,std::ios::binary); file<<before; file.close(); Require(!file.fail()); }
    Settings.fill(0); Settings[0]=17; Settings[10]=1;
    for (std::size_t index=0; index<Offsets.size(); ++index) {
        if (index!=10) { Settings[1+Offsets[index]/4]=Cached[index]; }
    }
    Mirrors={0,0,0,0,1}; Applies=0;
    std::wstring rootText=root.wstring();
    tests::CountedStringFixture rootObject(rootText.data(),static_cast<std::int32_t>(rootText.size()+1),static_cast<std::int32_t>(rootText.size()+1));
    rootObject.Prefix=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)); RootOwner=&rootObject;
    helen::FileWriteRoutingService routing(root/"cache",root); DWORD error=0;
    Require(routing.Initialize({{"graphics-session",original,helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}},error));
    helen::SessionIniOverlay overlay(routing,original); Redirected=overlay.RequirePath();
    auto assets=displayAssets;
    assets.emplace("ownerThread",EngineThreadFixture::Json());
    assets.emplace("userRoot","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&RootOwner))+
        "},\"dataOffset\":4,\"maximumCount\":32768,\"vtable\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Table))+
        ",\"entries\":[{\"offset\":0,\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Method))+"}]}}");
    assets.emplace("configFile",R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    const std::string getter=Code(reinterpret_cast<std::uintptr_t>(&Getter));
    assets.emplace("configAccess","{\"cache\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&CacheOwner))+
        "},\"filename\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Filename))+",\"capacity\":32},\"getBoolean\":"+getter+
        ",\"getInteger\":"+getter+",\"findFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Find))+",\"readFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Reload))+
        ",\"ownerThread\":"+EngineThreadFixture::Json()+"}");
    assets.emplace("payloadSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()+1))+"}");
    assets.emplace("mirrorSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Mirrors.data()))+"}");
    assets.emplace("controlSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Control))+"}");
    assets.emplace("scalar","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+
        "},\"evidence\":"+Code(reinterpret_cast<std::uintptr_t>(&Method))+",\"offset\":4,\"minimum\":0,\"maximum\":2}");
    assets.emplace("apply","{\"entry\":"+Code(reinterpret_cast<std::uintptr_t>(&Apply))+
        ",\"receiver\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()))+",\"byteSize\":732},\"payloadBytes\":684}");
    assets.emplace("flush",Code(reinterpret_cast<std::uintptr_t>(&Flush)));
    const std::map<std::string,std::string> packAssets{{"payloadLayout","settings-payload.json"},{"mirrorLayout","renderer-mirror-fields.json"},
        {"controlLayout","settings-control-fields.json"},{"configFields","config-fields.json"},{"stateCodec","state-codec.json"},
        {"stateSources","state-sources.json"},{"transactionPolicy","transaction-policy.json"},{"cacheGuards","cache-payload-guards.json"}};
    for (const auto& asset : packAssets) { assets.emplace(asset.first,Read(definitions/asset.second)); }
    Require(assets.size()==28);
    std::string recipe=R"({"kind":"graphics-session-x86-v1","windowField":3,"controlField":0,"mirrorMask":692,"formatFields":[0,1,2],"preflightGuardFields":[63],"assets":{)";
    bool first=true;
    for (const auto& asset : assets) {
        if (!first) { recipe+=","; } first=false;
        recipe+="\""+asset.first+"\":\""+asset.first+".json\"";
        std::ofstream file(root/(asset.first+".json"),std::ios::binary); file<<asset.second; file.close(); Require(!file.fail());
    }
    recipe+="}}";
    const auto parsed=GraphicsRecipeAssets::Parse(recipe,root);
    auto transaction=std::make_unique<OwnedX86GraphicsTransaction>(parsed,routing,original);
    Require(std::ranges::equal(transaction->ReadState(),std::array<double,15>{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0}));
    {
        VerifiedOwnerOperation operation(*transaction);
        const NativeEventPacket stale(31,1,1,std::array<double,30>{14335,
            0,0,0,0,0,0,0,0,0,0,1,0,65,64,
            0,0,0,1,0,0,0,0,0,0,1,0,65,64,0});
        bool rejected=false;
        try { (void)operation.Execute(stale,std::array<double,16>{16392,0,0,1,1,0,0,0,0,1,0,1,0,65,64,1}); }
        catch (const std::runtime_error&) { rejected=true; }
        Require(rejected && !operation.IsLocked() && Applies==0 && helen::SessionIniOverlay::ReadBytes(Redirected)==before);
        const NativeEventPacket forbidden(31,2,1,std::array<double,30>{14335,
            0,0,0,0,0,0,0,0,0,0,1,0,64,64,
            0,0,0,0,0,0,0,0,0,0,1,1,64,64,0});
        rejected=false;
        try { (void)operation.Execute(forbidden,std::array<double,16>{2048,0,0,1,0,0,0,0,0,1,0,1,1,64,64,0}); }
        catch (const std::invalid_argument&) { rejected=true; }
        Require(rejected && !operation.IsLocked() && Applies==0 && helen::SessionIniOverlay::ReadBytes(Redirected)==before);
        Require(std::ranges::equal(transaction->ReadState(),std::array<double,15>{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0}));
        std::cout<<"BATMAN_GRAPHICS_PREFLIGHT_REFUSAL_PASS\n";
    }
    NativeEventMailbox mailbox;
    auto registration=ApprovedOwnerTransaction::CreateReadable("fixture","retail","graphics.apply",mailbox,std::move(transaction));
    registration->EnableMessageDispatch();
    const LiveNumberConstraint number(0,2147483647,true);
    std::vector<LiveNumberConstraint> inputs(29,number); inputs.emplace_back(0,2,true);
    const LiveEventContract contract(31,inputs,std::vector<LiveNumberConstraint>(16,number));
    GraphicsWorkerDispatchFixture::Run(mailbox,*registration,contract,Exchange);
    Require(helen::SessionIniOverlay::ReadBytes(original)==before);
    RootOwner=nullptr;
    std::cout<<"BATMAN_GRAPHICS_WORKER_NATIVE_PASS exchanges=25 fields=12\n";
}
}
