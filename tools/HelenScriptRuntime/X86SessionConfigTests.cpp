#include "X86SessionConfig.h"
#include "CountedStringFixture.h"
#include "EngineThreadFixture.h"
#include "SessionConfigTransactionFixture.h"
#include "VerifiedOwnerOperation.h"
#include "X86SessionPayloadApply.h"
#include <HelenHook/JsonParser.h>
#include <windows.h>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Engine-style logical filename held in the fixture image. */
wchar_t Filename[32]=L"../Game/Engine.ini";
/** @brief Owned counted-string object is installed only while its storage is alive. */
void* RootOwner=nullptr;
/** @brief Owned cache value models a required cached integer. */
int Cached=0;
/** @brief Native image slot supplies the fixture cache receiver. */
void* CacheOwner=&Cached;
/** @brief Redirected file loaded only by the fixture's fixed reload ABI. */
std::filesystem::path Redirected;
/** @brief Getter entry count proves validation does not invent cache readback. */
unsigned Reads=0;
/** @brief Owned receiver header and one settings integer used by the fixed no-save Apply fixture. */
std::array<std::int32_t,3> Settings{17,1,99};
/** @brief Independent fixture renderer mirror receives the applied integer. */
std::int32_t Mirror=1;
/** @brief Zero grants game-owned settings control in the fixture. */
std::int32_t Control=0;
/** @brief Owner-bound fixture scalar and preserved object header. */
std::array<std::int32_t,2> Scalar{19,1};
/** @brief Required main-image scalar owner slot. */
void* ScalarOwner=Scalar.data();
/** @brief Counts native Apply entries, proving guard failures occur before that call. */
unsigned Applies=0;
/** @brief Counts synchronous native rendering barriers. */
unsigned Flushes=0;
/** @brief Enables corruption of owned mirror data after an otherwise successful Apply. */
bool CorruptMirror=false;
/** @brief Required unselected cache/payload guard value remains independent from the selected setting. */
int Guard=99;
/** @brief Simulates an incompatible unselected cache value appearing during reload. */
bool CorruptGuard=false;
/** @brief Immutable fixture type evidence; never called. */
__declspec(noinline) int Method() { return 17; }
/** @brief Exact compiled evidence for the owned scalar field; never invoked by the binding. */
__declspec(noinline) int ScalarEvidence() { return Scalar[1]; }
/** @brief Read-only fixture table establishes counted-string owner type. */
int (*const Table[])()={&Method};
/** @brief Keeps assertions active in optimized fixture builds. */
void Require(bool condition) { if (!condition) { throw std::runtime_error("Session config fixture failed"); } }
/** @brief Fixture-only relative address formatting; no worker controls these addresses. */
std::string Rva(std::uintptr_t address) { return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))); }
/** @brief Describes actual compiled fixture ABI entries without patching executable memory. */
std::string Code(std::uintptr_t address) {
    std::array<unsigned char,16> bytes;
    std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex+="0123456789abcdef"[value>>4]; hex+="0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Fixed no-save ABI updates complete owned settings and mirror storage only after reload and scalar update. */
__declspec(noinline) void __fastcall ApplySettings(void* receiver,void*,const void* bytes,int save) {
    ++Applies;
    std::int32_t value;
    std::memcpy(&value,bytes,sizeof(value));
    Require(receiver==Settings.data() && save==0 && Cached==value && Scalar[1]==value);
    std::memcpy(Settings.data()+1,bytes,8); Mirror=CorruptMirror ? 0 : value;
}
/** @brief Real cdecl barrier fixture records invocation without emulating a settings write. */
__declspec(noinline) void __cdecl Flush() { Require(Applies==Flushes+1); ++Flushes; }
/** @brief Builds one-field layout metadata with explicit access permission. */
std::string Layout(bool writable) {
    return std::string("{\"byteSize\":4,\"fields\":[{\"id\":0,\"offset\":0,\"writable\":")+(writable ? "true" : "false")+"}]}";
}
/** @brief Binds owned main-image integer storage without exposing a raw pointer to the tested service. */
helen::script::MainImagePayloadBinding PayloadBinding(std::int32_t& field,bool writable) {
    return helen::script::MainImagePayloadBinding::Parse("{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&field))+"}",
        helen::script::Int32PayloadLayout::Parse(Layout(writable)),helen::script::EngineThreadFixture::Binding());
}
/** @brief Executes the production reader's fixed ABI against required fixture cache state. */
__declspec(noinline) int __fastcall Getter(void* receiver,void*,const wchar_t* section,const wchar_t* key,int* output,const wchar_t* filename) {
    Require(receiver==&Cached && std::wstring(section)==L"Fixture" && std::wstring(filename)==Filename);
    const std::wstring name(key);
    Require(name==L"Value" || name==L"Guard");
    ++Reads; *output=name==L"Guard" ? Guard : Cached; return 1;
}
/** @brief Fixed find-existing ABI refuses creation and returns only the owned fixture cache. */
__declspec(noinline) void* __fastcall Find(void* receiver,void*,const wchar_t* filename,int create) {
    Require(receiver==&Cached && std::wstring(filename)==Filename && create==0); return &Cached;
}
/** @brief Fixed reload ABI reads the actual redirected fixture copy, never the original. */
__declspec(noinline) void __fastcall Reload(void* receiver,void*,const wchar_t* filename) {
    Require(receiver==&Cached && std::wstring(filename)==Filename);
    const UINT value=GetPrivateProfileIntW(L"Fixture",L"Value",-1,Redirected.c_str());
    Require(value<=4); Cached=static_cast<int>(value);
    if (CorruptGuard) { Guard=98; }
}
/** @brief Builds exact native access metadata for owned cache/string slots and actual fixture code. */
std::string Access() {
    const auto getter=Code(reinterpret_cast<std::uintptr_t>(&Getter));
    return "{\"cache\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&CacheOwner))+"},\"filename\":{\"rva\":"+
        Rva(reinterpret_cast<std::uintptr_t>(Filename))+",\"capacity\":32},\"getBoolean\":"+getter+",\"getInteger\":"+getter+
        ",\"findFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Find))+",\"readFile\":"+Code(reinterpret_cast<std::uintptr_t>(&Reload))+
        ",\"ownerThread\":"+helen::script::EngineThreadFixture::Json()+"}";
}
/** @brief Exercises authorized capture, real redirected staging, actual fixed-ABI reload and identity-bound verification. */
void Run(const std::filesystem::path& root) {
    using namespace helen::script;
    const auto repository=std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    Require(root.parent_path()==repository/"output" && std::filesystem::create_directory(root));
    Require(std::filesystem::create_directory(root/"Config"));
    const auto original=root/"Config/Engine.ini";
    { std::ofstream file(original); file<<"[Fixture]\nValue=0\nPreserved=yes\n"; file.close(); Require(!file.fail()); }
    EngineThreadFixture::ThreadId=GetCurrentThreadId(); EngineThreadFixture::Initialized=1;
    std::wstring rootText=root.wstring();
    tests::CountedStringFixture object(rootText.data(),static_cast<std::int32_t>(rootText.size()+1),static_cast<std::int32_t>(rootText.size()+1));
    object.Prefix=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Table)); RootOwner=&object;
    const auto userRoot=X86CountedWideStringBinding::Parse("{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&RootOwner))+
        "},\"dataOffset\":4,\"maximumCount\":32768,\"vtable\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Table))+
        ",\"entries\":[{\"offset\":0,\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Method))+"}]}}");
    const auto mapping=EngineConfigFileBinding::Parse(R"({"logicalName":"../Game/Engine.ini","relativePath":"Config/Engine.ini"})");
    const auto access=X86ConfigCacheAccess::Parse(Access());
    helen::FileWriteRoutingService routing(root/"cache",root);
    DWORD error=0;
    Require(routing.Initialize({{"fixture",original,helen::FileWritePolicy::Redirect,helen::FileReadPolicy::Redirected}},error));
    helen::SessionIniOverlay overlay(routing,original);
    Redirected=overlay.RequirePath();
    const X86SessionConfig session(access,userRoot,mapping,overlay);
    const auto baseline=session.Capture();
    Require(baseline.Filename==Filename && Reads==0);
    const std::array<helen::IniValueEdit,1> edits{helen::IniValueEdit(L"Fixture",L"Value",L"1")};
    Filename[0]=L'x';
    bool moved=false;
    try { session.Stage(baseline,edits); } catch (const std::runtime_error&) { moved=true; }
    Filename[0]=L'.'; Require(moved && Cached==0);
    session.Stage(baseline,edits);
    Require(Cached==0 && GetPrivateProfileIntW(L"Fixture",L"Value",-1,original.c_str())==0 && GetPrivateProfileIntW(L"Fixture",L"Value",-1,Redirected.c_str())==1);
    const std::array<IniNumericBinding,1> fields{{{L"Fixture",L"Value",0,4,IniNumberFormat::Integer}}};
    bool notReloaded=false;
    try { session.VerifySelected(baseline,fields,std::array<double,1>{1},1); } catch (const std::runtime_error&) { notReloaded=true; }
    Require(notReloaded);
    session.Reload(baseline);
    session.VerifySelected(baseline,fields,std::array<double,1>{1},1);
    Require(Cached==1);
    const unsigned before=Reads;
    bool invalidMask=false;
    try { session.VerifySelected(baseline,fields,std::array<double,1>{1},2); } catch (const std::invalid_argument&) { invalidMask=true; }
    Require(invalidMask && Reads==before);
    int replacement=1; CacheOwner=&replacement;
    bool replaced=false;
    try { session.Reload(baseline); } catch (const std::runtime_error&) { replaced=true; }
    CacheOwner=&Cached; Require(replaced);
    const X86SessionConfig foreign(access,userRoot,mapping,overlay);
    bool foreignSnapshot=false;
    try { foreign.Reload(baseline); } catch (const std::invalid_argument&) { foreignSnapshot=true; }
    Require(foreignSnapshot);
    const auto payload=MainImagePayloadBinding::Parse("{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&Settings[1]))+"}",
        Int32PayloadLayout::Parse(R"({"byteSize":8,"fields":[{"id":0,"offset":0,"writable":true},{"id":1,"offset":4,"writable":false}]})"),EngineThreadFixture::Binding());
    const auto control=PayloadBinding(Control,false);
    const auto mirrors=PayloadBinding(Mirror,false);
    const auto nativeApply=X86NoSavePayloadApply::Parse("{\"entry\":"+Code(reinterpret_cast<std::uintptr_t>(&ApplySettings))+
        ",\"receiver\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Settings.data()))+",\"byteSize\":12},\"payloadBytes\":8}",EngineThreadFixture::Binding());
    const X86PayloadApplication application(nativeApply,payload,control,0,mirrors,1);
    const auto scalar=X86OwnerInt32Binding::Parse("{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+
        "},\"evidence\":"+Code(reinterpret_cast<std::uintptr_t>(&ScalarEvidence))+",\"offset\":4,\"minimum\":0,\"maximum\":4}",EngineThreadFixture::Binding());
    const X86RenderingFlush flush(MainImageCodeBinding::Parse(Code(reinterpret_cast<std::uintptr_t>(&Flush))),EngineThreadFixture::Binding());
    const auto grantJson=helen::JsonParser::Parse(R"({"kind":"session-ini","route":"fixture","allowedMask":1,"fields":[{"section":"Fixture","key":"Value","minimum":0,"maximum":4,"format":"integer"}]})");
    Require(static_cast<bool>(grantJson));
    const LiveIniGrant grant(*grantJson);
    const std::vector<ConfigPayloadField> guards{ConfigPayloadField(fields[0],0),ConfigPayloadField(IniNumericBinding(L"Fixture",L"Guard",0,100,IniNumberFormat::Integer),1)};
    const X86SessionPayloadApply engineApply(session,access.Reader,payload,application,scalar,flush,grant,0,1,guards,guards);
    bool duplicateGuard=false;
    try { (void)X86SessionPayloadApply(session,access.Reader,payload,application,scalar,flush,grant,0,1,guards,
        std::vector<ConfigPayloadField>{guards[0],guards[0]}); } catch (const std::invalid_argument&) { duplicateGuard=true; }
    Require(duplicateGuard);
    const auto engineSession=session.Capture();
    const auto engineBaseline=payload.Capture();
    const auto scalarBaseline=scalar.Capture();
    const std::array<double,1> target{2};
    const auto incoming=payload.Layout.BuildSelected(engineBaseline,target,1);
    auto corruptCopy=incoming; corruptCopy[4]=std::byte{98};
    bool unselectedCopy=false;
    try { engineApply.RequireReady(engineSession,engineBaseline,corruptCopy,scalarBaseline,target,1); }
    catch (const std::invalid_argument&) { unselectedCopy=true; }
    Require(unselectedCopy && Applies==0);
    engineApply.RequireReady(engineSession,engineBaseline,incoming,scalarBaseline,target,1);
    Require(Applies==0 && Flushes==0 && Scalar[1]==1);
    session.Stage(engineSession,std::array<helen::IniValueEdit,1>{helen::IniValueEdit(L"Fixture",L"Value",L"2")});
    engineApply.Apply(engineSession,engineBaseline,incoming,scalarBaseline,target,1);
    Require(Applies==1 && Flushes==1 && Settings[1]==2 && Mirror==2 && Scalar[1]==2);
    Cached=1;
    bool staleGuard=false;
    try { engineApply.RequireReady(engineSession,payload.Capture(),incoming,scalar.Capture(),target,0); }
    catch (const std::runtime_error&) { staleGuard=true; }
    Require(staleGuard && Applies==1);
    Cached=2;
    const auto guardedSession=session.Capture();
    const auto guardedBaseline=payload.Capture();
    const auto guardedScalar=scalar.Capture();
    const std::array<double,1> guardedTarget{3};
    const auto guardedIncoming=payload.Layout.BuildSelected(guardedBaseline,guardedTarget,1);
    session.Stage(guardedSession,std::array<helen::IniValueEdit,1>{helen::IniValueEdit(L"Fixture",L"Value",L"3")});
    CorruptGuard=true;
    bool reloadGuardRefused=false;
    try { engineApply.Apply(guardedSession,guardedBaseline,guardedIncoming,guardedScalar,guardedTarget,1); }
    catch (const std::runtime_error&) { reloadGuardRefused=true; }
    Require(reloadGuardRefused && Applies==1 && Flushes==1 && Settings[1]==2 && Scalar[1]==2);
    CorruptGuard=false; Guard=99; Cached=2;
    const auto mirrorSession=session.Capture();
    session.Stage(mirrorSession,std::array<helen::IniValueEdit,1>{helen::IniValueEdit(L"Fixture",L"Value",L"3")});
    CorruptMirror=true;
    bool mirrorRefused=false;
    try { engineApply.Apply(mirrorSession,guardedBaseline,guardedIncoming,guardedScalar,guardedTarget,1); }
    catch (const std::runtime_error&) { mirrorRefused=true; }
    Require(mirrorRefused && Applies==2 && Flushes==2 && Settings[1]==3 && Scalar[1]==3 && Mirror==0);
    CorruptMirror=false; Settings[1]=2; Scalar[1]=2; Mirror=2; Cached=2;
    tests::SessionConfigTransactionFixture successful(session,Cached,2,false);
    VerifiedOwnerOperation successfulOperation(successful);
    successfulOperation.Execute(NativeEventPacket(31,1,1,std::array<double,1>{2}),std::array<double,1>{2});
    Require(successful.Published && successful.Stages==1 && !successfulOperation.IsLocked() && Cached==2);
    tests::SessionConfigTransactionFixture failing(session,Cached,3,true);
    VerifiedOwnerOperation failingOperation(failing);
    const NativeEventPacket failingRequest(31,2,1,std::array<double,1>{2});
    bool readbackFailure=false;
    try { failingOperation.Execute(failingRequest,std::array<double,1>{3}); } catch (const std::runtime_error&) { readbackFailure=true; }
    Require(readbackFailure && failingOperation.IsLocked() && failing.Stages==1 && !failing.Published);
    bool retryRefused=false;
    try { failingOperation.Execute(failingRequest,std::array<double,1>{3}); } catch (const std::logic_error&) { retryRefused=true; }
    Require(retryRefused && failing.Stages==1 && !failing.Published);
    overlay.VerifyOriginal(baseline.Ini);
    RootOwner=nullptr;
}
}
/** @brief Runs only a fresh repository-local fixture directory and suppresses crash dialogs. */
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    try { Require(argc==2); Run(std::filesystem::absolute(argv[1]).lexically_normal()); std::cout<<"X86_SESSION_CONFIG_PASS\n"; return 0; }
    catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
