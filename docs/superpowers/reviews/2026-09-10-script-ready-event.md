# Ready-event fixture evidence

Date: 2026-09-10. Implementation evidence, not an independent review.

The proof API now offers immutable `helen.onReady(callback)`. One retained
callback is registered during initialization and dispatched once only after
successful evaluation. Registration closes before entry, including failure
paths. The same engine deadline covers initialization and dispatch. No timer,
polling loop, extra IPC opcode, or native authority was introduced.

The current callback returns the numeric fixture result, not a production
operation/result schema. Promise returns and queued jobs are rejected. There
is no asynchronous scheduler. Original top-level fixture scripts still run.

## Evidence

- Native red: `HelenReadyEventTests` compiled its test source but failed to link
  before dispatcher implementation. After implementation the suite passed all
  13 fixed cases: registration, legacy result, missing/wrong/extra arguments,
  duplicate and late registration, callback exception, initialization exception
  without dispatch, Promise return, jobs queued in callback/initialization,
  and immutable method. Every case also checks repeated completion rejection.
- Typed red: `output/ready-authoring-red-a` reported TS2339 before the new API
  declaration. `output/ready-authoring-green-a` passed and emitted 401 bytes;
  invalid fixtures additionally reject noncallable and async callbacks.
- Integration red: the emitted event-based script failed against the previous
  worker in `output/ready-worker-red-a`; cleanup recovered successfully.
- `output/ready-engine-green-a` passes all seven trusted engine fixtures,
  including interruption of an endless ready callback.
- `output/ready-worker-green-a` executes the emitted TypeScript ready handler
  successfully in the x64 LPAC worker launched by the Win32 supervisor.
- `output/ready-legacy-green-a` and `output/ready-invalid-green-a` retain the
  built-in source success and malformed-source refusal with those binaries.
- `output/ready-pack-validation-a` retains manifest/source rejection coverage.

The successful LPAC runs check worker image identity, native ACL restoration,
external recovery, empty stderr, and exact expected result records. No game
installation or launch occurred. The separate native Winsock acceptance probe
remains Blocked; this slice does not change or waive that limitation.
