# Native operation failures independent of worker health

## Contract

Native owner operations now transport a rejected/locked disposition and original exception separately from successful values. The owner reads its own sticky lock state after execution throws; the handoff copies that state under the existing release/acquire completion boundary. The supervisor never reads a mutable owner operation directly.

`NativeOperationFailure` is created only by the owner adapter for an actual failed native execution. The supervisor catches that explicit type around target Apply and publishes a correlated failure through `NativeEventMailbox::PublishFailure`. It does not catch arbitrary target, protocol, script or worker errors as recoverable. Returned publication identity violations are `OwnerThreadOutcome::Faulted` and remain fatal. A dead worker remains fatal even if the owner operation also failed.

Mailbox result slots carry `NativeEventCompletion`: success has values; rejection/lock has an empty payload and required original exception. All outcomes share the same bounded capacity and generation revocation. `TakeOutcome` exposes the disposition to new frontends. The existing success-only `TakeCompletion` rethrows a failure after consuming it, never masquerading as success or silently ignoring it. UI integration must deliberately adopt `TakeOutcome`.

## Cancellation correction

The verified-publication change had stopped calling Publish for revoked work but had not retired the active request. The existing real LPAC SlotCancel fixture reproduced this at `output/publication-cancel-red-a`: the next generation's completion was missing. `DiscardRevoked` now retires only a genuinely revoked active request, with no fake success values. Current work and duplicate retirement are rejected. The same fixture passed at `output/publication-cancel-green-a`, with cleanup true. This is a root-cause correction, not a retry or fallback.

## Verification

The x64 mailbox suite passes failure/success FIFO, original identity/cause, empty failure payload, unread-capacity retention and complete capacity reclamation. Guard tests verify post-mutation lock transport. The existing owner adapter suite passes 50 repetitions.

The real isolated-worker OwnerFailure fixture passed at `output/owner-failure-worker-x64-a`, with cleanup true. On the same retained worker it performs preflight rejection, stage failure, locked retry without entering native code, then a successful unrelated scalar operation. It checks preserved non-standard native exceptions and supervisor Ready state throughout. This proves independent operation service, not that the unfinished graphics menu already displays errors.

The real worker exception regression MailboxThrow passed at `output/owner-failure-fatal-x64-a`, with cleanup true, demonstrating that actual script failure still shuts down worker authority. Both runs used supervisor SHA-256 `2AF8C121E8A143C03CFEC884E7990E053407CA8D076898E0B258A25810008303`.

## Remaining migration work

Win32 mailbox, handoff (100 repetitions), guard and owner adapter (50 repetitions) tests also passed. The real Win32-supervisor/x64-worker OwnerFailure case passed at `output/owner-failure-worker-win32-a`, with cleanup true and supervisor SHA-256 `07D34266809C56C9FE445133D39A87102AAFC9A438F8F7591FA5EC3DAF292348`.

Factory ownership/admission, stable engine-owner pump activation, frontend status handling through TakeOutcome, complete pack combinations and legacy removal remain. No installed Batman files were changed and no commit was made.
