# Independent security/code review

Reviewed statically from the supplied snapshot only. I did not execute code, inspect the repository, consult upstream QuickJS-NG, or rely on earlier reviews.

## Executive conclusion

No critical privilege-escalation or sandbox-escape defect is substantiated in the supplied prototype. The narrow proof has several sound properties: suspended fail-closed LPAC creation, atomic job assignment, exact AppContainer identity checks, bounded fixed-size IPC, bidirectional PID checks, replay rejection, bounded source delivery, a one-shot synchronous ready lifecycle, and explicit distinction between Winsock setup failure and network denial.

The prototype is nevertheless **not ready to expose real game read-only bindings**. The main blockers are:

- runtime and evidence are not bound strongly enough to an approved HelenHook source/build identity;
- the engine deadline is not an end-to-end deadline across synchronous native callbacks;
- no authenticated game-side authority, binding lifetime model, elevated-game identity check, or approved recipe system exists;
- interpreter-compromise resource containment remains incomplete for a long-lived worker;
- QuickJS-NG upstream source and generated build details are outside the snapshot;
- full network denial remains Blocked at Winsock initialization;
- supplied cleanup and result files cannot independently establish that they came from snapshot `04e79026d2429fea5b8af3216f452bd7ae78fde3`.

Implementation work on a disabled, fixture-only real-binding prototype could begin, but actual game authority should remain disconnected until the gates in the final section are satisfied.

## Findings

### 1. Medium — The declared engine deadline is not enforced across synchronous native calls

**Classification:** Correctness/security defect; exploitable as bounded availability degradation by hostile script.

**References:**

- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:50-56`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:101`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:123-131`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:134-151`
- `tools/HelenSandboxProof/PipeCompletion.cpp:8-17`
- `tools/HelenSandboxProof/PipeIo.cpp:16-32`
- `tools/HelenScriptEngineEvaluation/RestrictedEvaluation.cpp:39-52`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:92-94`

`Evaluate` sets an absolute QuickJS interrupt deadline, but `ReadSnapshot` enters native IPC that independently permits a two-second wait plus a 500 ms cancellation wait for each operation. The write and reply read can therefore consume roughly five seconds outside QuickJS interrupt polling.

A script can consume most of its JavaScript budget and then enter `readSnapshot`. If the interrupt handler was last polled just before the native call, the call can return after the deadline. There is no explicit deadline check after the host call or after ready dispatch, and `ExpectInteger` may accept the result. The 15-second outer runner and individual pipe timeouts prevent an indefinite test hang, but they do not enforce the documented single engine deadline.

This becomes more serious when real capabilities involve queues or game-thread execution.

**Minimal correction:** Pass one absolute request deadline through evaluation, capability client, transport, and supervisor dispatch. Every wait should use the remaining budget. Check the deadline immediately before and after each native callback and after `ReadyEventDispatcher::Complete`. A late native result must become a timeout, not a successful script result.

**Regression test:** Let initialization approach the deadline, then invoke `readSnapshot` against an authenticated server that delays its response. Assert that:

- the result is a timeout/interruption;
- it is never reported as success;
- wall time stays within a small allowance around the absolute deadline;
- no late response is accepted by a later request.

---

### 2. Medium — Interpreter compromise can still pressure unbounded kernel resources

**Classification:** Exploitable availability weakness under the stated interpreter-compromise threat model; principally a production blocker for long-lived workers.

**References:**

- `tools/HelenSandboxProof/RestrictedWorkerLauncher.cpp:28-38`
- `tests/HelenSandboxProof.Tests/NativeCpuProbe.h:16-24`
- `tests/HelenSandboxProof.Tests/HostileTests.h:65-66`
- `tests/HelenSandboxProof.Tests/CpuBudgetTests.h:10-28`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:30-37`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:92-94`

The job constrains process count, per-process committed memory, and CPU rate. QuickJS separately gets a 16 MiB allocation limit and 256 KiB engine stack limit. Those are useful controls.

They do not bound thread count, handle count, named kernel objects, or all kernel-pool consumption. Under the explicit assumption of interpreter compromise, hostile native code can attempt rapid creation of threads, events, sections, and similar objects. The one-shot runner limits exposure to about 15 seconds, but the intended production worker will be longer-lived.

This is not evidence of confidentiality loss or sandbox escape, and Windows does not offer a simple job-object handle-count limit. It is a residual local denial-of-service path.

**Minimal correction:** Keep workers disposable and restartable; add trusted supervisor monitoring for worker thread count, handle count, process memory, wall-clock request lifetime, and sustained abnormal growth. Terminate the entire owned job on policy violation. Choose conservative lifetime/request quotas before workers become persistent.

**Regression test:** Add native LPAC fixtures that rapidly create threads and several classes of kernel handles. Verify that the trusted supervisor terminates the worker within a fixed wall-time and resource threshold, remains responsive, and can launch a clean replacement without inheriting poisoned transport state.

---

### 3. Medium — Script exceptions are not preserved as structured, actionable diagnostics

**Classification:** Correctness defect and production-integration blocker; not a sandbox escape.

**References:**

- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:50-57`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:59-76`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:127-131`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:180-188`
- `tools/HelenScriptEngineEvaluation/ReadyEventDispatcher.cpp:23-38`
- `tools/HelenScriptEngineEvaluation/ScriptCapabilityClient.cpp:46-57`
- `tools/HelenScriptEngineEvaluation/EngineEvaluation.cpp:138-144`

The fixed `ExpectException` fixture inspects a QuickJS stack, but the actual supplied-script path uses `ExpectInteger`. When source initialization or `onReady` throws, it records only a failed fixture name and eventually emits a generic `ENGINE_EVALUATION_FAILURE`. Handler identity, phase, source location, and the JavaScript exception are lost.

Conversely, native bridge failures are exposed to hostile JavaScript through `error.what()`. Future native errors may include internal paths or implementation details that should be logged only by the trusted host.

This falls short of the design requirement that native failures become structured errors and script failures include handler/source context.

**Minimal correction:** Centralize exception extraction before clearing the QuickJS exception. Produce a bounded structured diagnostic containing phase, handler/event identity, source identifier, line/column where available, stable public error code, and a sanitized message. Record full native details only in trusted logs.

**Regression test:** Exercise throws from top-level initialization, `onReady`, and a failed native capability. Validate exact structured categories and source locations, ensure errors are cleared once, and ensure raw native paths/system messages are not visible to the script.

---

### 4. High — Worker and prepared-native acceptance are not bound to an approved build identity

**Classification:** Production-blocking identity/provenance gap. It is not currently script-exploitable under the stated non-hostile-administrator and generated-fixture assumptions.

**References:**

- `tools/HelenSandboxProof/RestrictedWorkerLauncher.cpp:12-17`
- `tools/HelenSandboxProof/ScopedFileGrant.cpp:8-21`
- `tools/HelenSandboxProof/ScopedFileGrant.cpp:25-47`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:39-50`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:79-85`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:106`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:133-138`

The file-race defenses themselves are good: ordinary ancestors are retained, reparse points and multiple hardlinks are rejected, the final image is pinned against writes/deletion, and the DACL is restored by handle.

What is missing is an approved identity for the pinned bytes. `RestrictedWorkerLauncher` accepts whichever ordinary file currently occupies the adjacent fixed path. It does not compare a trusted digest, signer, file identity, or approved build manifest before resume.

Prepared artifacts are accepted using a mutable `report.json` that states hashes which are then compared with mutable binaries in the same output tree. A jointly replaced report and binaries are self-consistent and pass. The receipt also does not require an exact feature/schema identifier proving ready-event support or a HelenHook source revision.

The outer runner computes the worker hash before constructing `FixtureRecoveryOwner`, leaving a small hash-to-pin interval. Final hash comparison detects replacement only after execution.

This is acceptable for a trusted developer fixture but must not authorize real game capabilities.

**Minimal correction:** Define a trusted, versioned build/worker manifest outside the mutable prepared-artifact directory. Hash the worker from the retained file handle before process creation, bind the process image/file identity to that retained object, and require exact supervisor, worker, engine, protocol, and feature-set identities. Protect or authenticate the approval manifest according to the installation trust model.

**Regression test:** Attempt:

- replacement between initial path lookup and pinning;
- replacement between hashing and process creation;
- a forged `report.json` paired with matching arbitrary binaries;
- an older worker lacking ready-event support;
- a valid binary at an unapproved path.

All must fail before worker resume or IPC authority issuance.

---

### 5. Medium — Requested process mitigations and worker handles are not observed comprehensively

**Classification:** Concrete verification gap and defense-in-depth gap.

**References:**

- `tools/HelenSandboxProof/RestrictedWorkerLauncher.cpp:18-27`
- `tools/HelenSandboxProof/RestrictedWorkerLauncher.cpp:52-64`
- `tools/HelenSandboxProof/WorkerCreation.cpp:9-18`
- `tests/HelenSandboxProof.Tests/LaunchTests.cpp:42-55`
- `tests/HelenSandboxProof.Tests/HostileTests.h:61-76`
- `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md:106-118`

The process is created with handle inheritance disabled and only DEP plus bottom-up ASLR requested. Job policy and token policy are queried after creation, but process mitigation state is not queried. There is also no inventory or assertion covering worker handles and standard handles before source execution.

The behavioral process-handle and child tests are valuable, but they do not establish that no game, supervisor token, thread, section, or unintended IPC handle reached a future integrated worker. The current standalone supervisor does not hold a game authority, so that integration-specific risk has not yet been exercised.

For an interpreter-compromise threat model, compatible mitigations such as high-entropy ASLR, extension-point disablement, strict handle checks, CFG, Win32k lockdown, and dynamic-code prohibition should at least be evaluated. Some may be incompatible and must be tested rather than assumed.

**Minimal correction:** Query and record effective mitigation policies after suspended creation. Establish an explicit compatibility matrix. Add pre-resume and in-worker handle inspection appropriate to the production architecture, and ensure production game/token/thread handles are never inheritable.

**Regression test:** Seed the supervisor with deliberately inheritable sentinel handles of each dangerous type, launch the worker, and prove they are absent. Query every required mitigation from the live suspended worker and reject any mismatch before resume.

---

### 6. Medium — Current reports do not bind the evidence to snapshot `04e79026…`

**Classification:** Evidence-validation defect; it does not imply the underlying tests failed.

**References:**

- `tools/HelenSandboxProof/Test-SandboxProof.ps1:64-68`
- `tools/HelenSandboxProof/Test-SandboxProof.ps1:93-101`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:21-24`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:97-106`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:133-138`
- supplied `output/*/report.json:1-15`
- supplied `output/*/cleanup.json:1`

