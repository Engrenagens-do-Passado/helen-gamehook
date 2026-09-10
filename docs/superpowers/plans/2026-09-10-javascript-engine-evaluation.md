# JavaScript engine evaluation implementation plan

> **For agentic workers:** Use superpowers:executing-plans inline. The user has approved continued work on main without routine handoff pauses.

**Goal:** Establish whether a pinned, core-only QuickJS-NG build meets the interpreter prerequisites of the approved restricted-worker design.

**Architecture:** Build an isolated console fixture against the core static library, outside the shipping build. Exercise only repository-owned script literals; do not accept third-party scripts. This is an engine evaluation, not permission to run untrusted code outside LPAC or a substitute for sandbox acceptance.

**Tech stack:** MSVC, CMake, C++20, QuickJS-NG v0.16.0 at `10b99693cdc3f37cdf05114bc2d5225de495c4a3`.

**Spec:** `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md`, Runtime and threading / Step 1.

**Execution status:** Tasks 1–4 completed and verified. Ordinary fixtures, LPAC fixtures, the fixed script bridge, and native bridge regressions passed. Detailed evidence and limitations are recorded in `docs/superpowers/reviews/2026-09-10-javascript-engine-evaluation.md`. Checklist items below are the original execution recipe; this status records their completed outcome.

## Global constraints

- No game install, game launch, injection, shipping DLL dependency, or Batman change.
- No Node.js, FFI, filesystem module loader, quickjs-libc, std/os modules, bytecode deserialization, or network API.
- Downloaded source and build artifacts stay beneath ignored `output`; record the exact commit and reject a modified checkout.
- Native error dialogs are disabled. A console wrapper owns a bounded outer process deadline.
- Tests are trusted literals only. The existing sandbox report remains Blocked for the Winsock connection probe.

## Task 1: Core-only build and runtime behavior

Files: create `tools/HelenScriptEngineEvaluation/CMakeLists.txt`, `EngineEvaluation.cpp`, `Test-EngineEvaluation.ps1`.

Interface: the executable accepts no script input and returns zero only when all fixed fixtures succeed. Emit one bounded JSON result per fixture. The PowerShell runner takes `SourceRoot` and a fresh repository `OutputRoot`; it validates source provenance before configuring/building the named evaluation target.

- [ ] Add failing fixture expectations: absent ambient APIs; modern JavaScript expression produces 42; exception includes the source filename; infinite loop interrupts; recursion throws before native stack exhaustion; oversized ArrayBuffer fails under a 16 MiB runtime limit.

  ```cpp
  ExpectInteger("modern", "({ value: 40 })?.value + 2", 42);
  ExpectInteger("ambient", "['process','require','fetch','std','os'].filter(k => typeof globalThis[k] !== 'undefined').length", 0);
  ExpectException("loop", "while (true) {}", true);
  ExpectException("stack", "function recurse(){return recurse()+1;} recurse();", false);
  ExpectException("memory", "new ArrayBuffer(64 * 1024 * 1024)", false);
  ```

- [ ] Build/run before configuring limits and confirm the bounded runner catches the missing behavior. Do not run a known unbounded loop without its outer timeout.
- [ ] Configure 16 MiB engine memory, 256 KiB JS stack, 8 MiB native stack, and an interrupt callback with a 100 ms execution deadline; forbid Atomics blocking. Each case owns a fresh runtime/context and releases values before context/runtime disposal.
- [ ] Rebuild and require all fixture results, zero exit, no stderr, and executable/source provenance evidence.

## Task 2: Record selection evidence and remaining integration gate

File: create `docs/superpowers/reviews/2026-09-10-javascript-engine-evaluation.md`.

- [ ] Record observed compiler/platform, pin, license, fixture results, artifact hash, build linkage, and exact commands.
- [ ] Compare the candidate to Bellard QuickJS (Windows toolchain fit) and larger runtime choices (unneeded host surface/integration cost); distinguish source review from measured behavior.
- [ ] Keep selection provisional until these same interpreter cases execute in the restricted worker, with bounded bridge dispatch and package-source delivery. No SDK or Batman migration is claimed by this evaluation.

## Task 3: Repeat the fixed fixtures under LPAC

Files: create `tools/HelenScriptEngineEvaluation/RestrictedEvaluation.cpp`; extend its CMake and runner files.

- [ ] Build a second copy of the identical fixed-fixture executable named `HelenSandboxWorker.exe`, plus an engine-free supervisor using the existing proof launcher.
- [ ] Launch only that adjacent image, require the launcher's suspended token/job validation before resume, wait at most 10 seconds, and require exit zero for all six cases.
- [ ] Extend the runner with `-Restricted`, a 15-second supervisor deadline, and the existing `FixtureRecoveryOwner`. Check executable hash and original ACL before recovery; recover journal-owned resources in `finally`; emit Pass only after recovery succeeds.
- [ ] Keep this result separate from both the ordinary engine fixtures and the native proof's Blocked Winsock result. This adds no script-file loading or capability operation.

```cpp
WorkerProcess worker = launcher.Launch(workerImage, L"fixed-engine-fixtures");
worker.Resume();
if (worker.Wait(10000) != 0) { throw std::runtime_error("Restricted engine fixtures failed"); }
```

## Commands

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1 -SourceRoot C:\dev\helenhook\output\quickjs-ng-v0.16.0-evaluation -OutputRoot C:\dev\helenhook\output\script-engine-evaluation-green-a
git diff --check
```

An interpreter failure is a test failure, not a reason to relax sandbox policy or launch untrusted content ordinarily.

## Task 4: Fixed script invokes the existing read-only bridge

Files: extend `EngineEvaluation.cpp`, `RestrictedEvaluation.cpp`, and evaluation CMake only. Reuse, but do not modify, the native proof protocol and peer-authentication implementation.

- [ ] Add a fixed restricted-worker fixture requiring `helen.readSnapshot()` to produce 42. Run it without the binding and confirm it fails.
- [ ] Bind one native callback with no accepted arguments. Its private context contains the trusted launch endpoint; scripts cannot replace it. Reject arguments before consuming authority, consume the one-call budget before I/O, and convert native errors into JavaScript exceptions. Reject any second call, including after failure.
- [ ] The supervisor creates its existing `LocalCapabilityPipe`, launches the same adjacent image with the native proof's `bridge|PID|endpoint` argument, and serves exactly one request. No new opcode, memory access, or path broker is introduced.
- [ ] Verify invalid arguments and a repeated call throw while one authorized read returns 42. Use an 8-second script deadline for this one worker-only IPC fixture; the existing per-I/O deadlines and 10-second worker deadline still apply. This is not synchronous IPC from a game callback.
- [ ] Require LPAC run, image/ACL integrity, external cleanup, and fresh native bridge regression evidence. The evaluator still accepts no external scripts; package delivery remains separate work.

```javascript
let rejectedArgument = false;
try { helen.readSnapshot('not-a-capability'); } catch { rejectedArgument = true; }
const value = helen.readSnapshot();
let rejectedRepeat = false;
try { helen.readSnapshot(); } catch { rejectedRepeat = true; }
rejectedArgument && rejectedRepeat ? value : -1;
```
