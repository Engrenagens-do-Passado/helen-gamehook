# Scripting and discovery status

Updated 2026-09-10. The working Batman V1 installation has not been changed.

## Implemented and verified

- OS-restricted x64 LPAC worker with a Win32 supervisor, authenticated bounded
  read-only IPC, explicit launch/cleanup ownership and engine limits.
- Pinned QuickJS-NG interpreter without Node, OS modules, filesystem module
  loading or arbitrary native calls.
- TypeScript 6.0.3 development fixture builder, strict manifest/source checking
  and execution of changed scripts without rebuilding the native binaries
  (`6c953a6`). Node is a development compiler dependency only.
- One declared `helen.onReady` callback, invoked once after initialization under
  the existing deadline. Duplicate/late registration, script failures, returned
  Promises and queued jobs are rejected (`5c1f9a0`). This is a synchronous proof,
  not the final asynchronous operation API.
- Offline discovery CLI: executable fingerprint/section inspection, bounded RVA
  reads (`f62230d`), and bounded exact byte-pattern candidates (`67a9223`). No
  process attachment, injection, writes or automatic binding approval.

Reproduction entry points:

- [TypeScript fixture guide](../tools/HelenScriptAuthoringProof/README.md)
- [Offline discovery guide](../tools/HelenHook.Discovery/README.md)
- [Sandbox proof guide](../tools/HelenSandboxProof/README.md)

## Important limits

The capability still reads a synthetic value, not a live game binding. The
authoring runner accepts generated development fixtures, not hostile archives
through a production-grade approval/pack loader. The full SDK, approved native
recipe schema, runtime binding resolution, lifecycle integration and Batman
TypeScript migration are unfinished.

Batman-specific C++ still exists in the shipping core, including
`BatmanGraphicsRuntime`, its session/config/live backend and ExternalInterface
adapter. These checkpoints must not be presented as having removed it. The
existing generic-runtime guard checks older module infrastructure and is not a
complete assertion that all Batman-specific classes have left the DLL.

The native aggregate proof remains Blocked because the separate Winsock test
cannot initialize WSAStartup (10107). Twelve direct native OS-denial tests,
including TCP/UDP IPv4/IPv6 AFD socket opens with successful positive controls,
pass. The blocked Winsock case has not been relabeled as a denial or waived.
The x86 worker still has its separately recorded loader limitation; supported
proof execution explicitly selects the x64 worker.

A user-approved fresh standalone Sol/high review examined snapshot `04e7902`.
The [complete report](superpowers/reviews/2026-09-10-scripting-sol-high.md) found
no substantiated critical sandbox escape but did not approve real game authority.
Its findings include deadline enforcement, diagnostics, build approval/evidence
provenance, effective mitigation/handle observations, long-lived resource limits,
and the deliberately absent game binding/authorization contract. Upstream engine
source and full binary build artifacts were outside that review snapshot.
The [remediation plan](superpowers/plans/2026-09-10-scripting-review-remediation.md)
tracks confirmed defects separately from deferred production prerequisites.
The first remediation now shares the worker execution deadline with capability
IPC and rejects late native results, with top-level/ready callback regressions
and forced-cleanup verification. Stable native errors no longer expose raw
exception messages to scripts. [Bounded diagnostic capture](script-diagnostic-capture.md)
now preserves messages/source stacks and lifecycle phases without evaluating
hostile error getters. A bounded, session-validated terminal protocol delivers
them from the console-less LPAC worker to the supervisor, with independent exit
checks. The [TypeScript demo](../tools/HelenScriptAuthoringProof/README.md#run-the-diagnostic-demo)
shows success, pre/post-read failures, ready errors, invalid results and escaped
hostile text using unchanged native binaries. Production diagnostic identity and
source maps remain unfinished; this is still a fixture API, not game authority.
Do not weaken isolation or silently activate the old backend to hide failures.

## Next implementation boundary

Review the current boundary and unresolved acceptance gaps, address findings,
then implement approved read-only binding resolution and the production worker
contract. Keep native immediate responses independent of worker round trips.
Only after that should Batman coordination move into the TypeScript pack,
with the established runtime regression coverage and final manual parity gate.
