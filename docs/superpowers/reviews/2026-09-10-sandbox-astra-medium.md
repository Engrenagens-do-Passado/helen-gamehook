The snapshot does **not establish a complete containment proof**. I found concrete defects in file/ACL identity handling, failure cleanup, deadline enforcement, token validation, and result validation. I did not identify a demonstrated sandbox escape in the supplied evidence.

This review uses only the supplied snapshot. No tools, execution, delegation, or file changes were used. Severity reflects the potential consequence; exploitability and untested failure paths are distinguished below.

**1. High â€” ACL changes and process launch are not bound to the inspected file**

Evidence:

- `ScopedFileGrant.cpp:8â€“11` opens and inspects a file, rejecting final-component reparse points and existing hardlinks.
- ACL capture, grant, and restoration use path-based APIs at `:13`, `:24`, and `:37`.
- The inspection handle is released when the constructor returns at `:27`.
- `RestrictedWorkerLauncher.cpp:14â€“16` validates a textual path and caches the grant; `:52â€“54` subsequently launches by path.

The inspected object, granted object, launched image, and restored object are not guaranteed to be the same file. Parent-directory reparse points are not rejected. After the constructor releases its handle, replacement can cause restoration to apply the original executableâ€™s DACL to a different object, while leaving the actual granted file accessible. Repeated launches reuse the grant without revalidating image identity.

**Confirmed:** the identity/race defect exists. Exploitation requires control over the relevant file or directory namespace; the snapshot does not demonstrate that the LPAC worker has that control. This is not evidence that replacing the worker bypasses its restricted token.

**Correction:** retain a file handle with appropriate security access and restrictive sharing; inspect and modify security through that handle. Validate resolved parent paths and keep the executable namespace protected throughout launch and restoration. Bind subsequent launches to the approved file identity. Restore DACL inheritance/protection state explicitly, not merely the saved ACL pointer.

**Validation:** in a disposable output tree, attempt file replacement, parent-junction retargeting, and hardlink creation between inspection, grant, launch, and cleanup. Require rejection or consistent use of the original object. Verify that no alternate object changes and that the original objectâ€™s security descriptor is restored.

**2. Medium â€” Failed job assignment can leave an untracked suspended process**

Evidence: `RestrictedWorkerLauncher.cpp:59â€“73`, particularly unchecked `TerminateProcess` and `WaitForSingleObject` at `:71â€“72`.

If job assignment fails, the process lacks this launcherâ€™s kill-on-close protection. If termination then fails or the wait times out, the launcher discards its process handle and reports only the original exception. A suspended process can survive without an owner responsible for cleanup. Failure after successful assignment has additional job protection, but still lacks verified termination before subsequent cleanup.

**Correction:** establish explicit process ownership immediately after creation. On failure, check termination and wait results, preserve the original failure alongside cleanup failures, and retain ownership until exit is confirmed or a supervising cleanup owner takes responsibility. Where supported, evaluate atomic job assignment during process creation.

**Validation:** inject job-assignment failure, termination failure, and wait timeout separately. Require explicit cleanup-failure reporting and verify that profiles/grants are not considered safely released while a worker remains alive.

**3. Medium â€” The two-second I/O deadline does not bound cancellation teardown**

Evidence: `PipeIo.cpp:9â€“17`.

After the event wait expires, `Finish` calls `CancelIoEx`, then `GetOverlappedResult(..., TRUE)` with no deadline. This wait occurs even when cancellation fails. Cancellation requests do not themselves guarantee immediate completion, so the implementation cannot guarantee its stated end-to-end bound.

**Confirmed:** an unbounded synchronous wait exists. A hostile pipe peer reliably causing indefinite cancellation on the measured Windows implementation has **not** been demonstrated.

**Correction:** preserve pending-operation buffers and `OVERLAPPED` storage in an owned operation object. Keep cancellation/draining away from responsiveness-critical threads, impose a separate teardown deadline, and define escalation to worker/job termination or termination of an isolated I/O owner. Do not simply free buffers when a second timeout expires.

**Validation:** exercise blocked writes, peers that stop reading, disconnects during cancellation, completion racing timeout, and injected cancellation failures. Measure total operation and teardown duration and verify that no storage is released while I/O remains pending.

**4. Medium â€” Outer timeout bypasses ACL/profile cleanup and evidence capture**