The reports bind the engine checkout revision and executable hashes, but they do not record the HelenHook repository revision or dirty-state/content manifest. Therefore the supplied Pass records cannot be independently tied to snapshot HEAD `04e79026d2429fea5b8af3216f452bd7ae78fde3`.

The supplied evidence also omits the referenced binaries, `artifacts.json`, ownership journals, original SDDL records, CPU observation, and post-run process/profile inspection. A one-field `{"recovered":true}` record proves only that the runner wrote that result; it is not cryptographically or content-addressably linked to the other artifacts.

`nativeRebuilt` is derived from whether `PreparedNativeRoot` was used, not from authenticated build provenance.

**Minimal correction:** Emit one strict, content-addressed run manifest containing HelenHook revision and dirty state, engine revision, toolchain/configuration, source/build feature version, hashes of binaries and all result/cleanup artifacts, pack and manifest hashes, architecture, and final outcome. Prepared-artifact acceptance must validate this exact schema and provenance.

**Regression test:** Mutate each artifact independently, substitute a different HelenHook checkout with the same engine revision, jointly replace a receipt and binaries, omit cleanup evidence, and add unexpected report fields. Each must invalidate the run.

---

### 7. Medium — Cleanup implementation is bounded, but the broad cleanup claim exceeds supplied evidence

**Classification:** Evidence gap, not a demonstrated cleanup bug.

**References:**

- `tools/HelenSandboxProof/WorkerProcess.cpp:7-10`
- `tools/HelenSandboxProof/AppContainerProfile.cpp:20-29`
- `tools/HelenSandboxProof/ScopedFileGrant.cpp:49-60`
- `tools/HelenSandboxProof/FixtureJournal.cpp:7-17`
- `tools/HelenSandboxProof/FixtureRecoveryOwner.cs:77-110`
- `tools/HelenSandboxProof/Test-SandboxProof.ps1:81-125`
- `tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1:87-131`
- `tests/HelenSandboxProof.Tests/Test-ForcedCleanup.ps1:14-31`

The code handles outer timeouts materially better than ordinary RAII alone:

- worker ownership is journaled before resume;
- supervisor termination closes the kill-on-close job;
- the external owner waits for the exact PID/creation-time identity;
- the original image DACL is restored by retained handle;
- only exact journaled profile names are deleted;
- recovery failure overrides a native pass.

The forced-cleanup test checks worker exit, profile mapping removal, and DACL restoration.

Limits remain:

