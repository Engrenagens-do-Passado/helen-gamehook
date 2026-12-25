# Live Slot Publication Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans inline on main, with tests first. Do not install or commit this checkpoint.

**Goal:** Connect retained-worker proposals to the real hook-consumable float32 storage without racing native readers or overwriting a changed baseline.

**Architecture:** Keep existing stable float storage addresses. All C++ slot accesses use lock-free `atomic_ref<float>`; registration/destruction remain unpublished lifecycle operations. A named compare/exchange operation accepts an exactly representable expected baseline and a finite representable proposal, makes one attempt and never retries. Authorization, event identity and approved bounds are owned by the native caller, not the worker.

**Tech Stack:** C++20, Win32/x64, existing RuntimeValueStore and real LPAC supervisor fixture.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, live bridge/native storage boundary. This plan does not complete the remaining lifecycle, saved INI or menu binding work.

## Constraints

- Preserve slot address and float32 ABI used by existing native hook blobs.
- Check atomic_ref required alignment and lock-free support at compile time on both architectures.
- No registration/destruction concurrent with published slot consumers. Raw mutable addresses must not be used for concurrent plain C++ access; approved machine-code consumers need aligned float32 accesses.
- No locks, script calls, IPC waits or retries in compare/exchange.
- Keep Batman field/state mappings in its TypeScript policy bundle.

## Task 1: Native storage publication

Files: `include/HelenHook/RuntimeValueStore.h`, `HelenRuntime/RuntimeValueStore.cpp`, new `tests/HelenRuntime.Tests/RuntimeValuePublicationTests.cpp`, `tools/HelenScriptEngineEvaluation/CMakeLists.txt`.

Interface: `bool CompareExchangeDouble(const std::string& name, double expected, double value)`. False means missing slot, invalid numeric conversion, non-exact expected baseline or changed storage; it never mutates on failure. Existing SetDouble/reads/snapshot/debug/restore retain public behavior but use atomic accesses.

- [x] Add tests and observe missing method: register `hud.scale=1.5` and `audio.gain=0.75`; compare/exchange 1.5 -> 4; require only hud changed and its address is identical; stale 1.5 -> 8 must fail, retaining 4.
- [x] Test missing slots, nonfinite/out-of-float-range inputs, nonexact baseline 0.1, plus concurrent single-winner writers and a reader consuming actual slots. Use independent literal expected outcomes; never read a concurrent raw float from C++.
- [x] Implement exact expected conversion, finite replacement and one atomic compare_exchange_strong. Convert every existing storage access to atomic_ref and document lifetime requirements.
- [x] Build/run new suite and StartupScalarCommit regressions on Win32 and x64.

## Task 2: Real worker to native slot

Files: `tools/HelenScriptRuntime/LiveWorkerIntegrationTests.cpp`, `Test-LiveWorker.ps1`, evaluation CMake.

- [x] Add `Slot` process case: initialize actual RuntimeValueStore with `hud.scale=1` plus unrelated slot 0.75; supervisor runs compiled Batman subtitle policy. Submit states 0..5 through NativeEventMailbox, require literal scales `[1,1.5,2,4,6,8]`, exact native ticket/generation/event, publish to host-selected slot only using captured baseline. Verify unchanged address/unrelated slot after each operation.
- [x] Keep completion waiting in fixture harness only; the store operation itself never waits. Explicitly stop/join worker before checked profile/ACL cleanup.
- [x] Run fresh staged LPAC case and report exact scope/provenance. No installed game changes; this does not claim menu or saved-state integration.

## Task 3: Production native proposal target

The first process fixture establishes actual worker-to-storage behavior, but fixture-side
publication is not runtime integration. Move that responsibility to an explicit trusted
native target on the supervisor thread, so menu callbacks will not need to poll for
scalar effects to take place.

Files: new `tools/HelenScriptRuntime/LiveProposalTarget.h`, `LiveScalarTarget.h/.cpp`,
`LiveScalarTargetTests.cpp`; modify `LiveWorkerSupervisor.h/.cpp`, integration fixture
and CMake.

