#include "RuntimeGraphicsScene.h"
#include "RuntimeGraphicsDisplay.h"
#include "../EngineThreadFixture.h"
#include <array>
#include <cstring>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <source_location>

namespace {
/** @brief Header and full retail payload, padded to the declared receiver extent. */
std::array<int,183> Settings{};
/** @brief Raw renderer mirror order matches the pack's declared five fields. */
std::array<int,5> Mirrors{};
/** @brief Idle application gate, never modified by scripts. */
int Control=0;
/** @brief Separate PhysX owner/header and scalar. */
std::array<int,2> Scalar{19,1};
/** @brief Main-image owner slot for the scalar binding. */
void* ScalarOwner=Scalar.data();
/** @brief Fifteen raw settings plus the preserved lightmap guard. */
std::array<int,16> Cache{};
/** @brief Main-image config receiver slot. */
void* CacheOwner=Cache.data();
/** @brief Stable logical name required by every native config call. */
wchar_t Filename[32]=L"../Game/Engine.ini";
/** @brief Native counted-string header: type, data, length and capacity. */
std::array<std::uint32_t,4> RootObject{};
/** @brief Main-image owner slot remains absent until explicit scene initialization. */
void* RootOwner=nullptr;
/** @brief Required root string retained until the fixture has completed all callbacks. */
std::wstring RootText;
/** @brief Original INI path remains unchanged throughout successful operations. */
std::filesystem::path Original;
/** @brief Explicit runtime-created session overlay, not inferred from an engine filename. */
std::filesystem::path Redirected;
/** @brief Snapshot used for independent original-file preservation assertions. */
std::string OriginalBytes;
/** @brief Counts actual no-save payload application calls. */
unsigned Applies=0;
/** @brief Literal native config order, independent of the script encoder. */
const std::array<const wchar_t*,16> Keys{L"Fullscreen",L"UseVsync",L"MaxMultisamples",L"Bloom",L"DynamicShadows",L"MotionBlur",
    L"Distortion",L"FogVolumes",L"DisableSphericalHarmonicLights",L"AmbientOcclusion",L"PhysXLevel",L"Stereo",L"ResX",L"ResY",L"DetailMode",L"DirectionalLightmaps"};
/** @brief Hand-checked payload byte offsets; PhysX lives outside this record. */
const std::array<unsigned,14> Offsets{580,540,584,52,588,40,60,72,96,48,0,680,572,576};
/** @brief Preserves checks in optimized builds. */
void Require(bool condition,const std::source_location location=std::source_location::current()) {
    if (!condition) { throw std::runtime_error("Normal-runtime graphics scene invariant failed at line "+std::to_string(location.line())); }
}
/** @brief Reads complete fixture files with non-inheritable ownership as required by session routing. */
std::string Read(const std::filesystem::path& path) {
    const HANDLE opened=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (opened==INVALID_HANDLE_VALUE) {
        throw std::runtime_error("Normal graphics cannot open "+path.string()+"; Win32="+std::to_string(GetLastError()));
    }
    const std::unique_ptr<void,decltype(&CloseHandle)> handle(opened,&CloseHandle);
    std::string bytes;
    std::array<char,4096> buffer{};
    for (;;) {
        DWORD count=0;
        Require(ReadFile(handle.get(),buffer.data(),static_cast<DWORD>(buffer.size()),&count,nullptr)!=FALSE);
        if (count==0) { return bytes; }
        bytes.append(buffer.data(),count);
    }
}
/** @brief Stable type evidence; never used as an engine operation. */
__declspec(noinline) int Method() { return Scalar[1]; }
/** @brief Immutable fixture type table. */
int (*const Table[])()={&Method};
/** @brief Converts a main-image fixture symbol to its ASLR-independent relative address. */
std::string Rva(std::uintptr_t address) { return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Captures exact fixture entry bytes without modifying executable memory. */
std::string Code(std::uintptr_t address) {
    std::array<unsigned char,16> bytes; std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Selects the separately owned engine section only for PhysX. */
const wchar_t* Section(std::size_t index) { return index==10 ? L"Engine.Engine" : L"SystemSettings"; }
/** @brief Native cache ABI validates receiver and logical key before returning independently retained raw values. */
__declspec(noinline) int __fastcall Getter(void* receiver,void*,const wchar_t* section,const wchar_t* key,int* value,const wchar_t* filename) {
    Require(RootOwner && receiver==Cache.data() && std::wstring(filename)==Filename);
    for (std::size_t index=0; index<Keys.size(); ++index) {
        if (std::wstring(key)==Keys[index]) { Require(std::wstring(section)==Section(index)); *value=Cache[index]; return 1; }
    }
    throw std::runtime_error("Unknown normal-runtime graphics cache key");
}
/** @brief Find-existing ABI never creates a missing cache file. */
__declspec(noinline) void* __fastcall Find(void* receiver,void*,const wchar_t* filename,int create) {
    Require(receiver==Cache.data() && std::wstring(filename)==Filename && create==0); return Cache.data();
}
/** @brief Reloads actual runtime overlay bytes rather than copying the script proposal. */
__declspec(noinline) void __fastcall Reload(void* receiver,void*,const wchar_t* filename) {
    Require(receiver==Cache.data() && std::wstring(filename)==Filename && !Redirected.empty());
    for (std::size_t index=0; index<Keys.size(); ++index) {
        std::array<wchar_t,64> value{};
        const DWORD count=GetPrivateProfileStringW(Section(index),Keys[index],L"",value.data(),static_cast<DWORD>(value.size()),Redirected.c_str());
        Require(count>0 && count<value.size()-1);
        if (_wcsicmp(value.data(),L"True")==0) { Cache[index]=1; }
        else if (_wcsicmp(value.data(),L"False")==0) { Cache[index]=0; }
        else {
            wchar_t* end=nullptr;
            const long parsed=wcstol(value.data(),&end,10);
            Require(end!=value.data() && *end==L'\0' && parsed>=0); Cache[index]=parsed;
        }
    }
}
/** @brief Applies all payload bytes with saving forbidden, checking raw cache/scalar agreement before publishing mirrors. */
__declspec(noinline) void __fastcall Apply(void* receiver,void*,const void* bytes,int save) {
    Require(receiver==Settings.data() && save==0 && Scalar[1]==Cache[10]);
    const auto* incoming=static_cast<const int*>(bytes);
    for (std::size_t index=0; index<Offsets.size(); ++index) {
        if (index!=10) { Require(incoming[Offsets[index]/4]==Cache[index]); }
    }
    Require(incoming[9]==1);
    std::memcpy(Settings.data()+1,bytes,684);
    Mirrors={Cache[5],Cache[9],Cache[4],Cache[7],Cache[2]}; ++Applies;
}
/** @brief Fixed rendering barrier ABI verifies owner readiness without claiming to render a frame. */
__declspec(noinline) void __cdecl Flush() { Require(RootOwner && Control==0); RuntimeGraphicsDisplay::FinishDraw(); }
}

void RuntimeGraphicsScene::Initialize(const std::filesystem::path& gameRoot,const std::filesystem::path& redirected) {
    Require(!RootOwner && gameRoot.is_absolute() && redirected.is_absolute());
    Original=gameRoot/"Config/Engine.ini"; Redirected=redirected; OriginalBytes=Read(Original);
    Require(Read(Redirected)==OriginalBytes);
    RootText=gameRoot.wstring();
    RootObject={static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(RootText.data())),
        static_cast<std::uint32_t>(RootText.size()+1),static_cast<std::uint32_t>(RootText.size()+1)};
    RootOwner=RootObject.data();
    Cache={0,0,1,0,0,0,0,0,1,0,1,0,64,64,0,1}; Scalar={19,1}; Mirrors={0,0,0,0,1}; Applies=0;
    Settings.fill(0); Settings[0]=17; Settings[10]=1;
    for (std::size_t index=0; index<Offsets.size(); ++index) {
        if (index!=10) { Settings[1+Offsets[index]/4]=Cache[index]; }
    }
    helen::script::EngineThreadFixture::ThreadId=GetCurrentThreadId();
    helen::script::EngineThreadFixture::Initialized=1;
}
void RuntimeGraphicsScene::Verify(std::span<const int> rawValues,unsigned expectedApplies) {
    Require(RootOwner && rawValues.size()==15 && Applies==expectedApplies);
    for (std::size_t index=0; index<rawValues.size(); ++index) { Require(Cache[index]==rawValues[index]); }
    for (std::size_t index=0; index<Offsets.size(); ++index) {
        if (index!=10) { Require(Settings[1+Offsets[index]/4]==rawValues[index]); }
    }
    Require(Scalar[1]==rawValues[10] && Settings[10]==1 && Cache[15]==1);
    Require(Mirrors==std::array<int,5>{rawValues[5],rawValues[9],rawValues[4],rawValues[7],rawValues[2]});
}
void RuntimeGraphicsScene::Close() { Require(RootOwner!=nullptr); RootOwner=nullptr; RootText.clear(); }
void RuntimeGraphicsScene::Describe(const std::filesystem::path& definitions,const std::filesystem::path& output,
    const std::map<std::string,std::string>& displayAssets) {
    Require(output.is_absolute() && !std::filesystem::exists(output));
    Require(std::filesystem::create_directory(output));
    auto assets=displayAssets;
    assets.emplace("ownerThread",helen::script::EngineThreadFixture::Json());
    assets.emplace("userRoot","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&RootOwner))+"},\"dataOffset\":4,\"maximumCount\":32768,\"vtable\":{\"rva\":"+
        Rva(reinterpret_cast<std::uintptr_t>(Table))+",\"entries\":[{\"offset\":0,\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Method))+"}]}}");
    assets.emplace("configFile",R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    const std::string getter=Code(reinterpret_cast<std::uintptr_t>(&Getter));
    assets.emplace("configAccess","{\"cache\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&CacheOwner))+"},\"filename\":{\"rva\":"+
        Rva(reinterpret_cast<std::uintptr_t>(Filename))+",\"capacity\":32},\"getBoolean\":"+getter+",\"getInteger\":"+getter+",\"findFile\":"+
        Code(reinterpret_cast<std::uintptr_t>(&Find))+",\"readFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Reload))+",\"ownerThread\":"+helen::script::EngineThreadFixture::Json()+"}");
    assets.emplace("payloadSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()+1))+"}");
    assets.emplace("mirrorSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Mirrors.data()))+"}");
    assets.emplace("controlSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Control))+"}");
    assets.emplace("scalar","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+"},\"evidence\":"+
        Code(reinterpret_cast<std::uintptr_t>(&Method))+",\"offset\":4,\"minimum\":0,\"maximum\":2}");
    assets.emplace("apply","{\"entry\":"+Code(reinterpret_cast<std::uintptr_t>(&Apply))+",\"receiver\":{\"rva\":"+
        Rva(reinterpret_cast<std::uintptr_t>(Settings.data()))+",\"byteSize\":732},\"payloadBytes\":684}");
    assets.emplace("flush",Code(reinterpret_cast<std::uintptr_t>(&Flush)));
    const std::map<std::string,std::string> owned{{"payloadLayout","settings-payload.json"},{"mirrorLayout","renderer-mirror-fields.json"},
        {"controlLayout","settings-control-fields.json"},{"configFields","config-fields.json"},{"stateCodec","state-codec.json"},
        {"stateSources","state-sources.json"},{"transactionPolicy","transaction-policy.json"},{"cacheGuards","cache-payload-guards.json"}};
    for (const auto& entry : owned) { assets.emplace(entry.first,Read(definitions/entry.second)); }
    Require(assets.size()==28);
    std::string recipe=R"({"kind":"graphics-session-x86-v1","windowField":3,"controlField":0,"mirrorMask":692,"formatFields":[0,1,2],"preflightGuardFields":[63],"assets":{)";
    bool first=true;
    for (const auto& entry : assets) {
        if (!first) { recipe+=","; } first=false;
        recipe+="\""+entry.first+"\":\""+entry.first+".json\"";
        std::ofstream stream(output/(entry.first+".json"),std::ios::binary); stream<<entry.second; stream.close(); Require(!stream.fail());
    }
    recipe+="}}";
    std::ofstream stream(output/"graphics-recipe.json",std::ios::binary); stream<<recipe; stream.close(); Require(!stream.fail());
}
