# Script Sandbox Boundary Proof Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan inline, task-by-task. Do not spawn agents without the user's approval.

**Goal:** Demonstrate an OS-restricted native worker and authenticated capability bridge before adding a JavaScript engine or touching Batman.

**Architecture:** A standalone x86 console supervisor launches one capability-free LPAC worker suspended, validates its token and job membership, then permits execution. The worker can invoke one read-only named capability on a mock host; direct OS attacks and malformed messages are tested independently of JavaScript APIs.

**Tech Stack:** C++20, MSVC v143, Windows SDK, Win32 AppContainer/LPAC, Job Objects, local named pipes, PowerShell test runner. No new third-party dependency.

**Spec:** `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md` (security revision `72ed269`).

**Execution checkpoint (2026-09-10):** the x86 supervisor/x64 LPAC worker,
authenticated bridge, replay/deadline/peer rejection and eight native OS-denial
probes are implemented and have passed. The x86 worker still fails loader startup
with 0xC0000135; architecture selection remains explicit, never a fallback.
The full proof remains incomplete: network coverage is blocked at WSAStartup
10107, and sustained queue/cancellation stress and independent review remain.
The standalone implementation and review-remediation checkpoint is documented in
the proof README. No shipping/game changes have been made.

| Task | Current status |
| --- | --- |
| 1: Protocol | Implemented; literal framing, session state and exhaustive single-byte mutation tests |
| 2: Launch | x64 worker verified; ordinary process/AppContainer, elevated linked token and missing-image negatives pass |
| 3: Bridge | Authenticated exchange, malformed/replay/peer negatives and hung-worker timeout pass |
| 4: Hostile probes | Eight controlled OS denials pass; network setup blocked; sustained queue stress pending |
| 5: Report | Runner/report implemented and runtime regressions pass; full-pass and review gates remain open |

Measured adjustments: native WIN://NOALLAPPPKG query replaces unsupported token
class 46; DETACHED_PROCESS avoids the failing x64 windowless-console startup;
Windows is the already-accessible current directory; the desktop pipe namespace
omits LOCAL because AppContainer rewrites it. No capability or broad ACL grants
were added. The later checkpoint and proof README supersede the original API/file
sketches below. Checklist items combining tests and commits remain open until
their complete acceptance conditions are met.

## Global constraints

- Work inline on main, preserving unrelated `batma/` and Python caches.
- The initial slice does not implement an elevated-game override.
- If isolation cannot be established, fail closed; never fall back to an ordinary child or an in-game interpreter.
- No game writes, game launch, injection, or installation. Standalone fixture processes only.
- One class per file, substantive Doxygen comments, PascalCase members, RAII ownership, no tuples or hidden best-effort recovery.
- Run console tools without Windows crash/error dialogs; reuse the existing console-tool wrapper for build/test execution.
- All test assets and ACL changes stay in a newly created, explicitly resolved repository output directory. Never modify parent-directory ACLs.
- Temporary AppContainer profiles are external OS state: request tool escalation with exact purpose before creating them. Delete only profiles created by that run, after all children exit. Report cleanup failures.
- Windows compatibility is measured on the test host, not claimed for every release. LPAC launch failure is a failure, not permission to silently downgrade.
- This plan covers only the isolation prerequisite of spec Step 1. JavaScript evaluation, TypeScript tooling, discovery CLI, pack integration and Batman migration require subsequent plans.

## Layout and runner contract

Create `tools/HelenSandboxProof/` containing separate supervisor and worker console
projects, small shared protocol classes, RAII launch classes and a README. Do not
add these projects to the shipping DLL dependency graph.

Create `tests/HelenSandboxProof.Tests/` for the console tests and hostile fixtures.
Create `tools/HelenSandboxProof/Test-SandboxProof.ps1` with parameters
`-OutputRoot <fresh-absolute-path> -Suite Protocol|Launch|Bridge|Hostile|All`.
It builds fresh Win32 Release artifacts beneath OutputRoot with `/m:1`, no MSBuild
node reuse, then runs the suite with a 60-second outer deadline. Build failures,
timeouts, denied required setup, missing scenarios and cleanup errors return
nonzero. JSON results and human-readable stdout list each actual outcome.

Use literal assertions in the C++ harness, not source-text searches:

```cpp
void Expect(bool condition, const char* message) {
    if (!condition) { throw std::runtime_error(message); }
}
```

Each test executable catches exceptions in main, prints stderr and returns 1.
Set process error mode before hostile tests; configure CRT assertion/reporting
to stderr. No intentional native crash is needed to test a disconnected worker.

## Task 1: Bounded protocol parser and console harness