Interface: `LiveProposalTarget::Begin(const NativeEventPacket&)` captures native
preconditions before evaluation; `Apply(const NativeEventPacket&,span<const double>)`
consumes one matching result. `LiveScalarTarget(RuntimeValueStore&,string,double,double)`
binds one host-selected float32 slot and inclusive bounds. A supervisor optionally
borrows one target (absence explicitly means proposal-only transport); dependencies
outlive its joined thread. Neither JS nor IPC may choose a target, address or bounds.

- [x] Test one Begin/Apply updates only the bound slot; overlapping Begin, unsolicited,
  duplicate, wrong-ticket/generation/event, nonfinite/out-of-range/rounded-outside values,
  and changed native baseline are refused without mutation. Rejected Apply consumes
  the pending operation. Constructor rejects absent slots and invalid/outside policy.
- [x] Observe missing implementation, then implement fixed pending native identity and
  baseline capture, validated narrowing and atomic publication without retry.
- [x] In the production supervisor, invoke Begin before Dispatch; after Dispatch invoke
  Apply only for an open current-generation operation, then publish completion. Cancellation
  prevents unstarted application; an application admitted just before cancellation may
  finish. Resources cannot be destroyed/rebound until Stop joins the thread.
- [x] Change the real Slot fixture to use this target and assert storage is already updated
  when completion arrives (no fixture-side write). Re-run six-state LPAC integration.

Runtime pack/profile loading, exclusive cross-pack target ownership, INI persistence and
actual menu callback registration remain separate required integration work.

## Verification, 2026-09-13

- Win32 and x64: `HelenRuntimeValuePublicationTests`, `HelenStartupScalarTests`,
  `HelenNativeEventMailboxTests`, and `HelenLiveScalarTargetTests` report Pass.
- The no-publication process negative test in `output/live-worker-slot-target-red-a`
  failed because native storage was not updated, with cleanup true. Production
  target integration then passed all six literal subtitle scale states.
- Fresh x64 process cases under `output/live-worker-<case>-final-a`:
  `slot`, `slotcancel`, `slotclose`, `slotstale`, `mailboxthrow`, `mailboxbadinit`:
  Pass, cleanup true. Supervisor SHA256
  `DD141B54327D652D67F86158ED03AA759EEE77ED9801789154F91FAA7D843D2F`.
- Cancellation guard mutation deliberately made both `slotcancel` and `slotclose`
  fail with `Revoked or stale proposal was applied to native storage` and checked
  cleanup. Guard restored, rebuilt, and both cases pass again. Negative fixtures
  are `output/live-worker-slotcancel-mutation-a` and `...-slotclose-mutation-a`.
- Cross-bitness verification uses the freshly built Win32 supervisor (PE `014C`)
  and x64 worker (PE `8664`) copied into `output/live-crossbit-build-a`.
  `output/live-crossbit-slot-a`, `...-slotcancel-a`, `...-slotclose-a`, and
  `...-slotstale-a` all report Pass and cleanup true. Win32 supervisor SHA256
  `C49BB873EF300C5313292CEC3691A4436631B1DA011C504DD874AA5D5FC80C53`.
- Worker SHA256 for these cases:
  `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
  Compiled Batman policy SHA256:
  `9C0C64BEF7AB3E3614B9AB10D46EA7B283F65C431F41C772D678FFB46E9448F4`.

The x86 CMake dependency build also built an unused x86 QuickJS worker and emitted
upstream compiler warnings. Only the explicitly selected x64 worker was executed
in these cross-bitness fixtures; this is not an x86-worker support claim.

`LiveScalarTarget` is a production implementation used by the real supervisor,
not fixture-side mutation. It is not yet instantiated by the DLL's pack loader.
The fixture's gating decorator exists only under `live-tests`; no production
callback contains its waits. No game installation or committed checkpoint changed.
