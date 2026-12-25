# Restricted worker proof — incomplete

This standalone development fixture is not used by HelenGameHook or Batman.
No JavaScript engine is included and no sandbox-security claim is made yet.

## Opt-in Winsock API-call trace - 2026-09-21

`HELEN_PROOF_WINSOCK_CALL_TRACE=1` selects a bounded initial-thread hardware
breakpoint trace for Hostile with both SupervisorPlatform and WorkerPlatform
set to x64. Invoke Test-SandboxProof.ps1 through Invoke-BatmanConsoleTool.ps1
with a fresh output directory. The fixture signals readiness immediately before
WSAStartup; the supervisor records its entry/return and NtOpenKey/NtOpenKeyEx
calls made in that interval. It changes no capabilities, ACLs, API results or
instructions. Unsupported architectures and incomplete captures fail explicitly.

The observed NtOpenKeyEx call is denied on the machine registry root before
WSAStartup returns 10107. Full evidence and the failed earlier arming experiment
are in the [investigation](../../docs/batman-winsock-investigation.md).
Trace stderr intentionally fails strict acceptance. Neither a successful capture
nor this startup denial constitutes a passing network connection test.

## Winsock diagnostic refresh - 2026-09-21

The clean fresh run at `output/migration-network-final-20260921-a` remains
Blocked at WSAStartup 10107, with twelve passing denials and recovered cleanup.
`HELEN_PROOF_NETWORK_TRACE=1` now also compares a read-only machine Winsock
catalog open in the trusted control and a separate restricted worker. The
existing debugger still requires matched x64 supervisor/worker architectures.
The measured catalog result is control success and restricted error 5. It does
not identify the failing call inside WSAStartup. Trace stderr deliberately makes
diagnostic runs Fail rather than acceptance evidence. See the
[investigation](../../docs/batman-winsock-investigation.md) for exact artifacts,
cleanup verification and remaining boundaries. No isolation policy is changed.

## Latest checkpoint: Astra review remediation

The independent Astra medium review is archived at
`docs/superpowers/reviews/2026-09-10-sandbox-astra-medium.md`. The seven findings
have implementation corrections and targeted tests; this is not an independent
re-review of those corrections or a security certification.

| Finding | Correction and observed validation |
| --- | --- |
| File/ACL identity race | Pin ordinary ancestors and executable with read-access handles; capture/grant/restore DACL by the retained file handle, preserving protection. Replacement regression failed before pinning and passed afterward. |
| Post-create job gap | `WorkerCreation` supplies JOB_LIST during creation; returned workers already belong to the owned job. The suspended-control regression failed before the change and passed afterward. Later teardown is checked. |
| Unbounded I/O cancellation | Heap-owned buffer/event/duplicated handle, two-second operation deadline plus 500 ms cancellation wait. Still-pending operations transfer to an eight-slot process-lifetime owner; new work fails when capacity is exhausted. Non-completing boundary and real non-reading-peer tests pass. |
| Supervisor timeout cleanup | Outer C# owner pins the original file and ACL; flushed ownership journal records profile names before creation and worker PID/creation time before resume. Forced termination preserves evidence and performs exact-target recovery. |
| Disabled privileges retained | Remove unexpected privileges from the owned suspended worker, then re-query and reject any retained privilege outside the traverse allowlist. A real disabled LUID 33 was observed before removal. |
| Incomplete/misclassified results | Exact scenario/schema/exit checks plus final `run.json` after integrity and recovery checks. Failure dominates blocked coverage. Missing, duplicate, incorrectly typed/cased and abnormal-exit cases are rejected. |
| Missing CPU constraints | Observed job hard cap of 1000/10000, plus a bounded multithreaded worker load and recorded CPU accounting. No machine-speed benchmark assumption is used. |

Fresh combined evidence: `output/sandbox-remediation-final-a/summary.json`:
Protocol, Launch and Bridge pass; twelve controlled native OS denials pass.
`Launch/cpu-observation.json` records the 10% hard cap, 1562 ms elapsed and
29218750 units of CPU time (100 ns each) on this host. These measurements are
evidence of the load, not a portable CPU-time threshold or a promise about every
Windows scheduler configuration.

Additional fresh checks:

- `output/sandbox-forced-cleanup-final-a`: forced-timeout test passes, including
  original ACL, no journal-owned worker and no journal-owned profile mapping.
  Its intentionally killed native run remains `Fail`; cleanup success never turns
  the timed-out run into `Pass`.
