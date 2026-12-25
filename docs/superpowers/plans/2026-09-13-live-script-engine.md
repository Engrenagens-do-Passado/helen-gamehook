# Persistent Worker Interpreter Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Execute inline on main with test-first checkpoints.

**Goal:** Add a reusable, thread-owned, once-initialized QuickJS interpreter for bounded numeric events.

**Architecture:** Retain one bounded QuickJS runtime/context; register one immutable host event callback. Fail terminally on invalid execution. No IPC, host authority or game callback execution is introduced by this component.

**Tech Stack:** C++20, existing pinned QuickJS-ng checkout, Windows, CMake, existing script diagnostics and console test conventions.

**Spec:** `docs/superpowers/specs/2026-09-13-live-script-engine-design.md`.

## Global Constraints

- Work inline on main; no installed-game writes.
- Memory is limited to 16 MiB, stack to 256 KiB; blocking is disabled.
- Each operation receives an absolute deadline additionally capped at one second from entry.
- Any initialization or dispatch failure on the owner thread permanently poisons the instance.
- This is an interpreter component, not yet an IPC bridge or authority to apply values to a game.

## Task 1: Lifecycle and bounded evaluation

Files: create `tools/HelenScriptRuntime/LiveScriptEngine.h`, `.cpp`, `LiveScriptEngineTests.cpp`, `helen-live.d.ts`; modify `tools/HelenScriptEngineEvaluation/CMakeLists.txt`, `ScriptDiagnostic.cpp`, `ScriptDiagnosticTests.cpp`.

Interface: constructor/destructor; deleted copy/move; `void Initialize(std::string_view source, std::chrono::steady_clock::time_point deadline)`; `std::vector<double> Dispatch(std::uint32_t eventId, std::span<const double> values, std::chrono::steady_clock::time_point deadline)`. Private registration callback stores one retained JSValue and closes registration before initialization is considered successful.

- [x] Add actual-interpreter tests for `let n=0; helen.onEvent((id,v)=>[id,v[0],++n]);`, dispatch twice with id 7/value 4, require results `{7,4,1}` then `{7,4,2}`.
- [x] Add CMake test target, build and observe missing implementation failure.
- [x] Add lifecycle enum, owner thread identity, retained callback, runtime/context/diagnostic RAII members and active deadline. Exceptions transition to Failed; only successful initialization/dispatch reaches Ready. Publish host method with immutable descriptors, reject missing/duplicate callback and pending jobs.
- [x] Dispatch freezes a freshly populated input array, invokes the retained callback, validates dense finite result elements under the same deadline, rejects pending jobs, returns a native value copy and only then restores ready phase.
- [x] Add `event-completion` diagnostic test and observe unsupported phase rejection before extending its exact phase allowlist.
- [x] Add invalid source/number/result/job/registration/timeout/terminal reuse tests and wrong-thread test. Validate against real QuickJS.
- [x] Build `HelenLiveScriptEngineTests`, `HelenStartupScalarEngineTests`, `HelenScriptDiagnosticTests`; run all with console-only failures. Run the compiled policy bundle through `HelenLiveScriptEngineTests <Policies.js>`.

Verification: all three targets built with `/W4 /WX` and all three suites returned Pass. The actual policy bundle at `output/batman-policy-583e84c6be634d508bd0298487807116/Policies.js` passed in the retained interpreter. Additional cases cover caught duplicate/late registration, sparse arrays with inherited elements, memory exhaustion, recursive stack exhaustion, 64-element finite boundary, uint32 event ID boundary, expired initialization and pre-initialization dispatch. Result accessors/proxies are rejected without executing getters; only own numeric data properties are read. Existing startup worker protocol and installed binaries remain unchanged.

Build command: use the existing CMake executable under VS 18 Community and `--build output/script-source-green-a/build --config Release --target HelenLiveScriptEngineTests HelenStartupScalarEngineTests HelenScriptDiagnosticTests`, with normalized Windows PATH/Path. Tests are at `output/script-source-green-a/build/Release/<target>.exe`.

## Completion boundary

Record red/green evidence and remaining IPC/integration work. Do not alter the startup worker protocol, installed worker image/hash, core game initialization or working packs. Do not claim full Batman migration from component tests.
