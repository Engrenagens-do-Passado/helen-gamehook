# Persistent worker interpreter: bounded event evaluation

Sub-project of the approved Batman migration. This is an interpreter component, not yet an IPC bridge or authority to apply values to a game.

## Contract

`helen::script::LiveScriptEngine` initializes once per worker with a nonempty UTF-8 script of at most 65,536 bytes and no embedded NUL. JavaScript registers exactly one callback with immutable `helen.onEvent(callback)` during initialization. No callback registration after initialization; no asynchronous jobs, promises, OS modules, file APIs or arbitrary native calls.

The worker's owning thread calls `Initialize(source, deadline)` once and `Dispatch(eventId, values, deadline)` repeatedly. Each event has a nonzero uint32 identifier and at most 64 finite double values. JavaScript receives `(eventId, values)` with a frozen, dense input array and must return a dense array of at most 64 finite primitive numbers. Property getters/proxies remain under the same execution deadline; conversion never invokes user numeric coercion. Input/result arrays cannot carry native handles or independently authorize writes.

One QuickJS runtime/context is retained across events. Memory is limited to 16 MiB, stack to 256 KiB; blocking is disabled. Each operation receives an absolute deadline additionally capped at one second from entry. No game thread uses this component: it belongs only in the isolated worker. Watchdog deadlines bound bad scripts; they do not discover settings or trigger game work on timers.

Construction records owner thread and prepares only native state. Initialization creates interpreter resources. Wrong-thread use is rejected before touching mutable interpreter state. Reinitialization is rejected. Any initialization or dispatch failure on the owner thread permanently poisons the instance; later operations fail rather than reset/retry. Destruction releases retained callbacks before context/runtime. No script callback runs during teardown.

Errors use existing bounded diagnostics with a distinct `event-completion` phase. Interpreter tests exercise actual QuickJS, not Node substitutes. Existing startup scalar behavior remains unchanged.

## Acceptance

- Repeated events observe retained script state without reevaluating source.
- Initialization/no-handler/duplicate-handler/late-registration failures are explicit.
- Type, length, sparse array, nonfinite input/output, coercion, promise/job and source encoding failures are explicit and terminal.
- Looping initialization/callback/result getter obeys the deadline and cannot be reused afterward.
- Expired operation and wrong-thread access are refused; immutable host/input surface exposes no extra authority.
- The actual compiled Batman policy bundle runs through the same engine for subtitle and graphics encodings; this proves interpreter compatibility, not live game integration.
- IPC authentication, sequence/generation validation, queue limits, host authorization, native mutation, worker process supervision and game integration remain separate required bridge work.