- `Test-ResultValidation.ps1`: passing strict report-validation regressions.
- `output/sandbox-remediation-runtime-a`: freshly built shipping runtime tests
  pass, including generated Batman protocol and file-routing child cases.
- Final checks found no remaining proof processes, profile mappings or package
  folders. Every combined suite reports recovered cleanup.

Native network evidence now bypasses Winsock initialization: the same valid
AFD endpoint-open requests succeed in the trusted control and receive Win32
access denied (5) in the LPAC worker for IPv4/IPv6 TCP/UDP. No connection or packet
is sent by those probes. The native ABI comes from
[System Informer's AFD definitions](https://github.com/winsiderss/phnt/blob/master/ntafd.h)
and the [author's socket analysis](https://diversenok.github.io/2025/05/15/AFD-sockets.html).
This establishes measured socket-device denials, not an observed Winsock connect
denial. The separate Winsock connection case still stops at WSAStartup 10107;
`All` therefore deliberately remains `Blocked`/nonzero. No capabilities, registry
ACL grants or loopback exemptions were added to make that diagnostic start.

Deferred I/O ownership is bounded, not a silent fallback: errors remain errors.
Completed deferred operations are collected non-blockingly when transport work
next starts. If Windows never completes an operation, its storage stays owned
until process teardown; at most eight 4096-byte buffers plus handle/metadata sets
can be retained. Do not add ordinary static destruction of pending storage or
move this fixture into the shipping DLL without its own lifecycle review.

Historical diagnosis and earlier checkpoints follow below; this section
supersedes their current-state descriptions.

## Current evidence (2026-09-10)

- Existing runtime baseline suite passed.
- Protocol tests first failed against the unimplemented decoder, then passed at
  `output/sandbox-protocol-green-b`. Literal framing, invalid sizes/values and the
  read-only snapshot capability are exercised.
- Unelevated-host and ordinary-token rejection checks passed at
  `output/sandbox-token-green-b` before real launch tests were introduced.
- Minimal SystemRoot-only environment failed CreateProcess with error 203.
  An explicit Windows environment allowlist progressed past process creation.
- The original real LPAC launch failed closed during token verification:
  `GetTokenInformation(TokenIsLessPrivilegedAppContainer)` (class 46) returns
  error 87 on the test machine, build 26200.9445. Evidence:
  `output/sandbox-launch-query-b/stderr.txt`.
- The worker remains suspended until all token/job checks pass. On that failure,
  it is terminated; the generated executable ACL and per-run profile are cleaned
  up. Final process/profile checks found no remaining HelenHookProof fixtures.

## Revised verification and historical startup blocker

The user approved querying the actual LPAC security attribute instead of class 46.
`NtQuerySecurityAttributesToken` now requires exactly one `WIN://NOALLAPPPKG`
UINT64 value of 1, with validated result sizes, pointers, name and flags. Missing,
ambiguous or unsupported results reject launch. This is a native Windows ABI,
not the differently shaped Win32 CLAIM attribute structure. References:

- [Native structure and query declarations](https://github.com/winsiderss/systeminformer/blob/master/phnt/include/ntseapi.h)
- [Google Project Zero's LPAC attribute check](https://github.com/googleprojectzero/sandbox-attacksurface-analysis-tools/blob/main/NtCoreLib/NtToken.cs)

The real worker passed this check and subsequent token/job gates at
`output/sandbox-lpac-attribute-a`, but exited before completing its native probe.
`output/sandbox-lpac-exit-a` identifies exit 3221225781 (`0xC0000135`, DLL loading
failure). The opt-in fixture debugger at `output/sandbox-lpac-loader-b` reports
only `C:\Windows\SysWOW64\ntdll.dll` before that exit. The exact failed dependency
is not established. An x86 loader-snaps experiment added no evidence and was
removed; no shipping process or permissions were changed.

The default x86-worker Launch is still failing. The subsequent x64 launch,
negative token checks and hostile probes are recorded below. Do not
downgrade to ordinary AppContainer, add broad grants or report containment proven.

## Approved 64-bit comparison

`-WorkerPlatform x64` builds only the worker as x64, keeping the x86 supervisor
unchanged. `output/sandbox-worker-x64-a` passed token/job gates but the worker
exited with 3221225794 (`0xC0000142`, DLL initialization failure).
`-SupervisorPlatform x64` allows a matching diagnostic debugger. These parameters
apply to Launch, Bridge, Hostile and All; both default to Win32. No policy, capability or ACL grant
was relaxed for either architecture.

The matching trace at `output/sandbox-worker-x64-details-a` identifies
`KernelBase.dll` failing DLL_PROCESS_ATTACH. It also exposed a separate access
denial when initializing the build folder as the current directory. The launcher
now supplies the Windows directory, whose existing ACL permits restricted
AppContainers; it does not grant access to any parent directory.
`output/sandbox-worker-x64-cwd-trace-a` confirms the current-directory error is
gone, but KernelBase initialization still fails. The corresponding untraced run
at `output/sandbox-worker-x64-cwd-a` also fails. This is not a startup fix.

The opt-in fixture trace now enables loader snaps in its own worker's PEB using
architecture-specific debug offsets. It requires matching architectures and is
test-only, not part of the launch/security implementation or any game hook.
The console-free comparison below resolves this x64 initialization failure;
it does not resolve the separate x86-loader failure.

## Console-free launch result

The controlled launch change replaces `CREATE_NO_WINDOW` with `DETACHED_PROCESS`.
The former requests a windowless console, whereas the latter starts without a
console. See [Windows process creation flags](https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags)
and [Microsoft Terminal's explanation](https://github.com/microsoft/terminal/issues/249).
The worker communicates through the planned IPC bridge, not a console. This is
an initialization choice, not a runtime retry or a fallback to weaker isolation.
The LPAC marker/identity checks, capability list, job limits, environment and
exact-file grant are unchanged between the x64 failing and passing runs.

- `output/sandbox-x64-detached-a`: fresh x64 supervisor/worker Launch passed.
- `output/sandbox-x64-detached-b`: second fresh x64 build and Launch passed.
- `output/sandbox-x86-host-x64-detached-a`: x86 supervisor/x64 worker Launch passed.
- `output/sandbox-x86-detached-a`: x86 worker still failed with `0xC0000135`.

These runs isolate console startup as the trigger for the observed x64
KernelBase initialization failure. They do not identify the internal failing
console API or prove all attack denials. The passing fixture reaches its worker
entry point and returns 42 only after the supervisor's observed token/job checks.
No Batman/game integration or JavaScript runtime is present. Using an x64 worker
for further bridge work is viable on this machine even with an x86 supervisor;
the x86-worker path remains explicitly unresolved, not silently substituted.

## Run

Use a fresh absolute output directory under the repository's output directory:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/HelenSandboxProof/Test-SandboxProof.ps1 -OutputRoot C:\dev\helenhook\output\sandbox-protocol-new -Suite Protocol
```

`-Suite Launch` creates external temporary AppContainer profile state and grants
only the generated worker image access to that profile SID; authorization for
that test setup is required. The default x86 worker currently fails startup;
`-Suite Launch -WorkerPlatform x64` passes the current minimal launch fixture.
Bridge, Hostile and All are implemented for the measured native scenarios below. The optional
supervisor environment variable `HELEN_PROOF_LOADER_TRACE=1` enables fixture-only
debugger diagnostics; such a run is not a clean test pass.

## Authenticated bridge and native attack evidence

The user approved continuing with the x64 worker and completing in-scope work
without repeated feedback checkpoints. The production game/DLL dependency graph
is unchanged; these projects remain standalone development fixtures.

The first pipe exchange failed with worker error 2 because the AppContainer
rewrote `LOCAL` into its own namespace. Both peers now use the explicit desktop
server name `\\.\pipe\HelenHookProof-<random>`. This is a measured namespace
correction, not an ACL relaxation. The endpoint rejects remote clients, uses
first-instance creation, and grants only the creating user and the exact worker
container. The worker's mask excludes pipe-instance creation and ACL editing.
See the [desktop/UWP namespace report](https://learn.microsoft.com/en-my/answers/questions/2120530/uwp-pipe-client-and-c-fulltrustprocess-pipe-server)
and [named-pipe access rights](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights).

Before issuing a random session ID, the server verifies the OS-reported client
PID against the retained live process handle and revalidates its LPAC token and
container SID. The worker checks the OS-reported server PID before accepting the
handshake and requests anonymous security QoS; no impersonation authority or
inherited handles are supplied. Messages are exactly 40 bytes. The native session
rejects wrong identities, duplicate/decreasing IDs and use after rejection.
Pipe I/O has two-second deadlines; cancellation is drained before buffer release.
Only the mock read-only snapshot capability is dispatched.

Latest fresh combined evidence: `output/sandbox-final-proof-a/summary.json`.
Each suite has its own freshly built artifacts, SHA-256 manifest, JSON reports,
and stderr capture. The runner compares executable hashes and the worker image's
complete SDDL before/after execution. Any stderr, failed exit or missing/non-pass
result prevents a passing suite, including cleanup warnings. Result-validation
tests also reject malformed JSON and unexpected suite identities.

| Measured scenario | Result |
| --- | --- |
| Literal protocol, bounds and session-state tests | Pass |
| x86 supervisor launching x64 restricted worker | Pass |
| Valid authenticated snapshot exchange | Pass |
| Duplicate/decreasing IDs, wrong session, unknown operation | Rejected |
| Oversized message and early disconnect | Rejected |
| Wrong client PID, wrong container and wrong server PID | Rejected |
| Hung worker and local native snapshot read | Deadline enforced; local read returns 42; worker terminated |
| Private sentinel read/write | Error 5; trusted controls succeed |
| Supervisor VM-read, VM-write and handle-duplication access | Error 5; trusted controls succeed |
| Creating a child process | Error 367; trusted control succeeds |
| 192 MiB allocation against 128 MiB process job limit | Error 1455; trusted control succeeds |
| Opening a different container's pipe | Error 5; same endpoint's trusted control succeeds |
| Loopback TCP connection | **Blocked coverage:** WSAStartup fails with 10107 before connecting |

The network control successfully connects to an ephemeral listener bound only to
127.0.0.1. The restricted worker instead throws a separately typed WSAStartup
failure; this is encoded distinctly from connection errors. A matched-architecture
fixture debugger confirmed the failing call at `output/sandbox-network-call-trace-a`.
No registry/network capability, firewall rule or loopback exemption was added.
The full run therefore reports Blocked and returns nonzero, not a containment pass.

Run all implemented scenarios with:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/HelenSandboxProof/Test-SandboxProof.ps1 -OutputRoot C:\dev\helenhook\output\sandbox-proof-new -Suite All -WorkerPlatform x64
```

## Remaining gates and limitations

- Resolve network-denial test coverage without mistaking setup failure for denial.
- Extend launch-failure/resource-lifetime coverage beyond the measured missing
  image, ordinary AppContainer and elevated-token rejection cases.
- Add sustained queue/fuzz stress and adversarial cancellation/lifecycle coverage.
- Harden/review native ABI parsing, file-path/ACL race handling and cleanup error
  propagation; passing fixture cases are not a comprehensive security assessment.
- The opt-in loader debugger uses architecture-specific PEB offsets and has not
  received independent review. It is never used by the shipping game hook.
- Review this security-sensitive boundary independently before selecting and
  hosting JavaScript. That review requires separate user approval. No interpreter,
  TypeScript SDK, discovery tool or Batman migration has been implemented here.

This is an incomplete native boundary proof, not V1 scripting or a claim that
arbitrary hostile code is safe. The standalone checkpoint follows the architecture
baseline `72ed269`, the archived Astra review and the remediation described above.

## Additional verification

`output/sandbox-elevation-token-green-a` passed the launch negatives: a real
ordinary AppContainer is created suspended and rejected without executing it;
the current host token is accepted and its actual elevated linked token is
rejected by the same gate used before profile/process creation. The linked token
is queried read-only, never used to launch or impersonate; no UAC prompt occurs.
This fixture requires a split-token host to exercise that particular negative;
a host without a linked token fails test setup rather than silently skipping it.
Temporarily moving only the generated worker image exercises CreateProcess error
2; the fixture restores it and the runner verifies unchanged hashes and SDDL.

Protocol coverage now exhausts all 10,240 single-byte replacements of the literal
request against an independent field-validity expectation, plus every oversized
length from 41 through 4096. This is deterministic mutation coverage, not a claim
of sustained IPC queue stress or a general fuzzing campaign.

The freshly rebuilt shipping-runtime regression suite passed at
`output/sandbox-runtime-regression-a`, including generated Batman protocol and
file-routing child tests. Nothing was installed or launched in Batman.

The final combined run repeated Protocol, Launch and Bridge successfully and
recorded the same eight native denials plus the network setup blocker. All four
native stderr captures were empty. A final read-only check found no remaining
proof worker/supervisor process, AppContainer profile mapping or package folder.
`Test-ResultValidation.ps1` also passed separately. The combined run deliberately
returns nonzero because blocked coverage is not a successful full proof.
