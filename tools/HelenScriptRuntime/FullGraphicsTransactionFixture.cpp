#include "FullGraphicsTransactionFixture.h"
#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
#include "BatmanGraphicsWorkerFixture.h"
#endif
#include "X86GraphicsTransaction.h"
#include "OwnedX86GraphicsTransaction.h"
#include "GraphicsDispatchFixture.h"
#include "VerifiedOwnerOperation.h"
#include "CountedStringFixture.h"
#include "EngineThreadFixture.h"
#include <HelenHook/JsonParser.h>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <source_location>

namespace {
/** @brief Fixture receiver header followed by five editable fields and one preserved guard. */
std::array<std::int32_t,7> Settings{17,0,0,1,64,64,99};
/** @brief Independent mirror fields model engine-renderer publication. */
std::array<std::int32_t,5> Mirrors{0,0,1,64,64};
/** @brief Game-owned settings control is zero throughout valid execution. */
std::int32_t Control=0;
/** @brief Native owner scalar is separately updated by compare/exchange. */
std::array<std::int32_t,2> Scalar{19,1};
/** @brief Owned scalar receiver slot. */
void* ScalarOwner=Scalar.data();
/** @brief Full cache fields include the readonly auxiliary and opaque guard. */
std::array<std::int32_t,8> Cached{0,0,1,64,64,1,1,99};
/** @brief Owned cache receiver slot. */
void* CacheOwner=Cached.data();
/** @brief Native logical filename used by all fixed cache ABIs. */
wchar_t Filename[32]=L"../Game/Engine.ini";
/** @brief Counted user-root owner exists only during the fixture call. */
void* RootOwner=nullptr;
/** @brief Actual redirected file read by the fixture reload ABI. */
std::filesystem::path Redirected;
/** @brief Literal fixture keys define independent native cache storage order. */
const std::array<const wchar_t*,8> Keys{L"Full",L"Vsync",L"Samples",L"Width",L"Height",L"Scalar",L"Aux",L"Guard"};
/** @brief Native sequence trace excludes getter observations. */
std::vector<std::string> Trace;
/** @brief Counts actual stock-ABI entries to prove failed transactions cannot retry. */
unsigned Applies=0;
/** @brief Deliberately corrupts a selected fixture mirror after native Apply. */
bool Corrupt=false;
/** @brief Preserves checks in optimized fixture builds. */
void Require(bool value,const std::source_location location=std::source_location::current()) {
    if (!value) { throw std::runtime_error("Full graphics transaction fixture failed at line "+std::to_string(location.line())); }
}
/** @brief Fixture type method is immutable evidence only. */
__declspec(noinline) int Method() { return Scalar[1]; }
/** @brief Immutable counted-root type table. */
int (*const Table[])()={&Method};
/** @brief Formats an owned image address for native relative bindings. */
std::string Rva(std::uintptr_t address) { return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Declares exact compiled fixture entry bytes without patching them. */
std::string Code(std::uintptr_t address) {
    std::array<unsigned char,16> bytes; std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Fixed cache getter validates its receiver and every string argument. */
__declspec(noinline) int __fastcall Getter(void* receiver,void*,const wchar_t* section,const wchar_t* key,int* value,const wchar_t* filename) {
    Require(receiver==Cached.data() && std::wstring(section)==L"Fixture" && std::wstring(filename)==Filename);
    for (std::size_t index=0; index<Keys.size(); ++index) {
        if (std::wstring(key)==Keys[index]) { *value=Cached[index]; return 1; }
    }
    throw std::runtime_error("Unexpected fixture cache key");
}
/** @brief Fixed find-existing call refuses file creation. */
__declspec(noinline) void* __fastcall Find(void* receiver,void*,const wchar_t* filename,int create) {
    Require(receiver==Cached.data() && std::wstring(filename)==Filename && create==0); return Cached.data();
}
/** @brief Reloads all actual redirected fixture values through the fixed native ABI. */
__declspec(noinline) void __fastcall Reload(void* receiver,void*,const wchar_t* filename) {
    Require(receiver==Cached.data() && std::wstring(filename)==Filename); Trace.push_back("reload");
    for (std::size_t index=0; index<Keys.size(); ++index) {
        const UINT value=GetPrivateProfileIntW(L"Fixture",Keys[index],-1,Redirected.c_str());
        Require(value<=2147483647u); Cached[index]=static_cast<std::int32_t>(value);
    }
}
/** @brief Applies the exact complete payload with saving disabled, after reload and scalar mutation. */
__declspec(noinline) void __fastcall Apply(void* receiver,void*,const void* bytes,int save) {
    ++Applies; Trace.push_back("apply");
    Require(receiver==Settings.data() && save==0 && Scalar[1]==Cached[5] && std::memcmp(bytes,Cached.data(),20)==0);
    std::memcpy(Settings.data()+1,bytes,24); std::memcpy(Mirrors.data(),bytes,20);
    if (Corrupt) { Mirrors[1]=1-Mirrors[1]; }
}
/** @brief Records real cdecl barrier entry before capture and after settings application. */
__declspec(noinline) void __cdecl Flush() { Trace.push_back("flush"); }
/** @brief Binds owned payload storage using an explicit immutable layout. */
helen::script::MainImagePayloadBinding Payload(std::uintptr_t address,const std::string& layout) {
    return helen::script::MainImagePayloadBinding::Parse("{\"rva\":"+Rva(address)+"}",
        helen::script::Int32PayloadLayout::Parse(layout),helen::script::EngineThreadFixture::Binding());
}
/** @brief Writes a fresh fixture recipe and executes its owned graph after all input asset objects have been destroyed. */
void RunOwned(const std::filesystem::path& parent,std::int32_t& viewportCount,const std::map<std::string,std::string>& displayAssets,
    const std::vector<helen::script::D3d9DisplayMode>& expectedModes,HWND window) {
    using namespace helen::script;
    const auto root=parent/"owned";
    Require(std::filesystem::create_directory(root) && std::filesystem::create_directory(root/"Config"));
    const auto original=root/"Config/Engine.ini";
    const std::string before="[Fixture]\nFull=0\nVsync=0\nSamples=1\nWidth=64\nHeight=64\nScalar=1\nAux=1\nGuard=99\n";
    { std::ofstream file(original,std::ios::binary); file<<before; file.close(); Require(!file.fail()); }
    Settings={17,0,0,1,64,64,99}; Mirrors={0,0,1,64,64}; Scalar={19,1}; Cached={0,0,1,64,64,1,1,99};
    Corrupt=false; Applies=0; Trace.clear();
    std::wstring rootText=root.wstring();
    tests::CountedStringFixture rootObject(rootText.data(),static_cast<std::int32_t>(rootText.size()+1),static_cast<std::int32_t>(rootText.size()+1));
    rootObject.Prefix=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)); RootOwner=&rootObject;
    helen::FileWriteRoutingService routing(root/"cache",root); DWORD error=0;
    Require(routing.Initialize({{"fixture",original,helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}},error));
    helen::SessionIniOverlay overlay(routing,original); Redirected=overlay.RequirePath();
    std::unique_ptr<OwnedX86GraphicsTransaction> transaction;
    std::unique_ptr<OwnedX86GraphicsTransaction> dispatched;
    {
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
        assets.emplace("payloadLayout",R"({"byteSize":24,"fields":[{"id":0,"offset":0,"writable":true},{"id":1,"offset":4,"writable":true},{"id":2,"offset":8,"writable":true},{"id":3,"offset":12,"writable":true},{"id":4,"offset":16,"writable":true},{"id":63,"offset":20,"writable":false}]})");
        assets.emplace("mirrorSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Mirrors.data()))+"}");
        assets.emplace("mirrorLayout",R"({"byteSize":20,"fields":[{"id":0,"offset":0,"writable":false},{"id":1,"offset":4,"writable":false},{"id":2,"offset":8,"writable":false},{"id":3,"offset":12,"writable":false},{"id":4,"offset":16,"writable":false}]})");
        assets.emplace("controlSource","{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Control))+"}");
        assets.emplace("controlLayout",R"({"byteSize":4,"fields":[{"id":0,"offset":0,"writable":false}]})");
        assets.emplace("scalar","{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+
            "},\"evidence\":"+Code(reinterpret_cast<std::uintptr_t>(&Method))+",\"offset\":4,\"minimum\":0,\"maximum\":2}");
        assets.emplace("apply","{\"entry\":"+Code(reinterpret_cast<std::uintptr_t>(&Apply))+
            ",\"receiver\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()))+",\"byteSize\":28},\"payloadBytes\":24}");
        assets.emplace("flush",Code(reinterpret_cast<std::uintptr_t>(&Flush)));
        assets.emplace("configFields",R"({"kind":"session-ini","route":"fixture","allowedMask":63,"fields":[
            {"section":"Fixture","key":"Full","minimum":0,"maximum":1,"format":"integer"},
            {"section":"Fixture","key":"Vsync","minimum":0,"maximum":1,"format":"integer"},
            {"section":"Fixture","key":"Samples","minimum":1,"maximum":16,"format":"integer"},
            {"section":"Fixture","key":"Width","minimum":1,"maximum":2147483647,"format":"integer"},
            {"section":"Fixture","key":"Height","minimum":1,"maximum":2147483647,"format":"integer"},
            {"section":"Fixture","key":"Scalar","minimum":0,"maximum":2,"format":"integer"},
            {"section":"Fixture","key":"Aux","minimum":0,"maximum":2,"format":"integer"}]})");
        assets.emplace("stateCodec",R"({"fields":[{"minimum":0,"maximum":1},{"minimum":0,"maximum":1},{"minimum":1,"maximum":16},{"minimum":1,"maximum":2147483647},{"minimum":1,"maximum":2147483647},{"minimum":0,"maximum":2}]})");
        assets.emplace("stateSources",R"({"observationCount":6,"fields":[{"observation":0},{"observation":1},{"payload":2},{"observation":3},{"observation":4},{"observation":2},{"observation":5}]})");
        assets.emplace("transactionPolicy",R"({"eventId":31,"payloadMask":31,"derivedTriggers":0,"fullscreenField":0,"vsyncField":1,"samplesField":2,"scalarField":5,"widthField":3,"heightField":4})");
        assets.emplace("cacheGuards",R"({"fields":[{"section":"Fixture","key":"Guard","minimum":0,"maximum":100,"format":"integer","payloadField":63}]})");
        Require(assets.size()==28);
        std::string recipe=R"({"kind":"graphics-session-x86-v1","windowField":3,"controlField":0,"mirrorMask":31,"formatFields":[0,1,2],"preflightGuardFields":[63],"assets":{)";
        bool first=true;
        for (const auto& asset : assets) {
            if (!first) { recipe+=","; } first=false;
            recipe+="\""+asset.first+"\":\""+asset.first+".json\"";
            std::ofstream file(root/(asset.first+".json"),std::ios::binary); file<<asset.second; file.close(); Require(!file.fail());
        }
        recipe+="}}";
        const auto parsed=GraphicsRecipeAssets::Parse(recipe,root);
        transaction=std::make_unique<OwnedX86GraphicsTransaction>(parsed,routing,original);
        dispatched=std::make_unique<OwnedX86GraphicsTransaction>(parsed,routing,original);
    }
    const auto catalog=transaction->CaptureCatalog(0);
    Require(transaction->CatalogCount()==2 && catalog.size()==expectedModes.size()*2);
    MONITORINFO expectedMonitor{};
    expectedMonitor.cbSize=sizeof(expectedMonitor);
    Require(GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONULL),&expectedMonitor)!=FALSE);
    const std::array<double,7> expectedWindowFacts{
        static_cast<double>(expectedMonitor.rcWork.right)-expectedMonitor.rcWork.left,
        static_cast<double>(expectedMonitor.rcWork.bottom)-expectedMonitor.rcWork.top,64,64,0,
        static_cast<double>(expectedMonitor.rcMonitor.right)-expectedMonitor.rcMonitor.left,
        static_cast<double>(expectedMonitor.rcMonitor.bottom)-expectedMonitor.rcMonitor.top};
    Require(std::ranges::equal(transaction->CaptureCatalog(1),expectedWindowFacts));
    for (std::size_t index=0; index<expectedModes.size(); ++index) {
        Require(catalog[index*2]==expectedModes[index].Width && catalog[index*2+1]==expectedModes[index].Height);
    }
    bool invalidCatalog=false;
    try { (void)transaction->CaptureCatalog(2); } catch (const std::invalid_argument&) { invalidCatalog=true; }
    Require(invalidCatalog);
    Require(std::ranges::equal(transaction->ReadState(),std::array<double,7>{0,0,1,64,64,1,1}) &&
        Trace.empty() && Applies==0 && helen::SessionIniOverlay::ReadBytes(Redirected)==before);
    {
        helen::sandbox::NativeHandle exclusive(CreateFileW(original.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
        Require(exclusive.Get()!=INVALID_HANDLE_VALUE);
        Scalar[1]=2;
        Require(std::ranges::equal(transaction->ReadState(),std::array<double,7>{0,0,1,64,64,2,1}));
        Scalar[1]=1;
    }
    const wchar_t firstFilename=Filename[0];
    Filename[0]=L'!';
    Require(transaction->ReadField(2)==1 && transaction->ReadField(5)==1);
    bool invalidAuxiliary=false;
    try { (void)transaction->ReadField(6); }
    catch (const std::runtime_error&) { invalidAuxiliary=true; }
    Require(invalidAuxiliary);
    bool wrongReadSource=false;
    try { (void)transaction->ReadState(); }
    catch (const std::runtime_error&) { wrongReadSource=true; }
    Filename[0]=firstFilename;
    Require(wrongReadSource && Trace.empty() && Applies==0);
    const std::int32_t savedSamples=Settings[3];
    Settings[3]=0;
    Require(transaction->ReadField(5)==1 && transaction->ReadField(3)==64);
    bool invalidSamples=false;
    try { (void)transaction->ReadField(2); }
    catch (const std::invalid_argument&) { invalidSamples=true; }
    Settings[3]=savedSamples;
    Require(invalidSamples);
    Require(viewportCount==1);
    viewportCount=0;
    Require(transaction->CaptureCatalog(0)==catalog);
    bool missingWindowFacts=false;
    try { (void)transaction->CaptureCatalog(1); } catch (const std::runtime_error&) { missingWindowFacts=true; }
    Require(missingWindowFacts);
    Require(transaction->ReadField(2)==1 && transaction->ReadField(5)==1 && transaction->ReadField(1)==0 && transaction->ReadField(6)==1);
    for (std::uint32_t field : {0u,3u,4u}) {
        bool unavailable=false;
        try { (void)transaction->ReadField(field); }
        catch (const std::runtime_error&) { unavailable=true; }
        Require(unavailable);
    }
    viewportCount=1;
    Require(transaction->ReadField(3)==64 && Trace.empty() && Applies==0);
    bool foreignReadRejected=false;
    std::thread foreignReader([&] {
        try { (void)transaction->ReadState(); }
        catch (const std::logic_error&) { foreignReadRejected=true; }
    });
    foreignReader.join();
    Require(foreignReadRejected);
    bool foreignCatalogRejected=false;
    std::thread foreignCatalog([&] {
        try { (void)transaction->CaptureCatalog(0); }
        catch (const std::logic_error&) { foreignCatalogRejected=true; }
    });
    foreignCatalog.join();
    Require(foreignCatalogRejected);
    GraphicsDispatchFixture::Run(std::move(dispatched));
    Require(Applies==2 && Scalar[1]==1 && Cached==std::array<std::int32_t,8>{0,0,1,64,64,1,1,99} &&
        helen::SessionIniOverlay::ReadBytes(original)==before);
    std::cout<<"GRAPHICS_OWNER_DISPATCH_PASS\n";
#if defined(HELEN_TEST_GRAPHICS_WORKER)
    std::cout<<"GRAPHICS_WORKER_DISPATCH_PASS\n";
#endif
    Applies=0; Trace.clear();
    const std::string restoredOverlay=helen::SessionIniOverlay::ReadBytes(Redirected);
    VerifiedOwnerOperation operation(*transaction);
    const NativeEventPacket stale(31,1,1,std::array<double,14>{63,0,0,1,65,64,1,0,1,1,73,64,2,1});
    bool staleRejected=false;
    try { (void)operation.Execute(stale,std::array<double,8>{42,0,1,1,73,64,2,1}); }
    catch (const std::runtime_error&) { staleRejected=true; }
    Require(staleRejected && !operation.IsLocked() && Applies==0 && helen::SessionIniOverlay::ReadBytes(Redirected)==restoredOverlay);
    Trace.clear();
    const NativeEventPacket request(31,1,1,std::array<double,14>{63,0,0,1,64,64,1,0,1,1,73,64,2,1});
    const auto result=operation.Execute(request,std::array<double,8>{42,0,1,1,73,64,2,1});
    Require(std::ranges::equal(transaction->ReadState(),std::array<double,7>{0,1,1,73,64,2,1}));
    Require(result.EventId==31 && result.Generation==1 && result.Ticket==1 &&
        std::ranges::equal(result.Values(),std::array<double,7>{0,1,1,73,64,2,1}) &&
        !operation.IsLocked() && Applies==1 && Scalar[1]==2 && Cached[5]==2 &&
        Trace==std::vector<std::string>{"flush","reload","apply","flush","flush"} && helen::SessionIniOverlay::ReadBytes(original)==before);
    const NativeEventPacket restore(31,2,1,std::array<double,14>{63,0,1,1,73,64,2,0,0,1,64,64,2,1});
    const auto restored=operation.Execute(restore,std::array<double,8>{10,0,0,1,64,64,2,1});
    Require(std::ranges::equal(restored.Values(),std::array<double,7>{0,0,1,64,64,2,1}) && Applies==2);
    Trace.clear();
    const NativeEventPacket unchanged(31,3,1,std::array<double,14>{63,0,0,1,64,64,2,0,0,1,64,64,2,1});
    const auto same=operation.Execute(unchanged,std::array<double,8>{0,0,0,1,64,64,2,1});
    Require(same.Ticket==3 && Applies==2 && Trace==std::vector<std::string>{"flush"});
    Corrupt=true;
    const NativeEventPacket failure(31,4,1,std::array<double,14>{63,0,0,1,64,64,2,0,1,1,80,64,1,1});
    bool failed=false;
    try { (void)operation.Execute(failure,std::array<double,8>{42,0,1,1,80,64,1,1}); }
    catch (const std::runtime_error&) { failed=true; }
    Require(failed && operation.IsLocked() && Applies==3);
    bool failedReadRejected=false;
    try { (void)transaction->ReadState(); }
    catch (const std::logic_error&) { failedReadRejected=true; }
    Require(failedReadRejected);
    bool failedCatalogRejected=false;
    try { (void)transaction->CaptureCatalog(0); }
    catch (const std::logic_error&) { failedCatalogRejected=true; }
    Require(failedCatalogRejected);
    bool retryRejected=false;
    try { (void)operation.Execute(failure,std::array<double,8>{42,0,1,1,80,64,1,1}); }
    catch (const std::logic_error&) { retryRejected=true; }
    Require(retryRejected && Applies==3 && helen::SessionIniOverlay::ReadBytes(original)==before);
    std::cout<<"OWNED_GRAPHICS_EXECUTION_PASS\n";
}
}
namespace helen::script {
void FullGraphicsTransactionFixture::Run(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,
    const X86RendererVsync& vsync,const X86DisplayApplication& display,std::int32_t& viewportCount,const std::map<std::string,std::string>& displayAssets,
    const std::filesystem::path& definitions) {
    const auto repository=std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    const auto root=repository/"output"/("graphics-transaction-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    Require(std::filesystem::create_directory(root) && std::filesystem::create_directory(root/"Config"));
    const auto original=root/"Config/Engine.ini";
    const std::string originalBytes="[Fixture]\nFull=0\nVsync=0\nSamples=1\nWidth=64\nHeight=64\nScalar=1\nAux=1\nGuard=99\n";
    { std::ofstream file(original,std::ios::binary); file<<originalBytes; file.close(); Require(!file.fail()); }
    std::wstring rootText=root.wstring();
    tests::CountedStringFixture rootObject(rootText.data(),static_cast<std::int32_t>(rootText.size()+1),static_cast<std::int32_t>(rootText.size()+1));
    rootObject.Prefix=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)); RootOwner=&rootObject;
    const auto userRoot=X86CountedWideStringBinding::Parse("{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&RootOwner))+
        "},\"dataOffset\":4,\"maximumCount\":32768,\"vtable\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Table))+
        ",\"entries\":[{\"offset\":0,\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Method))+"}]}}");
    const auto mapping=EngineConfigFileBinding::Parse(R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    const std::string getter=Code(reinterpret_cast<std::uintptr_t>(&Getter));
    const auto access=X86ConfigCacheAccess::Parse("{\"cache\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&CacheOwner))+
        "},\"filename\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Filename))+",\"capacity\":32},\"getBoolean\":"+getter+
        ",\"getInteger\":"+getter+",\"findFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Find))+",\"readFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Reload))+
        ",\"ownerThread\":"+EngineThreadFixture::Json()+"}");
    helen::FileWriteRoutingService routing(root/"cache",root); DWORD error=0;
    Require(routing.Initialize({{"fixture",original,helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}},error));
    helen::SessionIniOverlay overlay(routing,original); Redirected=overlay.RequirePath();
    const X86SessionConfig session(access,userRoot,mapping,overlay);
    const auto payload=Payload(reinterpret_cast<std::uintptr_t>(Settings.data()+1),R"({"byteSize":24,"fields":[{"id":0,"offset":0,"writable":true},{"id":1,"offset":4,"writable":true},{"id":2,"offset":8,"writable":true},{"id":3,"offset":12,"writable":true},{"id":4,"offset":16,"writable":true},{"id":63,"offset":20,"writable":false}]})");
    const auto mirrors=Payload(reinterpret_cast<std::uintptr_t>(Mirrors.data()),R"({"byteSize":20,"fields":[{"id":0,"offset":0,"writable":false},{"id":1,"offset":4,"writable":false},{"id":2,"offset":8,"writable":false},{"id":3,"offset":12,"writable":false},{"id":4,"offset":16,"writable":false}]})");
    const auto control=Payload(reinterpret_cast<std::uintptr_t>(&Control),R"({"byteSize":4,"fields":[{"id":0,"offset":0,"writable":false}]})");
    const auto scalar=X86OwnerInt32Binding::Parse("{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+
        "},\"evidence\":"+Code(reinterpret_cast<std::uintptr_t>(&Method))+",\"offset\":4,\"minimum\":0,\"maximum\":2}",EngineThreadFixture::Binding());
    const auto nativeApply=X86NoSavePayloadApply::Parse("{\"entry\":"+Code(reinterpret_cast<std::uintptr_t>(&Apply))+
        ",\"receiver\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()))+",\"byteSize\":28},\"payloadBytes\":24}",EngineThreadFixture::Binding());
    const X86PayloadApplication application(nativeApply,payload,control,0,mirrors,31);
    const X86RenderingFlush rendering(MainImageCodeBinding::Parse(Code(reinterpret_cast<std::uintptr_t>(&Flush))),EngineThreadFixture::Binding());
    const auto grantJson=helen::JsonParser::Parse(R"({"kind":"session-ini","route":"fixture","allowedMask":63,"fields":[
        {"section":"Fixture","key":"Full","minimum":0,"maximum":1,"format":"integer"},
        {"section":"Fixture","key":"Vsync","minimum":0,"maximum":1,"format":"integer"},
        {"section":"Fixture","key":"Samples","minimum":1,"maximum":16,"format":"integer"},
        {"section":"Fixture","key":"Width","minimum":1,"maximum":2147483647,"format":"integer"},
        {"section":"Fixture","key":"Height","minimum":1,"maximum":2147483647,"format":"integer"},
        {"section":"Fixture","key":"Scalar","minimum":0,"maximum":2,"format":"integer"},
        {"section":"Fixture","key":"Aux","minimum":0,"maximum":2,"format":"integer"}]})");
    Require(static_cast<bool>(grantJson)); const LiveIniGrant grant(*grantJson);
    const auto codec=NumericStateCodec::Parse(R"({"fields":[{"minimum":0,"maximum":1},{"minimum":0,"maximum":1},{"minimum":1,"maximum":16},{"minimum":1,"maximum":2147483647},{"minimum":1,"maximum":2147483647},{"minimum":0,"maximum":2}]})");
    const auto projection=NumericStateProjection::Parse(R"({"observationCount":6,"fields":[{"observation":0},{"observation":1},{"payload":2},{"observation":3},{"observation":4},{"observation":2},{"observation":5}]})",payload.Layout);
    const X86GraphicsCapture capture(payload,viewport,renderer,vsync,scalar,access.Reader,grant.Fields[6],projection);
    const std::vector<ConfigPayloadField> beforeGuards{ConfigPayloadField(IniNumericBinding(L"Fixture",L"Guard",0,100,IniNumberFormat::Integer),63)};
    auto reloadGuards=beforeGuards;
    for (std::uint32_t field : {0u,3u,4u}) { reloadGuards.emplace_back(grant.Fields[field],field); }
    const X86SessionPayloadApply settings(session,access.Reader,payload,application,scalar,rendering,grant,5,31,beforeGuards,reloadGuards);
    const auto policy=GraphicsTransactionPolicy::Parse(R"({"eventId":31,"payloadMask":31,"derivedTriggers":0,"fullscreenField":0,"vsyncField":1,"samplesField":2,"scalarField":5,"widthField":3,"heightField":4})",grant);
    X86GraphicsTransaction transaction(capture,session,settings,display,rendering,payload,codec,policy);
    VerifiedOwnerOperation operation(transaction);
    bool noPublication=false;
    try { (void)transaction.PublishedState(); } catch (const std::logic_error&) { noPublication=true; }
    Require(noPublication);
    const NativeEventPacket stale(31,1,1,std::array<double,14>{63,0,0,1,65,64,1,0,1,1,73,64,2,1});
    bool staleRejected=false;
    try { operation.Execute(stale,std::array<double,8>{42,0,1,1,73,64,2,1}); } catch (const std::runtime_error&) { staleRejected=true; }
    Require(staleRejected && !operation.IsLocked() && Applies==0 && Trace==std::vector<std::string>{"flush"} &&
        helen::SessionIniOverlay::ReadBytes(Redirected)==originalBytes);
    Trace.clear();
    const NativeEventPacket request(31,1,1,std::array<double,14>{63,0,0,1,64,64,1,0,1,1,73,64,2,1});
    const auto transported=operation.Execute(request,std::array<double,8>{42,0,1,1,73,64,2,1});
    Require(transported.EventId==31 && transported.Ticket==1 && transported.Generation==request.Generation &&
        std::ranges::equal(transported.Values(),std::array<double,7>{0,1,1,73,64,2,1}));
    const auto published=transaction.PublishedState();
    Require(published.Ticket==1 && std::vector<double>(published.Values().begin(),published.Values().end())==std::vector<double>{0,1,1,73,64,2,1});
    Require(!operation.IsLocked() && Applies==1 && Trace==std::vector<std::string>{"flush","reload","apply","flush"});
    const NativeEventPacket unchanged(31,2,1,std::array<double,14>{63,0,1,1,73,64,2,0,1,1,73,64,2,1});
    operation.Execute(unchanged,std::array<double,8>{0,0,1,1,73,64,2,1});
    Require(!operation.IsLocked() && Applies==1 && transaction.PublishedState().Ticket==2 &&
        Trace==std::vector<std::string>{"flush","reload","apply","flush","flush"});
    Corrupt=true;
    const NativeEventPacket failing(31,3,1,std::array<double,14>{63,0,1,1,73,64,2,0,0,1,80,64,1,1});
    bool failed=false;
    try { operation.Execute(failing,std::array<double,8>{42,0,0,1,80,64,1,1}); } catch (const std::runtime_error&) { failed=true; }
    Require(failed && operation.IsLocked() && Applies==2 && transaction.PublishedState().Ticket==2);
    Require(viewport.Capture().Width==73 && vsync.ReadEnabled(renderer.Capture()));
    bool retry=false;
    try { operation.Execute(failing,std::array<double,8>{42,0,0,1,80,64,1,1}); } catch (const std::logic_error&) { retry=true; }
    Require(retry && Applies==2 && helen::SessionIniOverlay::ReadBytes(original)==originalBytes);
    const auto currentViewport=viewport.Capture();
    display.Apply(currentViewport,renderer.CaptureForViewport(viewport,currentViewport),D3d9DisplayRequest(64,64,0,false,1,true,false));
    RunOwned(root,viewportCount,displayAssets,renderer.EnumerateFullscreenModes(renderer.Capture()),viewport.Capture().Object.Window.Window);
    RootOwner=nullptr;
#if defined(HELEN_TEST_BATMAN_GRAPHICS_WORKER)
    BatmanGraphicsWorkerFixture::Run(root,definitions,displayAssets);
#else
    (void)definitions;
#endif
    std::cout<<"FULL_GRAPHICS_TRANSACTION_PASS "<<root.string()<<'\n';
}
}
