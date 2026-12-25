# Verified owner publication transport

## Problem and scope

The composed graphics transaction retains actual verified state, but `OwnerThreadOperation::Execute` returns void, `OwnerThreadCompletion` carries only an outcome, and `LiveWorkerSupervisor` publishes the original worker response after `Target->Apply`. Connecting the new transaction without correcting this path would acknowledge proposed values rather than verified state. This is an integration prerequisite, not an additional game feature.

Keep the current nonblocking owner pump and bounded single outstanding operation. Do not add timers, polling, worker waits on the engine thread, or cross-thread reads of mutable transaction state. Continue inline on main without installing Batman.

## Intended contract

1. Successful native execution returns an owned, bounded, request-correlated numeric publication. The operation/transaction boundary must require a result explicitly; do not supply a default implementation that echoes a proposal.
2. `VerifiedOwnerOperation` obtains that publication inside its guarded mutation sequence. Missing, malformed or mismatched publication after staging is a locked native failure, never successful execution.
3. The owner handoff copies the successful publication before its release-store of completion. The submitting thread consumes it after the corresponding acquire-load. Cancelled and failed outcomes explicitly have no publication; they cannot reuse a previous request's values.
4. The owner-thread proposal target passes the completion's verified values back to the supervisor without reaching into owner-thread transaction state. The proposal router preserves this return value and request identity.
5. The supervisor publishes a successful target result, not the worker proposal. Target-free script events retain their existing worker-result semantics. Revoked/cancelled requests do not publish success.
6. Every existing target must explicitly define its verified successful result. Preserve existing subtitle and INI behavior; do not introduce silent echo fallbacks to avoid updating implementations.

Operation-failure reporting versus fatal worker/protocol failure is a separate subsequent change. Do not silently swallow exceptions as part of this transport change.

## Test-first sequence

- Start with an owner operation whose verified output intentionally differs from its proposal. Assert the real handoff delivers the verified values and original identity. This must fail against the void-result implementation.
- Exercise successful completion followed by cancellation and failure; assert neither exposes the prior successful result. Preserve existing stale generation, worker exit, wrong-thread, busy and close coverage.
- Exercise the verification guard with invalid/mismatched publication, asserting sticky lockout after the mutation boundary.
- Exercise the real proposal router and supervisor path with differing proposed/verified values. Assert mailbox output is the verified result, and that stale publication is still rejected.
- Adapt existing targets and fixtures explicitly, then rerun their existing behavior tests. Run the combined hidden-window graphics fixture and restricted worker fixture where applicable.
- Only after transport verification connect the production transaction factory and owner pump. Do not claim normal-DLL or in-game activation from transport fixtures alone.

## Current checkpoint

Transport is implemented. Publish returns explicit owned numeric state; VerifiedOwnerOperation validates and correlates it into a bounded NativeEventPacket inside the sticky guard. Handoff completion carries a publication only for success and checks identity. Target, router and supervisor preserve the result, not the worker proposal. Absence means revocation; absence for a still-current request is an error.

Targets define results explicitly: scalar returns actual float32 readback, persistent scalar returns the verified saved selection and narrowed scalar, and INI returns its canonical edit receipt after Stage verifies exact bytes. There is no default echo implementation.

Win32 handoff tests passed 100 repetitions, including different proposal/result values and subsequent failure/cancellation without leakage. Owner adapter/router tests passed 50 repetitions including worker exit and generation revocation. Guard tests cover non-finite publication locking after mutation. Existing scalar, router, INI, persistent scalar, owner-int32, payload and session fixtures passed. The complete graphics fixture returned seven-field actual state rather than its eight-field masked proposal and passed at output/graphics-transaction-23548-31730750.

The real Win32-supervisor/x64-LPAC-worker SlotVerified fixture passed at output/verified-publication-worker-a with cleanup true. JavaScript returns double 1.1; the mailbox must receive the independently specified actual float32 value 1.10000002384185791015625. An implicit proposal echo fails this assertion. This covers the real supervisor path, not game activation.

The same handoff (100 repetitions), guard and adapter/router (50 repetitions) tests also passed on x64. Fresh x64 LPAC runs passed SlotVerified at output/verified-publication-worker-x64-a and Graphics at output/verified-publication-graphics-x64-a, both with cleanup true. The x64 supervisor SHA-256 was 4E7D85C813DA3533F71775B282C3C7EBFE0D544B1E8ACCAB99C45D8ECE82D9F6; worker SHA-256 remained 0B4ABB16E7FD5E4320EEC1345D778759D5C74EE1F8038BB7DEE0E85A28A7E3B3. These rebuilt tests include the current-request missing-publication refusal.

The normal DLL still does not activate the graphics transaction. Operation-failure reporting, factory ownership/admission, engine-owner pumping, frontend integration and legacy retirement remain unfinished.
