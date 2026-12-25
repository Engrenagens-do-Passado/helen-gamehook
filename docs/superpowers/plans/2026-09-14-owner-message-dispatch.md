# Event-driven native owner dispatch

Continue inline on main; no installation, launch, commit, or agents.

The existing handoff already publishes one immutable request and signals a native event. Add a one-time native notification binding before its supervisor binds. A private message-only window posts a payload-free message when that handoff becomes Pending. Its window procedure invokes the existing guarded operation on the construction thread using the current source generation. No timer, script-selected HWND, pointer message, automatic retry, or first-callback thread rebinding is allowed. Duplicate/stale notifications only examine the handoff state. Shutdown must join the supervisor before the dispatcher and its required dependencies are destroyed.

Static evidence: the pinned Batman executable contains a message pump at VA `0x5ecf90` that calls imported PeekMessageW with HWND zero, zero filters and PM_REMOVE, then TranslateMessage/DispatchMessageW. This establishes compatibility with thread-owned message windows, not proof that every engine state reached through every message loop is safe. Existing transaction preflight/thread/control/display checks remain mandatory. Hook/startup admission and game execution remain separate gates.

Tasks:

1. Test real posted-message delivery on the bound owner, absence of execution before dispatch, repeated wakes, generation cancellation, operation failure, and shutdown with a queued wake.
2. Add bounded notification binding and private message-window lifetime; notification failure closes unstarted work and propagates rather than leaving an orphaned Pending operation.
3. Connect dispatcher ownership to approved registrations before worker startup, then wire the factory/startup checks into the normal runtime.
4. Verify actual prepared-worker and DLL execution, then integrate the Batman menu. Keep existing manually pumped fixtures supported as an explicit native test/use mode.

## Implemented and verified checkpoint

`OwnerThreadHandoff::BindNotification` now admits one native owner-side notification before submitter startup. `TrySubmit` posts only after publishing copied Pending storage. Notification exceptions close unstarted work and propagate to the caller; subsequent admission remains closed. No notification means the existing explicit manual-pump mode.

`OwnerThreadMessage` owns its private registered class and HWND_MESSAGE window. It retains required source, handoff, and guarded-operation references; a wake carries zero WPARAM/LPARAM and executes through the handoff's owner check with the source's current generation. Duplicate wakes cannot replay consumed work. Destruction requires the owner after the submitter has joined, closes remaining work, destroys the window and unregisters its class. Expected operation exceptions remain handoff results; impossible window-dispatch infrastructure/lifetime errors fail fast rather than escape a Windows callback or silently continue.

Test-first build failed for the absent `OwnerThreadMessage.h`. Final Win32 and x64 `HelenOwnerThreadMessageTests` pass real delivery, no execution before dispatch, duplicate binding refusal, duplicate wake, operation exception preservation, generation cancellation, queued-wake shutdown, successful delivery after prior window destruction, and a deliberately failing notification that preserves its error and leaves no executable Pending work. Existing handoff tests pass 100 repetitions on both architectures; Win32 proposal adapter tests pass 50 repetitions.

The expanded shutdown harness exposed a message-queue detail: a wake hint can remain after the associated window/message is gone, so PeekMessage can return false after MsgWait wakes. The fixture now performs bounded event-driven queue waiting correctly; no runtime timer or retry was added. This verifies native scheduling primitives only. Approved registration ownership, real worker integration, normal DLL activation and actual engine/message-boundary safety remain required before this path is enabled for Batman. No game was launched, installed files changed, or commit created.

## Prepared registration integration

`ApprovedOwnerTransaction::EnableMessageDispatch` now owns the dispatcher after its adapter/handoff/guard members, ensuring reverse destruction removes the window while dependencies still exist. Enabling is one-shot and the underlying handoff rejects binding after supervisor startup. The actual graphics factory enables this boundary before returning its own-pack registration. It still does not install refresh hooks or activate normal DLL graphics profiles.

The prepared neutral owner fixture now opts into message dispatch and runs its first actual LPAC-worker proposal solely through the Windows message loop, without calling `PumpOwnerTransactions`. Existing menu-failure and pending-stop checks remain. Red build: missing `EnableMessageDispatch`; green real-worker runs: `output/prepared-owner-message-win32-b` and `output/prepared-owner-message-x64-a`, both Pass with cleanup true and `PREPARED_OWNER_MESSAGE_PASS`. The initial Win32 `-a` run completed native checks but the wrapper rejected the newly added marker; its exact expected output was updated specifically for this case, not relaxed globally.

Graphics factory red: `output/graphics-factory-message-red-a` rejected because the registration had no dispatcher; green: `output/graphics-factory-message-green-a`, `OWNED_X86_GRAPHICS_TRANSACTION_PASS`. This proves factory wiring and no construction-time operation, not Batman execution. Normal DLL startup/refresh admission and complete frontend integration remain unfinished.