- recovery waits for a surviving worker but deliberately does not forcibly terminate it;
- its scope is the journaled workers/profiles and one image DACL, not all possible future game/session resources;
- destructor cleanup failures are warnings whose safety depends on the outer runner remaining present;
- the supplied `cleanup.json` files omit the journals and postconditions needed to independently confirm those checks.

Thus “the recovery routine completed successfully” is supportable when the full run artifacts are available. “All security resources were cleaned under every failure” is not established.

**Minimal correction:** Preserve a structured list of every owned resource and its verified postcondition in the final run manifest. Production integration needs equivalent external ownership for any new game handles, capability sessions, overlays, or native plans.

**Regression test:** Kill the supervisor at each acquisition boundary—after profile creation, ACL grant, worker creation, resume, source transfer, capability dispatch, and response timeout—and verify every recorded resource postcondition. Include injected termination/wait/delete/ACL-restoration failures and require a non-passing final result.

---

### 8. Medium — Network isolation remains partially evidenced and correctly Blocked

**Classification:** Concrete test gap; not a discovered network bypass.

**References:**

- `tests/HelenSandboxProof.Tests/HostileTests.h:12-27`
- `tests/HelenSandboxProof.Tests/HostileTests.h:73-79`
- `tests/HelenSandboxProof.Tests/NativeSocketProbe.cpp:9-32`
- `tests/HelenSandboxProof.Tests/WinsockScope.h:8-15`
- `tools/HelenSandboxProof/Assert-ProofResult.ps1:32-53`
- supplied `output/script-source-native-final-a/Hostile/results.jsonl:9-13`
- supplied `output/script-source-native-final-a/summary.json:74-108`

The evidence classification is correct: WSAStartup error 10107 is initialization failure, not connection denial. It must remain Blocked.

The four AFD probes are meaningful on the measured host because the same endpoint-open packets succeed in the unrestricted positive control and receive access denied in the LPAC worker for TCP/UDP and IPv4/IPv6. They show denial of those specific `NtCreateFile(\Device\Afd, …)` endpoint creations.

They do not establish:

- Winsock `connect` denial;
- DNS, HTTP, brokered networking, inherited sockets, or other device paths;
- behavior on other Windows builds;
- packet-transmission denial, because no endpoint is created and no packet is sent.

No conclusion should convert the AFD results into general “network impossible” certification.

**Minimal correction:** Diagnose the LPAC WSAStartup failure without adding network capability or weakening ACLs. Obtain a test that reaches a real connection attempt and observes a denial, or define a separately reviewed native test matrix covering relevant transport paths.

**Regression test:** With the unrestricted control reaching the same loopback endpoint, require the LPAC case to pass WSAStartup and fail at socket/connect with the expected denial. Preserve the current AFD tests as independent coverage.

---

### 9. High — Real game authorization, binding lifetime, and elevated-game refusal are deliberately absent

**Classification:** Deliberately deferred production features that block connecting real authority; not defects in the standalone fixture.

**References:**

- `tools/HelenSandboxProof/ProofCapabilityService.cpp:5-9`
- `tools/HelenSandboxProof/BridgeOperation.h:4-10`
- `tools/HelenSandboxProof/WorkerSession.cpp:9-15`
- `tools/HelenScriptEngineEvaluation/ScriptCapabilityClient.cpp:46-57`
- `tools/HelenSandboxProof/WorkerTokenPolicy.cpp:108-117`
- `tools/HelenSandboxProof/RestrictedWorkerLauncher.cpp:10-16`
- `docs/scripting-status.md:28-40`
- `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md:127-207`

The current authority is a fixed read returning 42. There is no game process connection, executable fingerprint authorization, module resolution, typed binding handle, owner/generation, approved recipe profile, game-thread lifetime validation, or revocation path.

Elevation refusal checks the process running the supervisor. That is sufficient for this standalone proof. It does not prove that a future non-elevated supervisor cannot be launched alongside an elevated game and obtain authority indirectly. Production must validate the actual game host/process identity and refuse before creating script authority.

The current request ID/session logic is sound for the one-operation session, but it does not yet solve stale game objects, PID reuse at the game boundary, executable replacement, module reload, teardown ordering, or partial native completion.

**Minimal direction:** Design the game-side contract before adding operations. Bind every capability session to the live game process handle, creation identity, executable/module hashes, approved recipe version, pack approval, and per-object generation. Revalidate state and lifetime at execution. Refuse elevated game authority independently of supervisor elevation.

