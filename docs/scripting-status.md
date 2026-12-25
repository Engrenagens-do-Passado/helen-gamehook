# Scripting and discovery status

Updated 2026-09-14. The installed Batman startup-script subtitle pack was manually confirmed at scale 4 before commit `693a0e0`. This migration work has not changed that installation.

Latest uncommitted integration: the production DLL no longer links or initializes the legacy Batman backend. The source/DLL extraction gate and migrated full native suite pass. Fresh three-pack staging includes explicit selection of all three packs. The normal-DLL combined fixture passes 55 transactions with unchanged graphics/subtitle handlers, actual menu and scale blobs, real hidden windowed D3D resets, persistent subtitle writes, session-only graphics writes, and exact five-video suppression. A separately user-authorized exclusive-fullscreen fixture passes real driver apply/readback and windowed restoration, including desktop dimensions/format/refresh restoration. Both latest fixtures use the clean rebuilt DLL and freshly staged worker, with temporary approval cleanup verified. Required dynamic providers fail admission before startup when no callback is bound. Final release handoff and visual gameplay parity remain open; no game installation or commit occurred. See [current migration evidence](superpowers/plans/2026-09-14-native-menu-catalogs.md) and [legacy retirement](../games/HelenBatmanAA/scripts/LEGACY-RETIREMENT.md). Earlier checkpoints below are historical progression, not current completion claims.

## Current migration checkpoint

- Commit `693a0e0` provides the production opt-in startup scalar path: loader-safe initialization, independently approved worker/profile, restricted worker execution and validated native slot publication. It is startup-only, not saved/live subtitle parity.
- New uncommitted [Batman policies](../games/HelenBatmanAA/scripts/policies/README.md) cover the six subtitle scales/font sizes and all graphics encodings, presets and immutable changed-field plans. Seven development test groups pass; this library is not yet connected to the game.
- New uncommitted `LiveScriptEngine` initializes one bounded QuickJS context and retains it across numeric events. Real-interpreter tests pass for repeated events, the compiled Batman policy bundle, terminal failures, source/value limits, malformed results, promises/jobs, memory/stack exhaustion and thread ownership. Startup scalar and diagnostic regression suites also pass.
- New uncommitted `LiveEventCodec`/`LiveEventSession` provide canonical bounded frames, exact session/operation/event matching, immutable host-owned numeric contracts, one in-flight event and terminal rejection of malformed/stale/unsolicited results. Protocol/admission tests pass alongside startup codec and retained-interpreter regressions. These classes do not yet transport messages or authorize native resource mutations.
- New uncommitted `PreparedLiveHost` and `LiveWorkerClient` connect those components through the real prepared LPAC worker. Repeated Batman policy events, three-second idle retention, clean close, initialization/callback/loop/out-of-range failures and wrong-hash refusal passed actual process tests with verified fixture profile/ACL cleanup. Worker idle waiting uses blocking pipe input on its own thread, not polling. Startup scalar process integration still passes.
- New uncommitted `NativeEventMailbox` and `LiveWorkerSupervisor` provide a fixed-capacity nonwaiting producer path, native ticket/generation correlation and an event-driven supervisor thread. Win32 mailbox/protocol/control tests pass. Actual LPAC mailbox exchange and initialization/callback failure fixtures pass with checked cleanup.
- `RuntimeValueStore` now uses lock-free float32 atomic access and has a single-attempt compare/exchange operation. `LiveScalarTarget` binds one native-owned target and bounded proposal policy; the production supervisor captures its baseline, validates/cancels the operation and publishes to storage before completion. All six Batman subtitle states plus cancellation, session close and changed-baseline refusals pass through a real Win32 host / x64 restricted worker. These are standalone native fixtures, not an installed menu binding. Pack-owned resource claiming and runtime profile loading are implemented below; Batman menu integration remains unfinished.
- Shared `IniTextCodec`/`IniTextDocument` now own encoding and line editing previously implemented inside `BatmanGraphicsConfigService`. Existing production subtitle/graphics paths use the shared codec; the full Win32 native runtime suite passes, including persistence, recovery and routing regressions. Neutral codec tests also pass on Win32/x64. This is text-mechanism extraction, not a file capability exposed to scripts.
- `SessionIniOverlay`, `IniValueEdit`, and `StagedFileCopy` now own generic session-only INI publication. The actual Batman session adapter delegates to them; neutral real-file tests and existing Overlay/Delta/Backend/Payload/Physx fixtures pass. The extraction checkpoint has a hashed session DLL/proxy build; subsequent changes require another fresh candidate build.
- `SessionIniSnapshot` now captures owner-bound original/session bytes before asynchronous evaluation and rejects stale or foreign publication. Reads have a tested 16 MiB limit. `LiveIniTarget` accepts only masked, bounded numeric edits to host-declared keys and consumes each operation once. Real LPAC supervisor tests pass for publication, cancellation and stale-result refusal on x64 and Win32 hosts with the x64 worker, leaving persistent originals unchanged and verifying temporary profile/ACL cleanup. Missing unselected keys do not block independent updates. It now participates in actual pack loading; graphics engine execution remains separate.
- The full pack migration is **not complete**. No new DLL or worker has been installed or committed.
- `BoundLivePack` resolves parsed grants against exact requesting pack/build/profile identity, own-pack slot declarations and resolved route file identity/policies. Real x64/Win32 resource tests reject foreign/missing/ambiguous ownership without mutation. Actual Win32-host/x64-worker mixed-operation, cancellation and stale-file cases use the bound profile's targets/contracts and pass with checked cleanup.
- `PreparedLivePack` now loads an installed live profile and bounded compiled source, binds pack-owned resources, pins the approved worker and owns the retained session. An actual neutral split pack passes through production pack selection on x64 and Win32 hosts with an x64 LPAC worker: scalar publication, session-only INI updates, wrong-hash/foreign-owner refusals and source failure are verified. Temporary installation receipts and worker ACL/hash cleanup are checked. The subsequent opt-in DLL checkpoint below uses this same owner; Batman menu binding remains unfinished. `ScriptAssetReader` shares the startup/live bounded pinned reader; the rebuilt startup-opt-in DLL and full native suite pass.
- `LiveScriptProfile` parses independently installed worker approvals, exact numeric event contracts and explicit scalar/session-INI grants. Unknown capability kinds, malformed identity, duplicate events/fields and invalid shapes/ranges are rejected. The shared JSON parser now rejects duplicate object keys and caps recursive values at 64; x64/Win32 profile and existing pack/startup regressions plus the full native suite pass. Parsed grants are resolved by `BoundLivePack` and activated only through the explicit live opt-in described below.
- `LiveProposalRouter` now binds one retained worker's native event IDs to several preapproved targets, with exact captured identity, one-shot application and cancellation. Real Win32-host/x64-worker tests update a session INI and a scalar through the same retained interpreter; cancellation and stale-file regressions pass through routing with checked cleanup. Event-to-resource grants are loaded from independently approved runtime profiles by the prepared pack owner.
- The actual split-pack loader now retains `liveScripts` requests and their pack/build owners. Merge validation enforces one retained worker per pack, excludes mixed startup/live ownership, rejects profile collisions and shares the eight-worker aggregate budget. Real x64/Win32 loader fixtures and the rebuilt full native suite pass. Startup-only/default DLL builds continue to refuse live requests explicitly; `HelenLiveScripts=true` now enables the separately verified entry-thread path below.

