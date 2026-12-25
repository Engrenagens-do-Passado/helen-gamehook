# Native Script Mailbox Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans; work inline on main with tests first.

**Goal:** Provide bounded nonwaiting game-side submission and generation-validated proposal delivery to/from the live supervisor.

**Architecture:** Two fixed SPSC rings share a total 16-operation capacity. Immutable fixed-size packets retain native ticket/generation metadata; Windows events wake the supervisor. No interpreter or pipe code is called by the mailbox.

**Tech Stack:** C++20 lock-free atomics, fixed arrays/optional storage, Win32 events, existing NativeHandle RAII, CMake.

**Spec:** `docs/superpowers/specs/2026-09-13-native-script-mailbox-design.md`.

## Global constraints

- Work inline on main; no installed-game writes.
- At most 16 total outstanding operations, each with at most 64 finite doubles.
- No valid-submission heap allocation, locks, retry loops, I/O waits or script calls.
- Tickets/generations never wrap; old-generation work is explicitly revoked.
- Returned completions are proposals, not native mutation authority.

## Task 1: Packet and mailbox

Create `tools/HelenScriptRuntime/NativeEventPacket.h/.cpp`, `NativeSubmitStatus.h`, `NativeEventMailbox.h/.cpp`, `NativeEventMailboxTests.cpp`; modify evaluation CMake with `HelenNativeEventMailbox` and `HelenNativeEventMailboxTests`.

Interfaces: packet constructor `(uint32 eventId,uint64 ticket,uint64 generation,span<const double> values)`, immutable metadata and `Values() const -> span<const double>`. Mailbox constructor; `BindSupervisor()`; `TrySubmit(uint32,span<const double>,uint64& ticket)->NativeSubmitStatus`; `TakeRequest()->optional<NativeEventPacket>`; `Publish(span<const double>)->bool`; `TakeCompletion()->optional<NativeEventPacket>`; `AdvanceGeneration()->uint64`; `Generation() const noexcept->uint64`; `Close()`; borrowed `RequestEvent()`, `CompletionEvent()`, `StopEvent()` handles.

- [ ] Write tests for one submit/request/publish/completion round trip and literal metadata; submit 16 requests then require Busy, fill response ring and require Busy until one completion is consumed.
- [ ] Observe missing implementation; implement validated packet and two fixed SPSC rings with one active supervisor request and total outstanding accounting.
- [ ] Test and implement wrong-thread refusal, invalid values, immutable copied payloads, FIFO tickets and one-time publication.
- [ ] Test queued, active and unread-completion generation revocation plus close wakeup; no stale proposal may be returned.
- [ ] Run repeated two-thread traffic with distinct per-request values and bounded test-only waits; verify no loss/duplication/cross-ticket data.

## Task 2: Real worker mailbox integration

Create `LiveWorkerSupervisor.h/.cpp` and `LiveSupervisorState.h` under `tools/HelenScriptRuntime`. Put the real event loop in this production component rather than only in a fixture. Constructor `(NativeEventMailbox&,const PinnedWorkerImage&,PSID,vector<LiveEventContract>)` retains required dependencies; `Start(string_view)` initializes once before game callback publication and waits only for startup; `Stop()` revokes, joins and rethrows recorded worker failure; `State() const noexcept` and `FailureMessage() const noexcept` expose native-owned terminal status without locks or waits. The supervisor owns its thread and blocks only on request/stop/worker-exit events. Dependencies must outlive it; destroy/join outside loader lock.

Add owner-thread-only borrowed `PreparedLiveHost::WorkerExitEvent() const -> HANDLE` after successful initialization, for the supervisor's wait set. Modify `LiveWorkerIntegrationTests.cpp` with a Mailbox case and `Test-LiveWorker.ps1` to admit it. The fixture uses the production supervisor, submits without waiting inside TrySubmit, then uses a separate harness wait to inspect completion. Join supervisor before profile/ACL cleanup; fail on any recorded supervisor exception. Link the new supervisor into `HelenPreparedLiveHost`, with the mailbox library dependency.

- [ ] Add Mailbox fixture before linking its production mailbox implementation; observe missing capability/build failure.
- [ ] Wire the actual supervisor worker path through the mailbox, with stop/request/worker-lifetime cancellation points and no fake evaluator.
- [ ] Run fresh LPAC fixture and existing mailbox/interpreter/transport regression suites; record verified scope and outstanding native execution/runtime pack integration.

Build targets with the existing normalized PATH/Path CMake workflow. Completion requires actual two-thread LPAC exchange and cleanup, not only unit mailbox tests.

## Verification checkpoint, 2026-09-13

Tasks 1 and 2 are implemented. Historical unchecked steps above retain the original
test-first checklist; the following executable evidence establishes the current boundary:

- `output/native-mailbox-win32-a/Release/HelenNativeEventMailboxTests.exe`,
  `HelenLiveEventProtocolTests.exe`, and `HelenLiveControlCodecTests.exe`: each
  reports Pass, exit 0. Mailbox coverage includes active/queued/unread generation
  cancellation and 1,600 concurrent FIFO exchanges.
- Actual restricted-process fixtures `output/live-worker-mailbox-a`,
  `output/live-worker-mailboxthrow-a`, and `output/live-worker-mailboxbadinit-a`:
  Pass with cleanup true. The latter two also verify immutable native failure
  details and terminal submission refusal.
- Latest tested worker SHA256:
  `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
- Latest failure-fixture supervisor SHA256:
  `A06E944DCEA48AFEC87BFDAC3D430FDBFC30161CD3EB6BE8275C51E802A07B6B`.

This is not native resource authorization, menu integration or replacement-pack
parity. Worker responses remain proposals. No installed game files changed.