Evidence:

- `Test-SandboxProof.ps1:78` kills the supervisor and throws immediately.
- Results, stderr, ACL verification, and hash verification occur afterward at `:79â€“88`.
- The `finally` block at `:89` only disposes the process object.
- Grant/profile cleanup resides inside the killed process: `ScopedFileGrant.cpp:28â€“39`, `AppContainerProfile.cpp:18â€“27`.

A timeout skips native destructors and runner verification. Temporary profile state and the worker-image grant can remain. Kill-on-close protects workers already assigned to their jobs, but does not restore ACLs or delete profiles, and does not cover the pre-assignment process window.

**Correction:** make the outer supervisor own a durable record of exact run-created resources and original security state before mutation. On timeout, preserve partial evidence, terminate and verify owned processes, then restore/delete only recorded resources. Record timeout and cleanup outcomes even when cleanup fails.

**Validation:** force timeouts after profile creation, after granting the image, before job assignment, and during IPC. Require persisted failure evidence, no surviving owned processes, restored ACLs, and confirmed deletion of only that runâ€™s profile.

**5. Medium â€” Token validation accepts disabled dangerous privileges**

Evidence: `WorkerTokenPolicy.cpp:100â€“108` rejects unexpected privileges only when `SE_PRIVILEGE_ENABLED` is set.

A disabled privilege retained in a token is different from a removed privilege. If the process can enable it through its token handle, checking only the current enabled state is insufficient against native worker compromise.

**Confirmed:** the validator accepts unexpected disabled privileges. The supplied evidence does not show that the actual LPAC tokens contain such privileges, or establish an exploitable privilege transition under the remaining restrictions.

**Correction:** require unexpected dangerous privileges to be absent, regardless of enabled state, with a documented minimal allowlist for any retained privileges. Record observed privilege names and attributes.

**Validation:** test validation against a controlled token or extracted token-policy representation containing a disabled unexpected privilege; require rejection. Inspect real worker tokens and, where applicable, verify attempted privilege enablement without performing any privileged action.

**6. Medium â€” Result validation can omit scenarios and downgrade failures to â€œBlockedâ€**

Evidence:

- `Assert-ProofResult.ps1:12â€“17` requires nonempty passing records but checks neither required scenario membership nor uniqueness.
- `Test-SandboxProof.ps1:35â€“38` classifies any nonzero child exit as blocked if a `Blocked` record exists and native stderr is empty.
- The child writes results and native stderr at `:81â€“82` before performing ACL/hash checks at `:83â€“86`.
- `Test-ResultValidation.ps1:5â€“15` lacks scenario omission, duplication, and blocked-plus-failure cases.

Two concrete problems follow:

1. A lone `{"suite":"Hostile","outcome":"Pass"}` satisfies the generic validator despite missing every required hostile scenario.
2. A network `Blocked` record followed by an ACL/hash verification failure can become aggregate `Blocked`, because the PowerShell failure is not represented in the previously captured native stderr.

The second issue still returns nonzero, but hides an integrity or cleanup failure under a coverage classification.

**Correction:** define exact required result schemas and scenario sets for each suite; reject missing, duplicate, and unknown records. Give blocked coverage a distinct validated exit/status contract. Aggregate a final child-run report that includes runner checks and cleanup results; any integrity or cleanup failure must dominate `Blocked`.

**Validation:** add cases for missing/duplicate scenarios, unexpected suites, blocked network plus ACL/hash failure, malformed records, and abnormal exits with empty native stderr. Only a complete, otherwise successful blocked run should aggregate to `Blocked`.

**7. Medium â€” CPU consumption has no configured resource budget**

Evidence:

- `RestrictedWorkerLauncher.cpp:29â€“33` sets process-count, memory, and kill-on-close limits only.
- The architecture requires CPU constraints at `2026-09-10-typescript-handlers-design.md:103â€“106`.
- Existing hang fixtures use `Sleep(INFINITE)` rather than CPU-consuming work: `WorkerBridgeClient.cpp:31`, `WorkerMain.cpp:22`.

The process limit does not limit thread count. A compromised worker can create CPU-consuming threads during its permitted lifetime. Test harness timeouts bound some fixture lifetimes but do not establish a worker CPU budget.