**Regression test:** Cover wrong/reused game PID, elevated game with non-elevated supervisor, unsupported executable, changed module bytes, ambiguous resolver, stale generation, owner teardown, request after revocation, and game exit during a read. No case may silently return stale/default data.

## Positive properties supported by the source

The following claims are reasonably supported by static inspection, within the fixture’s narrow scope:

- Worker creation is suspended and atomically assigned to its private job through `PROC_THREAD_ATTRIBUTE_JOB_LIST`.
- Failure during post-create validation terminates the job before returning authority.
- Host and worker elevation, AppContainer state, exact container SID, LPAC marker, low integrity, capabilities, privileges, and enabled administrative groups are checked.
- Unexpected privileges are removed before worker resume.
- No handles are intentionally inherited.
- The worker image and its ancestors are pinned against ordinary path replacement while the grant is active; reparse points and multi-link images are rejected.
- The pipe is local-only, first-instance, message-mode, bounded, and restricted to the owner plus exact AppContainer SID.
- The supervisor verifies the pipe client PID against a retained live process and rechecks its token; the worker verifies the server PID.
- Session IDs are generated after peer authentication. Wrong sessions, repeated/decreasing IDs, invalid operations, malformed framing, oversized messages, disconnects, and hangs fail closed.
- Deferred overlapped-I/O storage is bounded to eight operations and retained rather than freed while the kernel may still reference it.
- Source delivery is exactly 4096 bytes, with bounded length, strict UTF-8, NUL rejection, and zero-padding validation.
- The fixture pack validator requires a canonical manifest, exact API/capability, exact entry name, source digest, source size, and strict UTF-8.
- The host object and its methods are non-writable/non-configurable, and the ready dispatcher closes registration before callback entry.
- Duplicate/late ready registration, initialization failure, returned Promises, and queued jobs are rejected.
- Discovery tooling operates on an owned file snapshot and labels its results as unapproved observations. It is separate from runtime authority.

These properties do not amount to certification against arbitrary hostile native code or QuickJS compromise.

## Critical material missing from this review

The supplied source is insufficient to validate the pinned engine itself. A security decision needs:

- QuickJS-NG source at commit `10b99693cdc3f37cdf05114bc2d5225de495c4a3`;
- confirmation that the checkout has no local/untracked modifications at build time;
- generated CMake cache/options proving libc/OS modules are disabled;
- final link map and import table for the worker;
- any HelenHook-specific patches or compiler definitions affecting QuickJS;
- dependency/SBOM and vulnerability review appropriate to the deployment date;
- ABI confirmation for the QuickJS APIs used by the adapter.

The reports’ engine revision field shows intended pinning, but it cannot substitute for reviewing or reproducing the upstream build.

## Production-readiness verdict

The present prototype should **not yet be expanded into enabled real read-only game bindings**. Before real authority is connected, retain these gates:

1. Review and reproduce the exact QuickJS-NG build and OS-module exclusion.
2. Bind supervisor, worker, engine, protocol, and feature identities to an approved build manifest before worker resume.
3. Enforce one absolute deadline across JavaScript, IPC, queues, native dispatch, and ready completion.
4. Implement authenticated game-process identity, executable/module fingerprints, elevated-game refusal, typed binding handles, generations, lifetime revalidation, and revocation.
5. Add long-lived worker resource monitoring and adversarial thread/handle/transport stress.
6. Replace the fixture pack reader with a production approval and race-resistant pack loader; hashes alone must not imply publisher or recipe trust.
7. Add structured, bounded script/native diagnostics.
8. Keep network acceptance explicitly Blocked until connection-level denial is observed or an equivalent reviewed acceptance criterion is approved.
9. Produce evidence bound to HelenHook snapshot `04e79026d2429fea5b8af3216f452bd7ae78fde3`, with complete artifacts and cleanup postconditions.
10. Keep real operations read-only until replay, stale lifetime, teardown, game-thread ownership, and outer-timeout tests pass. Write/native-call recipes require a separate, materially stronger review.

The x86 worker loader failure does not block the stated x86-supervisor/x64-worker architecture, provided that unsupported worker architectures are selected explicitly and always fail closed.

Finally, the strongest cleanup statement supported by the implementation is that the fixture has a bounded, exact-target recovery path whose failures dominate the result. The supplied JSON alone does not prove universal cleanup, and neither the current fixture results nor the AFD denials establish full sandbox acceptance or production security certification.
