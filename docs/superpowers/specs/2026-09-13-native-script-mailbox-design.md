# Native script mailbox

Sub-project of the full Batman migration: connect game callbacks to the already verified supervisor-only live worker without pipe/interpreter waits on those callbacks.

## Contract

`NativeEventMailbox` has one construction/game producer thread and one explicitly bound supervisor thread. It owns two fixed SPSC rings and Windows request/completion/stop events. At most 16 requests are outstanding across queued requests, active worker execution and unread completions, not 16 at each stage. Each packet contains a nonzero host event ID, monotonically increasing native ticket, nonzero native context generation and up to 64 finite doubles. Pack scripts never select the ticket or generation.

`TrySubmit(eventId, values, ticketOut)` performs bounded validation/copy/atomics and event notification only: no allocation on valid submissions, locks, retry loops, I/O waits, script calls or native game mutations. It returns Accepted, Busy, Closed, WrongThread or Invalid; ticketOut is changed only on Accepted. An accepted operation may subsequently be cancelled by concurrent Close or generation revocation. Ticket exhaustion closes the lifetime rather than wrapping.

`BindSupervisor()` binds one thread once. `TakeRequest()` is supervisor-only, returns one packet or no work and rejects a second take until the active request is published/cancelled. `Publish(values)` uses only that retained request's ID/ticket/generation, so a caller cannot retarget a response. The total outstanding bound guarantees a completion slot. Both operations perform bounded ring work and never wait.

`TakeCompletion()` is producer-only and returns a current-generation proposal or no work. Reading a completion releases its capacity. `AdvanceGeneration()` is producer-only and explicitly revokes queued/in-flight/unread old-generation results; stale packets are discarded and capacity is released at their next owning-side drain. It does not guess a new initial value or authorize mutation. `Close()` can be called from either owning side, permanently prevents further work and signals stop. All threads must stop before mailbox destruction. Completion packets remain proposals: native resource executors must claim/check resource lifetime and apply/readback separately.

Request/completion signals wake supervising/test threads; game callbacks do not wait on them. The supervisor's subsequent event loop can wait on request, stop and retained worker process handles. There is no timer-based discovery, polling worker loop or automatic retry. Ring indices may use unsigned modular arithmetic; user-visible tickets and generations must never wrap. Atomics used by callbacks must be always lock-free on supported builds.

## Verification

Tests cover exact bound across both rings, copied immutable payloads, FIFO/ticket correlation, wrong-thread access, generation cancellation at all three stages, duplicate publication/reentry, invalid numeric values, close wakeup and producer/supervisor concurrency. A real LPAC fixture must run PreparedLiveHost on a separate supervisor thread, submit from the game-side test thread, publish/receive the compiled Batman policy's result and close/join cleanly. The test harness may wait for completion events; the actual submission method must not wait. Game integration and native write capabilities remain required by the parent migration.
