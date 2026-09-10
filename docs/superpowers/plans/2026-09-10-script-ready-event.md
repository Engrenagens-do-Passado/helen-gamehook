# Script ready-event implementation plan

> **For agentic workers:** Use superpowers:executing-plans inline on main, as requested. Continue without routine handoff questions.

**Goal:** Execute a compiled TypeScript fixture through a declared one-shot ready callback in the existing restricted worker.

**Architecture:** Add `helen.onReady(() => number)` to the proof API. A worker-owned dispatcher retains exactly one callback while source initializes, seals registration, then invokes it once after successful evaluation. Native authority remains the existing single read-only request. Original top-level proof scripts remain supported when no callback is registered.

**Tech stack:** Existing pinned QuickJS-NG, C++20 and TypeScript 6.0.3.

**Execution status:** Both tasks passed their native, typed, LPAC and regression
checks. Evidence is recorded in `../reviews/2026-09-10-script-ready-event.md`.

This is the declared-event part of approved handler design step 2, not a general event loop or final SDK. Alternatives were a timer-driven loop or a general asynchronous scheduler; neither is necessary for this one-shot lifecycle. Keep a synchronous callback for this slice. Returning a Promise or leaving queued jobs is a hard error; there is no implicit job drain or retry. The existing monotonic evaluation deadline covers both initialization and callback execution without being reset between them.

## Task 1: Owned dispatcher and native regression tests

- [ ] Add `tools/HelenScriptEngineEvaluation/ReadyEventDispatcher.h/.cpp`, owning one retained JS callback and a reference to its longer-lived context. Registration is open until completion, and completion closes before entering script. No copying or moving.
- [ ] Add `ReadyEventTests.cpp` and its CMake target. Start with a failing build/test before implementation.
- [ ] Exercise `helen.onReady(() => 42)`, original `42`, missing/non-function/extra arguments, duplicate registration, late registration during callback, repeated completion, callback throw, source throw, a Promise return, and queued jobs. Verify a failed initialization never invokes its registered callback.
- [ ] Expose only the immutable `onReady` method on an existing host object. The dispatcher uses context opaque state; read-only capability client uses runtime opaque state, whose lifetime already surrounds interpreter execution.

## Task 2: Worker and typed pack integration

- [ ] In `EngineEvaluation.cpp`, retain the dispatcher across evaluation and callback completion, release returned values, and keep the original deadline. Add trusted fixed interruption coverage for an endless ready callback.
- [ ] Update `helen-proof.d.ts` with readonly `onReady: (callback: () => number) => void`; change `handler.ts` to register a callback that reads and validates 42. Add invalid callback type coverage.
- [ ] Build native tests through the no-dialog wrapper, run all trusted engine tests, then build and execute the typed pack in Win32-supervisor/x64-worker LPAC mode using a fresh output root.
- [ ] Re-run legacy source and malformed-source fixtures; verify native image hashes, ACL restoration, cleanup and empty stderr. Record evidence and commit only this slice.

No shipping build, Batman installation, native capability expansion, asynchronous operations, or production approval-policy changes.
