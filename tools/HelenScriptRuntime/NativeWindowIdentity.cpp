#include "NativeWindowIdentity.h"
#include <stdexcept>

namespace helen::script {
NativeWindowIdentity::NativeWindowIdentity(HWND window, DWORD thread) : Thread(thread), Window(window) {}
NativeWindowIdentity NativeWindowIdentity::Capture(HWND window) {
    const DWORD thread = GetCurrentThreadId();
    Require(window,thread);
    return NativeWindowIdentity(window,thread);
}
void NativeWindowIdentity::Require(HWND window, DWORD thread) {
    if (!window) { throw std::invalid_argument("Native window must be explicitly present"); }
    DWORD process = 0;
    const DWORD actualThread = GetWindowThreadProcessId(window,&process);
    if (!IsWindow(window) || actualThread == 0 || actualThread != thread || process != GetCurrentProcessId()) {
        throw std::runtime_error("Native window is missing or belongs to another process/thread");
    }
}
void NativeWindowIdentity::RequireCurrent() const {
    if (GetCurrentThreadId() != Thread) { throw std::logic_error("Native window identity requires its owner thread"); }
    Require(Window,Thread);
}
}