- The opt-in DLL now owns `LiveScriptRuntime`, prepares and starts workers during the trusted entry handoff, and publishes bounded native submit/completion exports only after complete runtime initialization. Real proxy/DLL fixtures verify hook-visible scalar changes, session-only INI updates, foreign-thread and malformed-input refusal, and unpublished callbacks after failed activation. Worker-owning destructors are never run under loader lock; successful activation pins the DLL for process lifetime. This is native bridge activation, not the migrated Batman GFx menu, saved subtitles or graphics recipes.

Design and execution records:

Persistent-setting metadata now records pack-owned candidate paths and exact section/key authority separately from session route ownership. Actual Win32/x64 loader tests validate bounds, unsafe paths and cross-pack key conflicts while permitting different keys in the same file. The full native suite passes. These declarations alone grant no script access; physical binding, persistent transactions and initialization remain unfinished. See [persistent INI setting declarations](persistent-ini-settings.md).

Native persistent-setting capture now retains selected original bytes and physical file identity, rejecting foreign snapshots, changed selection/content and same-byte file replacement. Win32/x64 tests cover empty and UTF-16 configurations and bounded reads. This is read/preflight support only: it does not retain a write lock, grant script persistence, or complete subtitle migration.

A separate two-phase persistent-write primitive now retains a verified baseline through dependent publication, saves through an exclusive native handle, selectively synchronizes session keys and locks on uncertain settlement. Real file tests cover retained recovery, changed-file completion refusal and invalid-overlay synchronization failure. The actual production IAT fixture now invokes this owner, proving original/session separation and failure cleanup with hooks active. Trusted file IO uses a once-resolved native export table, not redirected executable imports. [Durable recovery records](persistent-ini-recovery.md) now survive forced fixture-process exit and block fresh writers, with independently checked before/after hashes. It is not yet a DLL script capability: host error reporting, scalar coordination and independent approval remain required. The in-place write is explicitly not crash-atomic; retained backup enables later explicit recovery.

The persistent subtitle save now uses generic `FileWriteRoutingTransaction::SynchronizeIniEdits` instead of replacing its entire session INI. An actual regression demonstrated that the old path erased unrelated same-file session settings. Selected synchronization preserves those settings and encoding, verifies the committed keys, and fails closed on invalid/uncertain settlement. Full native tests and the real live-DLL fixture pass; this is not yet a TypeScript persistence capability.

