# Verified owner operation implementation plan

> Execute inline on main using executing-plans and TDD; no installation or commit.

**Goal:** Preserve the existing session backend's mutation boundary and sticky integrity lock in the generic owner-thread operation path.

**Spec:** `../specs/2026-09-13-batman-pack-migration-design.md`, ownership and graphics verification invariants.

**Architecture:** `OwnerThreadTransaction` is a trusted native interface with `Preflight(request, proposal)`, `Stage()`, `Apply()`, `Verify()` and `Publish()`. Preflight must validate the entire request and capture required native state without mutation. Stage is the first possibly mutating call. Publish must run only after successful readback. The interface is not exposed to JavaScript and does not grant arbitrary engine calls.

`VerifiedOwnerOperation` implements the existing `OwnerThreadOperation`, borrowing one transaction for its lifetime. It captures its construction thread, rejects foreign-thread calls before reading mutable state, rejects reentry, and permanently locks after any exception from Stage through Publish. Preflight failures remain retryable by a new explicit request. It preserves the original exception, never retries, rolls back, or reports success after failure. `IsLocked()` is owner-thread-only. No reset/unlock API exists.

The class owns no request queue: correlation, replay, cancellation and worker lifetime remain with the existing handoff/adapter. Engine ABI and resource bindings still need implementation; this wrapper does not prove those operations.

- [x] Test all five phase failures, explicit retry after preflight refusal, sticky mutation lock, separate original/proposal values, no automatic retry, reentry and foreign-thread refusal. Initial build failed on the missing wrapper header.
- [x] Implement `OwnerThreadTransaction` and `VerifiedOwnerOperation`, preserving every exception and restoring the busy guard. Build and test Release on Win32 and x64.
- [x] Exercise successful and incorrect-native-readback paths through the real two-thread handoff, 20 repetitions each per test run.

Evidence: `HelenVerifiedOwnerOperationTests` passes in `output/native-mailbox-win32-a` and `output/script-source-green-a/build`. Incorrect actual state produces Failed with its original exception, retains the old published baseline and locks further mutations. Non-standard thrown values at each phase also exercise catch-all locking.

Integration boundary: this wrapper is usable by `OwnerThreadHandoff::Pump`, but is not yet activated by `PreparedLivePack` or a graphics recipe. The old backend remains intact pending actual binding replacement. No installed files, user INIs or game memory changed.
