#pragma once
#include "NumericMenuFixture.h"
#include <string>

/** @brief Exercises real graphics proposals and owner-message rejection through the DLL without calling game addresses. */
class GraphicsRuntimeChecks final {
public:
    /** @brief Requires two recoverable preflight failures, then a successful unrelated event in the same retained worker. */
    static void Run() {
        const HMODULE runtime=GetModuleHandleW(L"HelenGameHook.dll");
        const auto dispatch=reinterpret_cast<NumericMenuFixture::Dispatch>(GetProcAddress(runtime,"HelenMenuDispatch"));
        using Notification=HANDLE (__stdcall*)(const char*);
        const auto notification=reinterpret_cast<Notification>(GetProcAddress(runtime,"HelenLiveCompletionEventA"));
        if (!dispatch || !notification) { throw std::runtime_error("Graphics fixture requires real DLL callbacks"); }
        const HANDLE completion=notification("neutral.live");
        if (!completion) { throw std::runtime_error("Graphics session notification is unavailable"); }
        // Literal baseline/draft changes VSync only. The worker must return a full 16-value proposal.
        const std::array<double,30> request{2,0,1,0,0,0,0,0,0,0,0,0,0,1920,1080,
            0,0,0,0,0,0,0,0,0,0,0,0,1920,1080,0};
        for (unsigned attempt=0; attempt<2; ++attempt) {
            NumericMenuFixture handler;
            std::array<std::byte,48> movie{};
            std::array<std::byte,480> arguments{};
            for (std::size_t index=0; index<request.size(); ++index) {
                arguments[index*16]=std::byte{3};
                std::memcpy(arguments.data()+index*16+8,&request[index],sizeof(double));
            }
            dispatch(&handler,nullptr,movie.data(),"Helen_ApplyGraphics",arguments.data(),30);
            double status;
            std::memcpy(&status,movie.data()+36,sizeof(status));
            if (movie[32]!=std::byte{3} || status!=0 || handler.Calls!=0) {
                throw std::runtime_error("Real DLL refused the graphics menu request");
            }
            Wait(completion);
            const double actual=NumericMenuFixture::Lifecycle(dispatch,"Helen_Status");
            if (actual!=6) {
                throw std::runtime_error("Graphics preflight did not report recoverable native rejection; status="+std::to_string(actual));
            }
        }
        NumericMenuFixture::Submit(dispatch,"Helen_ChangeFont",3);
        Wait(completion);
        if (NumericMenuFixture::Lifecycle(dispatch,"Helen_Status")!=2) {
            throw std::runtime_error("Graphics rejection poisoned unrelated subtitle application");
        }
    }
private:
    /** @brief Pumps the actual private owner window while waiting on completion; the deadline exists only in this fixture. */
    static void Wait(HANDLE completion) {
        const ULONGLONG deadline=GetTickCount64()+5000;
        for (;;) {
            const ULONGLONG now=GetTickCount64();
            if (now>=deadline) { throw std::runtime_error("Graphics owner-message completion timed out"); }
            const DWORD result=MsgWaitForMultipleObjects(1,&completion,FALSE,static_cast<DWORD>(deadline-now),QS_ALLINPUT);
            if (result==WAIT_OBJECT_0) { return; }
            if (result!=WAIT_OBJECT_0+1) { throw std::runtime_error("Graphics owner-message wait failed"); }
            MSG message;
            while (PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
    }
};
