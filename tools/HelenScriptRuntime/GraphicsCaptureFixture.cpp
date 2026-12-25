#include "GraphicsCaptureFixture.h"
#include "X86GraphicsCapture.h"
#include "EngineThreadFixture.h"
#include "FullStateIniProposal.h"
#include "NumericStateCodec.h"
#include <HelenHook/JsonParser.h>
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
/** @brief Full owned settings payload is ordinary main-image writable data. */
std::array<std::byte,684> Payload;
/** @brief Stable owned scalar receiver and preserved header. */
std::array<std::int32_t,2> Scalar{99,2};
/** @brief Main-image owner slot supplies the same identity checks used by the real scalar binding. */
void* ScalarOwner = Scalar.data();
/** @brief Owned cache receiver, never a game address. */
int Cache = 2;
/** @brief Stable main-image cache slot passed through the native pointer resolver. */
void* CacheOwner = &Cache;
/** @brief Selects deliberate capture-time corruption for refusal tests only. */
int Corruption = 0;
/** @brief Counts actual fixed-ABI cache calls to distinguish changed readback from its baseline. */
int GetterCalls = 0;
/** @brief Keeps fixture assertions active in optimized builds. */
void Require(bool condition) { if (!condition) { throw std::runtime_error("Composed graphics capture fixture failed"); } }
/** @brief Computes checked fixture-only relative addresses without allowing arbitrary process sources. */
std::string Rva(std::uintptr_t address) {
    return std::to_string(address-reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)));
}
/** @brief Describes exact compiled fixture evidence; caller already owns the referenced code. */
std::string Code(std::uintptr_t address) {
    std::array<unsigned char,16> bytes;
    std::memcpy(bytes.data(),reinterpret_cast<const void*>(address),bytes.size());
    std::string hex;
    for (unsigned char value : bytes) { hex += "0123456789abcdef"[value>>4]; hex += "0123456789abcdef"[value&15]; }
    return "{\"rva\":"+Rva(address)+",\"expectedBytes\":\""+hex+"\"}";
}
/** @brief Evidence for the scalar offset; never called by production capture. */
__declspec(noinline) int Evidence() { return Scalar[1]; }
/** @brief Real fixture callee implements the fixed getter ABI and controlled mutation during capture. */
__declspec(noinline) int __fastcall Getter(void* receiver,void*,const wchar_t* section,const wchar_t* key,int* output,const wchar_t* file) {
    Require(receiver==&Cache && std::wstring(section)==L"Fixture" && std::wstring(key)==L"Auxiliary" && std::wstring(file)==L"fixture.ini");
    ++GetterCalls;
    if (Corruption==1) { Payload[40]=std::byte{1}; }
    if (Corruption==2) { ScalarOwner=nullptr; }
    if (Corruption==4) { return 0; }
    *output = Corruption==3 && GetterCalls>1 ? 1 : (Corruption==5 ? 3 : 2);
    return 1;
}
}
namespace helen::script {
void GraphicsCaptureFixture::Run(const X86ViewportBinding& viewport,const X86RendererBinding& renderer,const X86RendererVsync& vsync,
    const std::string& payloadLayout,const std::string& projectionJson,const std::string& codecJson,const std::string& fieldsJson) {
    Payload.fill(std::byte{0});
    for (std::size_t offset : {584u,96u}) { const std::int32_t value=1; std::memcpy(Payload.data()+offset,&value,4); }
    const auto payload = MainImagePayloadBinding::Parse("{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(Payload.data()))+"}",
        Int32PayloadLayout::Parse(payloadLayout),EngineThreadFixture::Binding());
    const auto scalar = X86OwnerInt32Binding::Parse("{\"owner\":{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&ScalarOwner))+
        "},\"evidence\":"+Code(reinterpret_cast<std::uintptr_t>(&Evidence))+",\"offset\":4,\"minimum\":0,\"maximum\":2}",EngineThreadFixture::Binding());
    const X86ConfigCacheReader cache(MainImageCodeBinding::Parse(Code(reinterpret_cast<std::uintptr_t>(&Getter))),
        MainImageCodeBinding::Parse(Code(reinterpret_cast<std::uintptr_t>(&Getter))),
        X86MainImagePointerBinding::Parse("{\"rva\":"+Rva(reinterpret_cast<std::uintptr_t>(&CacheOwner))+"}"),EngineThreadFixture::Binding());
    const IniNumericBinding field(L"Fixture",L"Auxiliary",0,2,IniNumberFormat::Integer);
    const auto projection = NumericStateProjection::Parse(projectionJson,payload.Layout);
    const X86GraphicsCapture capture(payload,viewport,renderer,vsync,scalar,cache,field,projection);
    const auto baseline = capture.Capture(L"fixture.ini");
    Require(baseline.Values==std::vector<double>{0,0,1,0,0,0,0,0,1,0,2,0,64,64,2});
    Require(baseline.Payload==std::vector<std::byte>(Payload.begin(),Payload.end()) && baseline.Scalar.Value==2);
    viewport.RequireSameDisplay(baseline.Viewport);
    renderer.RequireIdentity(baseline.Renderer);
    cache.RequireIdentity(baseline.Cache);
    const auto codec = NumericStateCodec::Parse(codecJson);
    const auto fields = helen::JsonParser::Parse(fieldsJson);
    Require(static_cast<bool>(fields));
    const LiveIniGrant grant(*fields);
    const FullStateIniProposal validator(grant);
    const std::array<double,30> request{14335,
        0,0,0,0,0,0,0,0,0,0,2,0,64,64,
        0,0,0,0,1,0,0,0,0,0,2,0,64,64,2};
    const std::array<double,16> proposal{16400,0,0,1,0,1,0,0,0,1,0,2,0,64,64,1};
    const auto edits = validator.BuildFromRequest(codec,baseline.Values,request,proposal,1016);
    Require(edits.size()==2 && edits[0].Key==L"DynamicShadows" && edits[0].Value==L"True" &&
        edits[1].Key==L"DetailMode" && edits[1].Value==L"1");
    auto staleRequest = request; staleRequest[29]=1;
    bool staleAuxiliary = false;
    try { (void)validator.BuildFromRequest(codec,baseline.Values,staleRequest,proposal,1016); }
    catch (const std::runtime_error&) { staleAuxiliary=true; }
    Require(staleAuxiliary);
    for (int mode : {1,2,3,4,5}) {
        Corruption=mode; GetterCalls=0;
        bool rejected=false;
        try { (void)capture.Capture(L"fixture.ini"); } catch (const std::exception&) { rejected=true; }
        Payload[40]=std::byte{0}; ScalarOwner=Scalar.data();
        Require(rejected);
    }
    Corruption=0; GetterCalls=0;
    Require(capture.Capture(L"fixture.ini").Values==baseline.Values);
    std::cout<<"X86_GRAPHICS_CAPTURE_PASS\n";
}
}
