#pragma once
#include "NumericMenuFixture.h"
#include "RuntimeGraphicsScene.h"
#include "RuntimeGraphicsDisplay.h"
#include <span>
#include <string>

/** @brief Actual main-image shared hook entry; owned calls must be diverted into the normal runtime. */
extern "C" __declspec(dllexport) void __fastcall HelenMenuCallProbe(void*,void*,void*,const char*,const void*,unsigned);
/** @brief Invokes the actual staged subtitle blob in a retail-compatible fixture frame. */
extern "C" float __cdecl HelenSubtitleScaleValue();
/** @brief Drives the complete Batman numeric graphics contract through the normal DLL's installed inline menu bridge. */
class RuntimeGraphicsMenuChecks final {
public:
    /** @brief Exercises all three packs together, including persistent subtitle state and file-open video suppression. */
    static void RunCombined(const std::filesystem::path& gameRoot) {
        if (HelenSubtitleScaleValue()!=2 || Call("Helen_SubtitleRead",{})!=2) { throw std::runtime_error("Combined subtitle saved-state initialization failed"); }
        Run(gameRoot);
        const std::array<double,7> states{0,1,2,3,4,5,2};
        const std::array<double,7> scales{1,1.5,2,4,6,8,2};
        for (std::size_t index=0; index<states.size(); ++index) {
            if (Call("Helen_SubtitleChange",std::span<const double>(&states[index],1))!=0) { throw std::runtime_error("Combined subtitle event rejected"); }
            Wait("batman.subtitle.live");
            if (Call("Helen_SubtitleStatus",{})!=2 || Call("Helen_SubtitleRead",{})!=scales[index] || HelenSubtitleScaleValue()!=scales[index]) {
                throw std::runtime_error("Combined subtitle menu/blob readback failed");
            }
            const auto ini=gameRoot/"Config/Subtitle.ini";
            if (GetPrivateProfileIntW(L"Engine.HUD",L"ConsoleFontSize",-1,ini.c_str())!=static_cast<unsigned>(states[index]+5)) {
                throw std::runtime_error("Combined subtitle persistent INI differs");
            }
        }
        for (const wchar_t* name : {L"baa_logo_run_v5_h264.bik",L"Legal.bik",L"Legalus.bik",L"nvidia.bik",L"utlogo.bik"}) {
            const auto path=gameRoot/L"BmGame"/L"Movies"/name;
            const HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if (file!=INVALID_HANDLE_VALUE) { CloseHandle(file); throw std::runtime_error("Combined skip pack exposed a startup video"); }
            if (GetLastError()!=ERROR_FILE_NOT_FOUND) { throw std::runtime_error("Combined video refusal was not missing-file policy"); }
        }
        const auto unrelated=gameRoot/L"BmGame"/L"Movies"/L"unrelated.bik";
        const HANDLE allowed=CreateFileW(unrelated.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (allowed==INVALID_HANDLE_VALUE) { throw std::runtime_error("Combined skip pack suppressed an unrelated movie"); }
        if (!CloseHandle(allowed)) { throw std::runtime_error("Combined unrelated movie handle did not close"); }
        Run(gameRoot);
    }
    /** @brief Retains native scene and hidden device for apply/restore; only the outer runner checks unredirected original bytes. */
    static void Run(const std::filesystem::path& gameRoot,bool fullscreen=false) {
        const auto cache=gameRoot/"Binaries/helengamehook/cache";
        std::filesystem::path overlay;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(cache)) {
            if (entry.is_regular_file() && entry.path().filename()==L"route_0.dat") {
                if (!overlay.empty()) { throw std::runtime_error("Graphics fixture has multiple session overlays"); }
                overlay=entry.path();
            }
        }
        if (overlay.empty()) { throw std::runtime_error("Graphics runtime did not initialize its session overlay"); }
        RuntimeGraphicsScene::Initialize(gameRoot,overlay);
        try { RuntimeGraphicsDisplay::Run(fullscreen ? ExerciseFullscreen : Exercise); }
        catch (...) { RuntimeGraphicsScene::Close(); throw; }
        RuntimeGraphicsScene::Close();
    }
private:
    /** @brief Encodes real retail-sized primitive records and checks that owned names never reach the original vtable method. */
    static double Call(const char* name,std::span<const double> values) {
        if (values.size()>30) { throw std::invalid_argument("Graphics fixture argument budget exceeded"); }
        NumericMenuFixture handler;
        std::array<std::byte,2540> movie{};
        std::array<std::byte,480> arguments{};
        for (std::size_t index=0; index<values.size(); ++index) {
            arguments[index*16]=std::byte{3}; std::memcpy(arguments.data()+index*16+8,&values[index],8);
        }
        HelenMenuCallProbe(&handler,nullptr,movie.data(),name,arguments.data(),static_cast<unsigned>(values.size()));
        double result=0; std::memcpy(&result,movie.data()+2528,8);
        if (handler.Calls!=0 || movie[2524]!=std::byte{3}) { throw std::runtime_error("Normal DLL did not handle the full graphics menu ABI"); }
        return result;
    }
    /** @brief Waits only inside the test while dispatching the runtime's actual owner-thread messages. */
    static void Wait(const char* profile="batman.graphics.live") {
        using Notification=HANDLE (__stdcall*)(const char*);
        const auto notification=reinterpret_cast<Notification>(GetProcAddress(GetModuleHandleW(L"HelenGameHook.dll"),"HelenLiveCompletionEventA"));
        if (!notification) { throw std::runtime_error("Normal graphics completion export absent"); }
        const HANDLE completion=notification(profile);
        if (!completion) { throw std::runtime_error("Normal graphics completion handle absent"); }
        const ULONGLONG deadline=GetTickCount64()+5000;
        for (;;) {
            const ULONGLONG now=GetTickCount64();
            if (now>=deadline) { throw std::runtime_error("Normal graphics transaction timed out"); }
            const DWORD result=MsgWaitForMultipleObjects(1,&completion,FALSE,static_cast<DWORD>(deadline-now),QS_ALLINPUT);
            if (result==WAIT_OBJECT_0) { return; }
            if (result!=WAIT_OBJECT_0+1) { throw std::runtime_error("Normal graphics transaction wait failed"); }
            MSG message;
            while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&message); DispatchMessageW(&message); }
        }
    }
    /** @brief Checks every independently normalized native field through its real approved menu callback. */
    static void ReadState(std::span<const double> expected) {
        for (std::size_t field=0; field<expected.size(); ++field) {
            const std::string name="Helen_GraphicsRead_"+std::to_string(field);
            if (Call(name.c_str(),{})!=expected[field]) { throw std::runtime_error("Normal graphics readback differs at field "+std::to_string(field)); }
        }
    }
    /** @brief Submits a complete baseline/draft pair and verifies completion before independent native-state checks. */
    static void Submit(const std::array<double,15>& before,const std::array<double,15>& after) {
        std::array<double,30> request{};
        request[0]=14335;
        for (std::size_t field=0; field<14; ++field) { request[1+field]=before[field]; request[15+field]=after[field]; }
        request[29]=before[14];
        RuntimeGraphicsDisplay::QueueDraw();
        if (Call("Helen_GraphicsApply",request)!=0) { throw std::runtime_error("Normal graphics effect request rejected"); }
        Wait();
        if (Call("Helen_GraphicsStatus",{})!=2) { throw std::runtime_error("Normal graphics effect application failed"); }
        ReadState(after);
        RuntimeGraphicsDisplay::Verify(static_cast<unsigned>(after[12]),static_cast<unsigned>(after[13]),after[1]==1,after[0]==1);
    }
    /** @brief Detects a lost fullscreen flag or failed reset by reading the real driver before restoring the original windowed state. */
    static void ExerciseFullscreen() {
        const std::array<double,15> baseline{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0};
        const std::array<int,15> rawBaseline{0,0,1,0,0,0,0,0,1,0,1,0,64,64,0};
        ReadState(baseline);
        const SIZE mode=RuntimeGraphicsDisplay::FullscreenSize();
        auto target=baseline; target[0]=1; target[12]=mode.cx; target[13]=mode.cy;
        auto rawTarget=rawBaseline; rawTarget[0]=1; rawTarget[12]=mode.cx; rawTarget[13]=mode.cy;
        Submit(baseline,target);
        RuntimeGraphicsScene::Verify(rawTarget,1);
        Submit(target,baseline);
        RuntimeGraphicsScene::Verify(rawBaseline,2);
    }
    /** @brief Applies/restores effects, PhysX, windowed dimensions, VSync and samples with literal raw-ABI expectations. */
    static void ExerciseRemainingEffects() {
        const std::array<double,15> baseline{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0};
        const std::array<int,15> rawBaseline{0,0,1,0,0,0,0,0,1,0,1,0,64,64,0};
        unsigned applies=2;
        for (const std::size_t field : {4u,5u,6u,7u,8u,9u,10u,12u,13u,1u,2u}) {
            auto enabled=baseline;
            auto rawEnabled=rawBaseline;
            enabled[field]=field==10 ? 2 : field==12 ? 73 : field==13 ? 80 : 1;
            rawEnabled[field]=field==8 ? 0 : field==2 ? 2 : static_cast<int>(enabled[field]);
            enabled[14]=field==9 ? 2 : field>=3 && field<=8 ? 1 : 0;
            rawEnabled[14]=static_cast<int>(enabled[14]);
            Submit(baseline,enabled);
            RuntimeGraphicsScene::Verify(rawEnabled,++applies);
            Submit(enabled,baseline);
            RuntimeGraphicsScene::Verify(rawBaseline,++applies);
        }
    }
    /** @brief Applies and restores twelve settings through the unchanged handler and checks every raw engine value. */
    static void Exercise() {
        ReadState(std::array<double,15>{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0});
        RuntimeGraphicsScene::Verify(std::array<int,15>{0,0,1,0,0,0,0,0,1,0,1,0,64,64,0},0);
        const std::array<double,30> enable{14335,0,0,0,0,0,0,0,0,0,0,1,0,64,64,0,0,0,1,0,0,0,0,0,0,1,0,64,64,0};
        if (Call("Helen_GraphicsApply",enable)!=0) { throw std::runtime_error("Normal graphics Apply was not accepted"); }
        Wait();
        const double applied=Call("Helen_GraphicsStatus",{});
        if (applied!=2) { throw std::runtime_error("Normal graphics Apply failed with status "+std::to_string(applied)); }
        ReadState(std::array<double,15>{0,0,0,1,0,0,0,0,0,0,1,0,64,64,1});
        RuntimeGraphicsScene::Verify(std::array<int,15>{0,0,1,1,0,0,0,0,1,0,1,0,64,64,1},1);
        const std::array<double,30> restore{14335,0,0,0,1,0,0,0,0,0,0,1,0,64,64,0,0,0,0,0,0,0,0,0,0,1,0,64,64,1};
        if (Call("Helen_GraphicsApply",restore)!=0) { throw std::runtime_error("Normal graphics restore was not accepted"); }
        Wait();
        if (Call("Helen_GraphicsStatus",{})!=2) { throw std::runtime_error("Normal graphics restore failed"); }
        ReadState(std::array<double,15>{0,0,0,0,0,0,0,0,0,0,1,0,64,64,0});
        RuntimeGraphicsScene::Verify(std::array<int,15>{0,0,1,0,0,0,0,0,1,0,1,0,64,64,0},2);
        ExerciseRemainingEffects();
    }
};
