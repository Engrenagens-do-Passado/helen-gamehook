#include "OwnerThreadMessage.h"
#include <stdexcept>
#include <system_error>

namespace helen::script {
OwnerThreadMessage::OwnerThreadMessage(NativeEventMailbox& source,OwnerThreadHandoff& handoff,OwnerThreadOperation& operation)
    : Source(source),Handoff(handoff),Operation(operation),Owner(GetCurrentThreadId()),Module(GetModuleHandleW(nullptr)),
      ClassName(L"Helen.OwnerThread."+std::to_wstring(reinterpret_cast<std::uintptr_t>(this))),Window(Create(*this)) {
    try { Handoff.BindNotification(*this); }
    catch (...) { Destroy(); throw; }
}
OwnerThreadMessage::~OwnerThreadMessage() {
    Handoff.Close();
    Destroy();
}
HWND OwnerThreadMessage::Create(OwnerThreadMessage& owner) {
    WNDCLASSEXW definition{};
    definition.cbSize=sizeof(definition);
    definition.lpfnWndProc=&Procedure;
    definition.hInstance=owner.Module;
    definition.lpszClassName=owner.ClassName.c_str();
    if (!RegisterClassExW(&definition)) { throw std::system_error(GetLastError(),std::system_category(),"Register native owner window"); }
    const HWND window=CreateWindowExW(0,owner.ClassName.c_str(),L"",0,0,0,0,0,HWND_MESSAGE,nullptr,owner.Module,&owner);
    if (!window) {
        const DWORD error=GetLastError();
        if (!UnregisterClassW(owner.ClassName.c_str(),owner.Module)) { std::terminate(); }
        throw std::system_error(error,std::system_category(),"Create native owner window");
    }
    return window;
}
void OwnerThreadMessage::Destroy() noexcept {
    if (GetCurrentThreadId()!=Owner || !DestroyWindow(Window) || !UnregisterClassW(ClassName.c_str(),Module)) { std::terminate(); }
}
void OwnerThreadMessage::Notify() const {
    if (!PostMessageW(Window,WakeMessage,0,0)) { throw std::system_error(GetLastError(),std::system_category(),"Post native owner wake"); }
}
LRESULT CALLBACK OwnerThreadMessage::Procedure(HWND window,UINT message,WPARAM word,LPARAM value) noexcept {
    if (message==WM_NCCREATE) {
        const auto* creation=reinterpret_cast<const CREATESTRUCTW*>(value);
        SetLastError(ERROR_SUCCESS);
        if (!SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(creation->lpCreateParams)) && GetLastError()!=ERROR_SUCCESS) { return FALSE; }
        return TRUE;
    }
    if (message==WakeMessage) {
        auto* owner=reinterpret_cast<OwnerThreadMessage*>(GetWindowLongPtrW(window,GWLP_USERDATA));
        if (!owner || word!=0 || value!=0) { return 0; }
        try {
            if (owner->Source.IsClosed()) { owner->Handoff.Close(); }
            (void)owner->Handoff.Pump(owner->Source.Generation(),owner->Operation);
        } catch (...) { std::terminate(); }
        return 0;
    }
    if (message==WM_NCDESTROY) { SetWindowLongPtrW(window,GWLP_USERDATA,0); }
    return DefWindowProcW(window,message,word,value);
}
}