**Files:** create `tools/HelenSandboxProof/BridgeMessage.h`, `BridgeCodec.h/.cpp`,
`BridgeOperation.h`, `ProofCapabilityService.h/.cpp`, both `.vcxproj` files,
`tests/HelenSandboxProof.Tests/ProtocolTests.cpp`, its `.vcxproj`, and the runner.

**Interfaces:** `BridgeCodec::Decode(std::span<const std::byte>) -> BridgeMessage`;
`BridgeCodec::Encode(const BridgeMessage&) -> std::vector<std::byte>`;
`ProofCapabilityService::Execute(const BridgeMessage&) -> BridgeMessage`.
BridgeMessage has explicitly sized fields Version, Operation, RequestId, SessionId,
and Value; SessionId is `std::array<std::byte,16>`. No pointers or variable payloads.

- [ ] Define a 40-byte little-endian wire record: magic `0x48484B31`, version u16=1,
  operation u16, total-length u32=40, request-id u64, session-id 16 bytes, value u32.
  Decode individual fields, never reinterpret wire bytes as a padded C++ struct.
- [ ] Write tests with literal wire bytes for truncated/oversized records, bad
  magic/version/length, unknown operations, zero request IDs and an exact round trip.
  ReadSnapshot operation=1 accepts Value=0 and returns operation=2, Value=42.
  Unknown operations never reach an OS service; malformed requests close the peer.
- [ ] Run `Test-SandboxProof.ps1 -OutputRoot <fresh> -Suite Protocol`; confirm
  failures for the missing parser/authorization behavior before implementing it.
- [ ] Implement checked decoding and the sole capability. No write, path, address,
  symbol, command or generic operation envelope exists.
- [ ] Re-run Protocol; assert `Execute(ReadSnapshot).Value == 42` and that every
  malformed case fails. Commit only this slice with `test: establish sandbox bridge contract`.

## Task 2: Restricted launch and token verification

**Files:** create `AppContainerProfile.h/.cpp`, `WorkerJob.h/.cpp`,
`WorkerProcess.h/.cpp`, `WorkerTokenPolicy.h/.cpp`, `RestrictedWorkerLauncher.h/.cpp`,
`WorkerMain.cpp`, `SupervisorMain.cpp`, and `LaunchTests.cpp` in the directories above.

**Interfaces:** `RestrictedWorkerLauncher::Launch(const std::filesystem::path& image,
const std::wstring& pipeName) -> WorkerProcess`; WorkerProcess owns process/thread/job
resources and exposes `Resume()`, `Terminate()`, `Wait(DWORD milliseconds)`,
`ProcessId()`, `ProcessHandle()` to trusted supervisor code only.
`WorkerTokenPolicy::RequireRestricted(HANDLE process, PSID expectedAppContainerSid)`
throws on any mismatch. AppContainerProfile owns its created SID and profile lifetime.

- [ ] Add launch tests: elevated supervisor rejected before profile/process creation;
  ordinary child token rejected; wrong container SID rejected; inaccessible image
  fails without a surviving child. Record all returned Win32 errors.
- [ ] Build/run Launch and observe the missing enforcement failures.
- [ ] Implement a fresh profile identity, empty capability list, STARTUPINFOEX
  SECURITY_CAPABILITIES and ALL_APPLICATION_PACKAGES_POLICY opt-out for LPAC.
  Add CHILD_PROCESS_RESTRICTED, compatible DEP/ASLR mitigations, and no inherited
  handles. Launch hidden/suspended with a minimal explicit environment and fully
  resolved executable path; use `/MT` for the tiny fixture to avoid granting a
  broad runtime directory. Grant only required read/execute assets to its exact SID.
- [ ] Before Resume, assign a no-breakaway kill-on-close job with active-process
  limit 1 and process-memory limit 128 MiB. Verify token AppContainer SID, absence
  of enabled administrative groups/dangerous privileges, low integrity, no elevation,
  and LPAC policy using supported token queries. A query failure rejects launch.
- [ ] Re-run Launch and inspect real child token/job data, not only requested flags.
  Terminate only owned fixture processes on failure. Commit `feat: add fail-closed restricted worker launcher`.

## Task 3: Local authenticated bridge

**Files:** create `LocalCapabilityPipe.h/.cpp`, `WorkerSession.h/.cpp`,
`BridgeTests.cpp`; extend SupervisorMain and WorkerMain.

**Interfaces:** `LocalCapabilityPipe::Accept(const WorkerProcess&, DWORD deadlineMs)`
returns a connected session after identity verification. `WorkerSession::ServeOne()`
reads/validates one frame and returns the fixed capability result. Session owns
its random 128-bit identity and last accepted request ID; none survives reconnect.

