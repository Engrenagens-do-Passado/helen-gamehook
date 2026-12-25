# Native owner-thread handoff

`tools/HelenScriptRuntime/OwnerThreadHandoff` transfers one native-approved numeric operation from a supervisor to a bound owner thread. It is not yet connected to runtime activation or graphics application.

Construct it on the owner thread. Bind one distinct submitting thread with `BindSubmitter()`. The submitter calls `TrySubmit(nativeRequest, proposedValues)` using native-owned event/ticket/generation identity. Original inputs and proposed values are copied into separate fixed storage; the baseline must not be replaced by the worker reply. The owner calls `Pump(currentGeneration, operation)` from its stable entry. It executes at most one operation and never waits for the submitter, a mutex or IPC. The supplied native operation receives both original request and proposed values and is responsible for complete preflight, mutation and readback; scripts cannot supply that implementation.

Only the submitter calls `TakeCompletion()`. An unread completion retains the single outstanding slot. Completion preserves the original packet and distinguishes Applied, Cancelled and Failed; Failed retains the original exception. The notification handle is an auto-reset wake-up hint, including close signals: consumers check state after every wake and tolerate delayed/spurious signals. They must never interpret a signal alone as completion.

`CancelPending()` revokes only work not yet claimed for execution. A stale generation is cancelled by Pump before calling the operation. `Close()` permanently revokes admission and cancels pending work without requiring the owner to pump. A Running operation may finish; neither cancellation nor close promises rollback. Tickets cannot be replayed after completion. Owner and submitter must stop and join before destruction; destruction itself does not wait.

`HelenOwnerThreadHandoffTests` passed 100 synchronized repetitions on Win32 and x64, including cancellation, preserved exceptions, copied payloads, stale generations, unread-capacity enforcement and concurrent close during native execution. Tests use deliberately blocking fixture operations only to control races; that does not introduce a runtime wait in Pump.

Graphics integration still requires a supervisor-side target adapter, shutdown/context-revocation wiring, native-authorized recipe binding and owner-thread pumping. Startup must capture required engine state before waiting for worker readiness, not queue work back to the blocked startup thread. This component does not establish graphics parity or remove Batman-specific native code by itself.

## Supervisor target adapter

`OwnerThreadProposalTarget` now implements the existing native Begin/Apply/Cancel lifecycle. It captures the native input before dispatch, refuses altered event/ticket/generation/baseline input, and waits on the supervisor until the handoff completes. Source generation revocation or close drains cancelled Pending work without requiring another owner Pump. A native exception propagates instead of becoming a successful outer completion. Cancellation while the source is still active is an explicit failure, not an applied acknowledgement.

Both architectures pass 50 repetitions of the adapter tests and 100 repetitions of the extended handoff tests. Coverage includes applied completion, no premature outer result, generation cancellation, shutdown, native failure, independently closed handoff, all native-identity/baseline mismatch cases and distinct original/proposed values. Nonfinite or oversized proposals reject before queue admission.

The adapter is still a tested native component, not an activated graphics backend. Approved target construction, owner pumping and native graphics preflight/readback remain integration gates. Source request/result events are notifications, not proof that an operation has completed.

## Worker lifetime

Before Begin, the supervisor calls `BindWorkerLifetime` with its borrowed worker-exit signal. `LiveProposalRouter` forwards that lifecycle call to its prebound targets; targets that never wait retain no signal. The owner-thread target rejects a missing, invalid, already-signalled or replacement lifetime. The signal remains owned by `PreparedLiveHost` throughout target execution.

The owner wait observes worker exit alongside source close, source request/generation notification and handoff completion. Observed worker exit closes the handoff, cancels unstarted work and drains completion before raising a native supervisor failure. Running work may finish, but worker loss does not produce a successful outer acknowledgement. No rollback is implied.

Win32 and x64 each passed 50 repetitions including real child-process exit while Pending and while Running, through the actual proposal router. The child is an owned suspended copy of the test executable in immediate-exit mode, not a game or unrelated process. The staged subtitle-plus-skip restricted-worker regression also passed after the supervisor lifecycle change: `output/batman-live-worker-lifetime-a/report.json`, cleanup true. That regression confirms existing targets still work; it does not prove full graphics runtime activation.

## Verified transactions and own-pack admission

`VerifiedOwnerOperation` wraps a required trusted `OwnerThreadTransaction` and enforces Preflight, Stage, Apply, Verify, then Publish. All phases execute on the construction thread. Preflight failure permits a subsequent explicit request; any exception from Stage onward permanently locks mutation. Original exceptions are preserved, reentry is refused, and there is no retry, rollback or unlock API. The transaction must independently validate native resources and publish its baseline atomically.

The profile target `{"kind":"owner-transaction","recipe":"settings.apply"}` names an independently supplied native registration. `BoundLivePack::Create` requires exact pack/build/recipe matching and rejects missing, null, duplicate, foreign, reused and unused registrations before binding. `ApprovedOwnerTransaction` owns its transaction, guard and handoff, while borrowing the source mailbox until joined shutdown. Worker messages cannot construct a registration or provide executable code or addresses.

`BoundLivePack::PumpOwnerTransactions` is an explicit nonwaiting owner-boundary operation. Source generations and close still revoke pending work. The existing supervisor adapter waits for verified completion before outer acknowledgement. Win32 and x64 admission fixtures cover successful publication, wrong actual-state readback, cancellation and close through real threads and the router. The existing subtitle/skip LPAC fixture passes after this integration: `output/batman-owner-admission-regression-a/report.json`, cleanup true.

PreparedLivePack now accepts a native-only construction factory after profile/pack ownership validation. Its mailbox is allocated before recipes and outlives both bound targets and joined supervision. Returned registrations must borrow that exact source mailbox. Its explicit Pump requires Ready state and the construction thread; Stop cancels Pending work without another owner callback. Actual LPAC owner-transaction cases pass on Win32 and x64, including existing subtitle/session-INI regressions and pending shutdown; see `superpowers/plans/2026-09-14-prepared-owner-transactions.md`.

LiveScriptRuntime still supplies no shipping recipe factory, so owner profiles fail closed through normal DLL startup. Approved recipe construction from pack data, actual game-thread hook placement and native graphics semantics remain required. Native test registrations are not a new mod-author native-extension API.