**Correction:** configure and query an explicit CPU-rate or execution-time policy appropriate to the eventual workload, with defined termination semantics. Keep host callbacks independent of worker scheduling.

**Validation:** run a bounded native multithreaded CPU-burn fixture. Measure enforced CPU limits and host responsiveness, then verify timely job teardown.

The remaining **coverage gaps** are separate from those confirmed implementation defects:

- **Network isolation remains unobserved.** `Hostile/results.jsonl:9` correctly reports `WSAStartup` failure as `Blocked`. The probe in `NativeHostileProbe.cpp:47â€“68` targets only IPv4 loopback; even a future successful denial there would not establish non-loopback network isolation. Diagnose initialization without adding capabilities or exemptions, then use controlled reachable endpoints for applicable IPv4/IPv6 and transport cases. Record setup, socket creation, connection outcome, and server-side observations separately. No route or timeout is inconclusive.

- **Launch policies are only partly observed.** Job membership and configured limits are queried at `RestrictedWorkerLauncher.cpp:62â€“68`; child-process and mitigation attributes at `:20â€“26` are not independently queried afterward. `bInheritHandles=FALSE` is present, but there is no supplied fixture inventorying inherited handles or challenging inheritance with deliberately inheritable sensitive fixture handles.

- **The LPAC ABI parser lacks dedicated adversarial tests.** `WorkerTokenPolicy.cpp:17â€“48` uses subtraction-based bounds checks and `memcpy` before consuming pointed-to fields; I found no concrete out-of-bounds defect there. However, supplied tests do not exercise malformed returned sizes, pointers, counts, names, flags, or values. Extract parsing from the OS query and test those cases, with explicit ABI layout assertions for supported architectures. Kernel-generated buffers are a different trust surface from worker-controlled wire data.

- **Linked-token rejection is not an end-to-end elevated-launch test.** `LaunchNegativeTests.h:11â€“24` correctly queries and checks the elevated linked token without executing it. It proves that gateâ€™s rejection, not that an actually elevated supervisor refuses all setup before creating external state. Any such execution test needs its own authorization.

- **IPC stress remains incomplete.** Existing bridge cases cover useful rejection paths, but not sustained queue pressure, slow traffic near deadlines, cancellation races, request-ID exhaustion, or dispatch-count evidence for rejected replay. Single-byte mutation coverage is valuable but is not general fuzzing. `LocalCapabilityPipe.cpp:64â€“69` serializes dispatch; it does not prove that a client cannot prequeue messages.

- **Worker-side server identity is PID-only.** `WorkerBridgeClient.cpp:23â€“25` does not bind the expected PID to a retained server creation identity. In this fixture, the live supervisor owns the first pipe instance and kill-on-close job, substantially constraining a practical replacement attack; I do not classify this as a demonstrated spoofing vulnerability. Test supervisor death/replacement races and document the lifecycle dependency before reuse in a longer-lived system.

- **The optional debugger has separate compatibility limits.** `WorkerStartupTrace.h:15â€“24` relies on matching WOW64 status and fixed PEB offsets. That is not a general architecture/build compatibility guarantee. Keep it explicitly diagnostic, reject unsupported machine combinations, and verify bounded attach/error cleanup. The supplied proof projects include it; the missing shipping build graph prevents independently confirming repository-wide exclusion.

Files or evidence needed but **absent from the snapshot**:

- `games/HelenBatmanAA/scripts/Invoke-BatmanConsoleTool.ps1`, needed to assess build exit propagation, build deadlines, and wrapper cleanup.
- `C:\Users\Helena\.codex\GRAPHITI.md`, referenced by the supplied workspace instructions.
- Contents of `output/sandbox-runtime-regression-a`, needed to substantiate the regression claim.
- Baseline `72ed269` diff and shipping project/dependency graph, needed to verify the stated lack of shipping changes.
- Detailed token/job/mitigation observations, toolchain versions, elapsed times, and machine-readable post-run profile/process checks. Hash manifests and empty stderr do not supply those observations.

Before adding an interpreter, correct the identified lifecycle, identity, policy, and reporting defects; complete network and adversarial resource/cancellation coverage; and preserve the explicit architecture limitation. The supplied aggregate resultâ€”**Blocked**â€”remains appropriate for the current evidence, and passing individual fixtures must not replace those prerequisites.
