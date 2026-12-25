#pragma once
#include "OwnerThreadNotification.h"
#include "OwnerThreadHandoff.h"
#include "NativeEventMailbox.h"
#include <string>

namespace helen::script {
/** @brief Owns a private message-only window that executes a prebound handoff on its construction thread, without polling or timer callbacks. */
class OwnerThreadMessage final : public OwnerThreadNotification {
private:
    /** @brief Private payload-free wake message; external messages never provide operation arguments. */
    static constexpr UINT WakeMessage=WM_APP+0x321;
    /** @brief Required source supplies current lifetime and generation, never values from window messages. */
    NativeEventMailbox& Source;
    /** @brief Required handoff outlives this window and its joined submitting thread. */
    OwnerThreadHandoff& Handoff;
    /** @brief Required guarded operation owns all native validation and mutation semantics. */
    OwnerThreadOperation& Operation;
    /** @brief Only this thread may destroy the window or enter its operation. */
    const DWORD Owner;
    /** @brief Private window class belongs to the main executable's process lifetime. */
    const HINSTANCE Module;
    /** @brief Per-instance class name prevents borrowing another component's window procedure. */
    const std::wstring ClassName;
    /** @brief Required hidden message-only window remains immutable until joined shutdown. */
    const HWND Window;
public:
    /** @brief Creates native message storage and binds one notification before the handoff's submitter starts. */
    OwnerThreadMessage(NativeEventMailbox& source,OwnerThreadHandoff& handoff,OwnerThreadOperation& operation);
    /** @brief Requires joined submitter and owner-thread destruction; closes remaining work and removes queued window messages. */
    ~OwnerThreadMessage() override;
    /** @brief Window user data and notification references cannot be copied or relocated. */
    OwnerThreadMessage(const OwnerThreadMessage&)=delete;
    /** @brief Prevents changing established native dependencies. */
    OwnerThreadMessage& operator=(const OwnerThreadMessage&)=delete;
    /** @brief Posts a zero-payload owner wake; failure propagates to the submitting handoff instead of silently dropping work. */
    void Notify() const override;
private:
    /** @brief Registers an exact private class and creates its message window, rolling back registration on failure. */
    static HWND Create(OwnerThreadMessage& owner);
    /** @brief Decodes only native window lifecycle and wake messages; expected operation failures remain in handoff completion. */
    static LRESULT CALLBACK Procedure(HWND window,UINT message,WPARAM word,LPARAM value) noexcept;
    /** @brief Destroys only this instance's window/class; lifecycle violations fail fast rather than leave dangling callbacks. */
    void Destroy() noexcept;
};
}
