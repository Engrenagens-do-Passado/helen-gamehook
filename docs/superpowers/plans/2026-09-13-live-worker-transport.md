# Prepared Live Worker Transport Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Execute inline on main and preserve the installed game.

**Goal:** Run repeated bounded events through a real prepared LPAC worker with authenticated transport and explicit lifecycle.

**Architecture:** Reuse prepared launcher, pinned image, restricted-token/job inspection and existing server-pipe ACL. Add fixed control/source delivery and a synchronous worker-only reader. A serialized supervisor host owns startup, event admission, failure termination and verified close; no game mutation or callbacks enter this interface yet.

**Tech Stack:** C++20, Win32 named pipes/jobs/LPAC, existing QuickJS and CMake; PowerShell fixture staging.

**Spec:** `docs/superpowers/specs/2026-09-13-live-worker-transport-design.md`.

## Global constraints

- Work inline on main; no installed-game writes.
- Production host never creates profiles or grants ACL permissions.
- Host operations run only on their construction/supervisor thread, never game callbacks.
- Worker idle wait is synchronous ReadFile, not a polling loop or idle timeout.
- Existing startup scalar protocol, installed worker/hash and sandbox limits remain unchanged.
- Transport success is not native mutation authorization.

## Task 1: Control framing

Create `tools/HelenScriptRuntime/LiveControlKind.h`, `LiveControlCodec.h/.cpp`, `LiveControlCodecTests.cpp`; modify evaluation CMake with test target `HelenLiveControlCodecTests` and add codec to `HelenLiveEventProtocol`.

Interface: `Encode(session:array<byte,16>,sequence:uint64,kind:LiveControlKind,detail:uint32)->array<byte,552>`; `Decode(wire:span<const byte>,session,sequence,kind)->uint32`; `IsControl(wire)->bool` classifies magic only.

- [x] Write literal Source header test: session byte 7, size 4097 encoded detail bytes 32=1,33=16, sequence zero. Add all kind/range/identity/padding/length mutations.
- [x] Build and observe missing implementation; implement exact canonical comparison and per-kind bounds; run test.

## Task 2: Real worker and host

Create `tools/HelenScriptRuntime/LiveWorkerClient.h/.cpp`, `LiveWorkerMain.cpp`, `PreparedLiveHost.h/.cpp`, `LiveWorkerIntegrationTests.cpp`, `Test-LiveWorker.ps1`.

Modify `tools/HelenSandboxProof/LocalCapabilityPipe.h/.cpp`: add `OpenAuthenticatedSession(const WorkerProcess&,PSID)->HANDLE` borrowing the server handle only after one-time connect/PID/token checks; old Serve paths use the same checks. Modify `ScalarHostSession.cpp` to reuse that entry point. Modify `PreparedWorkerLauncher.cpp` only to allow the exact live descriptor prefix. Modify `LiveEventSession` with owner-thread `CurrentSequence() const -> uint64` for close/error correlation.

Interfaces: `PreparedLiveHost(const PinnedWorkerImage&,PSID,std::vector<LiveEventContract>)`; `Initialize(std::string_view source)`; `Dispatch(uint32,std::span<const double>)->std::vector<double>`; `Close()`; methods are owner-thread-only and terminal on failure. `LiveWorkerClient::Run(const std::wstring& descriptor)` owns the validated client connection/interpreter until close or terminal failure.

- [x] Write actual integration fixture that invokes Initialize once, dispatches event 9 twice expecting `{4,1}` and `{4,2}`, waits three seconds while worker remains live, dispatches a third event expecting `{4,3}`, and verifies Close exits cleanly. Register exact numeric output contracts.
- [x] Build and observe missing transport implementation.
- [x] Implement startup/source chunking with fixed buffers and zero padding, authenticated peer/session checks, monotonic event decoding, retained interpreter dispatch, control failure diagnostics and clean close. Server admission stays separate from process-liveness checks and native mutation.
- [x] Stage a fresh output fixture with exact worker hash. Prepare temporary profile/worker ACL only in integration-test code; run via console-only wrapper under unelevated Helena, with explicit outer process deadline and cleanup verification.
- [x] Add/run initialization failure, callback failure, out-of-range proposal, loop timeout and wrong-hash cases. Ensure failures leave the host unusable and owned workers exited.
- [x] Run startup scalar integration/regression plus all new framing/interpreter tests; record output and remaining game-integration gates.

The implementation is not complete until actual restricted-process exchange and cleanup pass; unit tests alone cannot close this plan. Native callback queues, runtime profile binding and final Batman packs remain required by the parent migration.

## Verified checkpoint (2026-09-13)

- Actual prepared LPAC fixtures passed: `output/live-worker-valid-a`, `live-worker-throw-a`, `live-worker-loop-a`, `live-worker-outofrange-a`, `live-worker-badinit-a`, `live-worker-wronghash-a`. Each contains report, captured output and exact copied artifact hashes. Every report records cleanup true; wrong hash was refused before profile creation.
- Valid fixture executed the actual compiled Batman policy bundle (`9C0C64BEF7AB3E3614B9AB10D46EA7B283F65C431F41C772D678FFB46E9448F4`) for three events in one interpreter, including a three-second idle period, then checked close acknowledgement and process exit zero.
- Live worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`. Supervisor SHA-256: `A63124DF9ECFFAB4DA6F45DA956D5E287DCEAE3E92F2D9BD16F68C38C4C3EA8F`.
- Startup compatibility passed in `output/live-transport-startup-regression-a`: real prepared LPAC scalar evaluation still commits scale 4 into the intended native slot with unrelated slot unchanged and checked cleanup. This rebuilt startup worker is only a fixture, not installed into Batman.
- Fresh builds and executions of `HelenLiveControlCodecTests`, `HelenLiveEventProtocolTests`, `HelenLiveScriptEngineTests`, `HelenStartupScalarEngineTests` and `HelenScalarSessionCodecTests` all passed. `git diff --check` reported no whitespace errors.
- No game installation, current installed worker profile, pack or DLL was changed. No commit was made.

Next integration must keep the synchronous `PreparedLiveHost` interface exclusively on a supervisor thread. Add bounded native event/proposal queues and stable native-owned snapshots with resource generations; watch worker lifetime to revoke unstarted work; then connect saved/live subtitle bindings and generic graphics operations. Adversarial transport/teardown coverage must grow with those actual queue and resource capabilities; current green tests are not proof of native-write or Batman parity.