- [Full migration](superpowers/specs/2026-09-13-batman-pack-migration-design.md)
- [Policy implementation](superpowers/plans/2026-09-13-batman-pack-policy.md)
- [Retained interpreter implementation](superpowers/plans/2026-09-13-live-script-engine.md)
- [Live event framing and admission](superpowers/plans/2026-09-13-live-event-protocol.md)
- [Actual prepared live worker transport](superpowers/plans/2026-09-13-live-worker-transport.md)
- [Native mailbox and supervisor](superpowers/plans/2026-09-13-native-script-mailbox.md)
- [Native slot publication and real cross-bitness integration](superpowers/plans/2026-09-13-live-slot-publication.md)
- [Shared INI text extraction used by production settings](superpowers/plans/2026-09-13-ini-extraction.md)
- [Generic session INI publisher used by the live graphics adapter](superpowers/plans/2026-09-13-session-ini-extraction.md)
- [Captured asynchronous session INI baseline](superpowers/plans/2026-09-13-session-ini-baseline.md)
- [Bounded live INI target and restricted-worker integration](superpowers/plans/2026-09-13-live-ini-target.md)
- [Live pack admission and lifecycle conflict validation](superpowers/plans/2026-09-13-live-pack-admission.md)
- [Multiple approved operations in one retained worker](superpowers/plans/2026-09-13-live-operation-routing.md)
- [Strict host profiles and explicit native resource grants](superpowers/plans/2026-09-13-live-profile-grants.md)
- [Pack-owned native grant resolution](superpowers/plans/2026-09-13-bound-live-pack.md)
- [Installed live session and actual neutral split-pack proof](superpowers/plans/2026-09-13-prepared-live-pack.md)
- [Real proxy/DLL live activation](superpowers/plans/2026-09-13-live-dll-activation.md)
- [Selective subtitle persistence without losing session graphics](superpowers/plans/2026-09-13-selective-subtitle-persistence.md)
- [Persistent subtitle integration](superpowers/plans/2026-09-13-persistent-subtitle-integration.md)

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

The earlier read-only proof capability still reads a synthetic value. The separate
startup scalar path now has a real native subtitle slot and an approved installation
profile, but neither path is the general live bridge. The authoring proof runner
accepts generated development fixtures, not hostile archives through a production-grade
approval/pack loader. The full SDK, general approved recipe schema, live binding
resolution, live lifecycle integration and Batman TypeScript migration are unfinished.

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

Persistent subtitle/scalar publication now runs through installed approvals, own-pack resource binding and the real isolated worker on Win32 and x64 hosts. The real DLL fixture checks all six policy scales through a patched native probe, final persistent bytes, and recovery cleanup. Physical long-path admission and all-pack resolved key claims precede worker preparation. Both standalone persistence without session routes and combined persistence/session routing pass. Invalid approvals, scripts and unresolved recovery refuse activation. Earlier direct-target fixtures additionally cover deterministic cancellation and stale baselines. See the [persistent integration evidence](superpowers/plans/2026-09-13-persistent-subtitle-integration.md#installed-profile-and-real-dll-persistence-checkpoint).

Read-only saved-value initialization now runs through an explicit initialization-only event before supervisor Ready and hook publication. Actual DLL fixtures sample the patched scalar during host CRT initialization and verify original bytes before live edits. Present/missing values pass; malformed saved text, bad startup replies and unresolved recovery reject publication. Initialization events cannot be submitted through the live callback API. This establishes the generic startup mechanism, not actual Batman menu parity.

Bind the approved Batman GFx/menu callbacks to the entry-owned live session without
blocking menu reads on worker replies. Actual DLL lifecycle and native callback
exports now have neutral proxy/DLL coverage; Batman's callback-thread compatibility
still needs its game-specific integration check. Installed profile loading and
own-pack scalar/session-route binding have actual neutral fixtures. Atomic scalar
publication, operation cancellation and session-only INI proposals are implemented;
persistent subtitle menu integration and game-thread native recipe execution remain required. Keep native immediate
responses independent of worker round trips.
Then integrate saved/live subtitles and extract generic native graphics execution
services, wiring the tested TypeScript policies without mixing old/new backends.
Fresh package verification and manual Batman parity remain separate acceptance gates.

The pack-owned numeric layout and independently installed menu approval are now parsed and ownership-checked. `PreparedLivePack::TryDispatchMenu` exercises the actual record-to-native-read/event path with the restricted worker on both host architectures, including all six persistent subtitle values. The shared callback registry and generic x86 forwarding export now have actual-DLL single/multi-owner coverage, including duplicate callback refusal before worker start. The next concrete boundaries are shared inline hook installation/admission, UI status/cancellation and actual Batman frontend assets. See [the shared entry checkpoint](superpowers/plans/2026-09-14-shared-menu-entry.md); no installed game parity or migrated all-pack release is implied by the neutral fixtures.