- [ ] Write tests for wrong process/container, duplicate/decreasing request IDs,
  wrong session, oversized frames, early disconnect and a valid snapshot request.
- [ ] Run Bridge to establish failing authentication/dispatch cases.
- [ ] Create a local `\\.\pipe\LOCAL\HelenHookProof-<random>` pipe using first-instance,
  reject-remote and overlapped flags. Explicit DACL grants supervisor and exact
  worker SID only the necessary rights; avoid granting FILE_CREATE_PIPE_INSTANCE
  to clients through GENERIC_WRITE. Apply the specific low-integrity label required
  for the pipe, not a blanket directory policy.
- [ ] Verify client PID against the retained process handle and creation identity,
  verify its token/container, then send the session ID over the authenticated
  connection. Worker verifies server identity. Pipe-name randomness is not authority.
- [ ] Enforce 40-byte framing, one outstanding request, strictly increasing IDs,
  session matching, and 2-second I/O deadlines with cancellation on expiry.
  No impersonation, handle duplication to the worker, or native function execution.
- [ ] Prove the mock native `ReadSnapshot` can return 42 locally while the worker
  is hung: do not put IPC in that callback's implementation. Re-run Bridge and
  commit `feat: authenticate bounded sandbox capability requests`.

## Task 4: Hostile native worker fixtures

**Files:** create `HostileProbe.h/.cpp`, `HostileTests.cpp`, `ProbeResult.h`;
extend WorkerMain only with fixture modes, not shipping host capabilities.

**Interfaces:** ProbeResult has Scenario, Outcome, Win32Error and ObservedValue.
Outcomes distinguish Denied, UnexpectedSuccess, SetupFailure and Timeout.
Supervisor records results; missing reports are failures, not inferred denials.

- [ ] Establish positive controls from the trusted supervisor: a generated private
  sentinel file is readable, a fixture process is inspectable, and a controlled
  endpoint accepts a connection. Use only generated test data, never personal files.
- [ ] Write cases where the worker attempts to read/write the ungranted sentinel,
  open the supervisor with VM_READ/VM_WRITE/DUP_HANDLE, open another container's
  endpoint, launch its own executable, alter approved capability IDs, and bypass
  the API via direct Win32 calls. Expected OS denials need a captured error code.
- [ ] Run Hostile before completing the policies to demonstrate that the suite
  distinguishes unrestricted positive controls from isolated denials.
- [ ] Add a bounded network denial test with a reachable positive control. A timeout
  or unavailable route alone is inconclusive; no loopback exemption may be added.
  If the environment cannot provide a valid control, report blocked coverage.
- [ ] Test worker hang, memory exhaustion, malformed/random frames and queue abuse
  under outer deadlines. Supervisor remains responsive; job teardown removes the
  owned worker. Request-ID replay never triggers another capability execution.
- [ ] Verify scoped ACL/profile cleanup and no lingering process. Commit
  `test: exercise native attacks against restricted worker boundary` only after
  recording actual results, including any explicitly blocked scenarios.

## Task 5: Reproducible proof report and next-stage gate

**Files:** create `tools/HelenSandboxProof/README.md`; update the architecture spec
with measured compatibility and limitations, not speculative security guarantees.

- [ ] Run All in a fresh output root. Require zero UnexpectedSuccess, SetupFailure,
  Timeout or missing scenarios for a full pass; preserve detailed JSON evidence.
- [ ] Record OS/SDK/toolchain, fixture hashes, token/job/IPC policy observations,
  positive controls, denial errors, cleanup results and elapsed times.
- [ ] Run the existing runtime regression suite to verify that standalone projects
  introduced no shipping-core changes. Check diff and staged file scope.
- [ ] Document exact build/test commands, privilege requirements and the fact that
  this is a native containment proof, not a finished TypeScript runtime or security audit.
- [ ] Commit `docs: record restricted worker boundary proof`. Report the result and
  propose the next plan: select a JavaScript runtime and run the same containment
  tests with the interpreter present. Do not start Batman migration yet.

## Platform references to read during implementation

- https://learn.microsoft.com/en-us/windows/win32/secauthz/implementing-an-appcontainer
- https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-updateprocthreadattribute
- https://github.com/microsoft/SandboxSecurityTools/blob/main/LaunchAppContainer/LaunchAppContainer/LaunchAppContainer.cpp
- https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights
- https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects

## Plan self-review

This plan deliberately proves containment before interpreter selection. It does
not fulfill the complete architecture spec; SDK, discovery and game migration
remain separate deliverables. IPC/AppContainer compatibility is a real acceptance
gate: inability to connect securely requires investigation, never relaxed ACLs.
No elevated-game support or claim of safety for arbitrary native recipes is added.
