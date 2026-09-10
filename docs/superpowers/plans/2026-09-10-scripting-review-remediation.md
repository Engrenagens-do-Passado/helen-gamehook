# Scripting review remediation plan

> **For agentic workers:** Execute inline with superpowers:executing-plans and test-driven-development. Keep real game authority disconnected.

**Goal:** Correct verified prototype defects from the approved standalone Sol/high review without presenting deferred production features as completed.

**Architecture:** Preserve the authenticated fixed fixture protocol and OS restrictions. Carry the interpreter's absolute monotonic deadline into worker-side IPC, cap cancellation by remaining time, and reject late native/evaluation results. Deferred I/O retains owned storage under the existing finite budget. Production game queues and trusted host deadlines require a later game-side contract; this slice does not invent one.

**Tech stack:** Existing C++20/QuickJS-NG proof and PowerShell runners.

## Triage

1. Deadline: confirmed missing post-native/post-evaluation checks and independent per-I/O timeouts. Fix and regress first.
2. Kernel-resource growth: real residual availability risk for long-lived compromised workers. Keep current disposable fixture; do not silently introduce automatic restart, which conflicts with the approved no-hidden-retry design.
3. Diagnostics: confirmed loss of actual script exception details and raw native messages exposed to script. Requires a bounded structured diagnostic channel, not arbitrary log strings treated as authority.
4. Build approval: existing generated-output receipts establish consistency, not trusted approval. Real authority remains blocked until worker/build approval is established from pinned bytes.
5. Mitigation/handle observations: add measured checks before production; never assume that requesting a policy proves its effective state.
6. Evidence provenance: add source/build identities and content-addressed evidence; do not claim editable manifests prove publisher trust.
7. Cleanup: review found a coverage/claim gap, not a demonstrated new cleanup bug. Preserve exact-target recovery and document tested postconditions only.
8. Network: retain Winsock Blocked; do not add capabilities or weaken ACLs to force a green result.
9. Game authorization: deliberately absent. Live game identity/elevation, approved bindings, generations, teardown and revocation remain prerequisites, not synthetic-fixture features.

The reviewer did not inspect upstream QuickJS or binary/link artifacts. A source-only review is not engine certification. Preserve the complete report under `../reviews/2026-09-10-scripting-sol-high.md`.

## Task 1: Reject late native completion

- [x] Add a trusted fixed native-delay fixture to `EngineEvaluation.cpp`, first demonstrating that a result after the deadline is currently accepted.
- [x] Check expiration after source evaluation, before ready dispatch and after completion. Do not accept success simply because the interpreter did not poll its interrupt callback again.
- [x] Preserve the original initialization deadline for ready execution and mark expiration consistently.

## Task 2: Propagate deadline into worker IPC

- [x] Add a small shared `OperationDeadline` utility and deadline-taking `PipeIo` / `PipeCompletion` overloads, preserving the original fixed-budget entry points for other proof callers.
- [x] Reject expiration before submission; bound completion/cancellation waits by remaining time. Preserve unfinished operation ownership when cancellation has not completed; reject late completion before copying returned bytes.
- [x] Pass the evaluation deadline through `ScriptCapabilityClient::ReadSnapshot`, with one-shot consumption preserved. Native callback failures use a stable public error rather than raw native detail.
- [x] Exercise a connected nonresponding pipe with a short absolute deadline, prove the expired read buffer is unchanged, and retain existing real backpressure and synthetic pending-cancellation tests.
- [x] Build/run engine and native protocol regressions, then execute the typed ready pack and malformed-source fixture in LPAC. Verify exact cleanup and record scope/evidence before commit.

## Execution evidence (2026-09-10)

Generated evidence is under repository `output/` (ignored, not a trusted build approval):

- `deadline-engine-red-a/results.jsonl`: late native result regression failed before the fix.
- `deadline-engine-final-a/report.json` and `results.jsonl`: nine engine cases pass, including top-level and ready-callback native expiration.
- `deadline-native-final-a/summary.json`: Protocol, Launch, Bridge and twelve native denial scenarios pass. Aggregate remains **Blocked**, solely for the existing WSAStartup 10107 case; this is not full sandbox acceptance.
- `deadline-worker-final-a/report.json`: rebuilt Win32 supervisor / x64 LPAC worker runs the typed ready fixture successfully.
- `deadline-legacy-final-a/report.json`: legacy one-shot fixture passes with stable public native errors.
- `deadline-invalid-final-a/report.json`: malformed supplied source is rejected as expected.
- `deadline-cleanup-final-a/cleanup.json`: forced supervisor timeout recovery passes; the test also verifies exact worker identity termination, profile removal and restored image DACL.
- All four native-suite cleanup receipts report recovered. Final read-only enumeration found no proof profiles, profile folders or proof workers.

Final LPAC worker SHA-256: `83E63F1E117FDFF0EB9B1BBDD94138CEEC8C262C746AE77FDB281B8C4B61BF77`.
Supervisor SHA-256: `CC777C01AACE088114E4B85314FE855839D0AF29352C8F4C37B04C5F52CD52BF`.

This closes the bounded worker-side deadline slice, not the production prerequisites above. No new independent review of this remediation was requested or performed. No shipping Batman files were modified or installed.
