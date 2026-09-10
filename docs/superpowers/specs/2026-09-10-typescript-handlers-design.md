# TypeScript handlers and discovery tooling

Date: 2026-09-10
Status: architecture approved; standalone isolation, TypeScript/event and offline
discovery implementations are committed. Production integration and Batman
migration are not complete. See `../../scripting-status.md` for current evidence
and remaining gates.
Reference behavior: Batman V1 checkpoint `17a2215`.

Security revision: the user approved an out-of-process restricted script host
and strict capability bridge. This supersedes the original in-game interpreter
proposal. A separate process alone is not sufficient isolation.

## Purpose and approved direction

HelenHook should make mods easy to author without a custom C++ DLL build.
Authors use TypeScript, compile it to JavaScript, and ship the result with a
pack. Declarative packs remain sufficient for asset replacements and ordinary
patches. Scripts add game-specific coordination; native services provide the
mechanisms that cannot safely run in JavaScript.

Batman is the first migration and acceptance example, not a permanent special
case inside the core. A separate Batman native extension was considered but
rejected as the default authoring model. An eventual native escape hatch is
outside this first implementation.

## Scope and delivery boundaries

Deliver incrementally, keeping the working V1 installation unchanged:

1. Prove a restricted out-of-process JavaScript worker and narrow IPC boundary
   with a Windows x86 mock game host. Validate actual token/handle isolation,
   elevation refusal, lifecycle, errors, execution limits, and native immediate
   responses without worker round trips. No game writes in this step.
2. Build the authoring SDK and minimal read-only discovery CLI. Demonstrate a
   compiled TypeScript pack reading a validated fixture binding and responding
   to a declared event without C++ changes.
3. Extract reusable services and migrate Batman's menu/settings behavior,
   including subtitles, display changes, effects, and experimental PhysX.
4. Remove Batman dependencies from the core and default build. Verify feature
   parity before offering an installation for manual acceptance.

Each step gets its own bounded implementation plan. Step 1 must establish the
execution boundary before the larger migration begins. No automatic release,
live installation, new game launch, or claim of universal compatibility.

## Ownership

- Core owns pack lifecycle, bridge authorization, hook installation, file routing,
  D3D9 services, native execution plans, and resource lifetime.
- A trusted supervisor owns restricted worker launch, identity verification,
  IPC setup, resource budgets, and termination. Each pack trust domain gets a
  separate worker; interpreter contexts alone are not isolation between packs.
- SDK owns TypeScript declarations, build/validation tools, source-map support,
  examples, and structured diagnostics. TypeScript is compiled during development;
  end users do not need Node.js or a TypeScript compiler to run a mod.
- Handlers own game-specific paths, fingerprints, offsets, binding declarations,
  callback names, settings schemas, and coordination of host operations.
- Discovery CLI owns offline inspection and explicitly selected process reads.
  Its exploratory findings never automatically become trusted runtime bindings.

The native core exposes capabilities, not a Batman API with renamed methods.
No service may contain Batman fingerprints, addresses, INI names, or menu layout
assumptions. Game-specific ABI and object-layout declarations belong to bindings.
Native ABI adapters are limited and validated; arbitrary native invocation is
not part of the initial SDK.

## Runtime and threading

Embed JavaScript only in a separate restricted worker executable, never in the
game DLL. Do not expose a general Node.js environment. Use a runtime adapter
so the engine implementation does not become the public handler contract.
Engine selection is an explicit Step 1 evaluation: Windows build support,
license compatibility, memory/stack limits, interruption, source diagnostics,
and required ECMAScript support must pass fixtures before selection is final.
Do not commit to a library or version without checking its upstream sources.
The IPC wire format must support an x86 game independently of worker bitness.

Each worker has serialized script entry. Worker launch and bridge setup happen
outside DllMain. No concurrent entry or implicit nested invocation is allowed.
Reentry returns a defined error, not a deadlock.

Immediate game requests execute prevalidated native plans against native-owned
state at a declared owning-thread boundary, without waiting for the worker.
Arbitrary render, file-I/O, loader, and physics callbacks never enter JavaScript
or synchronously round-trip IPC. Script coordination uses event-driven bounded
messages. Asynchronous operations have explicit pending/completed/error states;
no polling timers or fabricated successful/stale reads to preserve appearances.
Initial plan registration completes before dependent hooks are published.

Budgets bound script execution and memory. An interpreter interruption cannot
cancel an arbitrary in-progress native engine call: native operations require
their own preconditions and failure semantics. No async work may outlive the
request that owns a synchronous game result.

## Windows isolation and administrator policy

Step 1 targets AppContainer-based OS isolation, evaluating low-privilege
AppContainer (LPAC) where supported. No network capabilities are granted.
Allow only the runtime assets and exact IPC resources required for execution;
do not grant a profile/Documents/game-directory tree to make startup convenient.
AppContainer can still access resources explicitly ACLed for its identity or
broad application-package groups. Verify effective access rather than promising
that a capability-free token can read absolutely nothing.

Use a Job Object for process count, memory/CPU constraints, and kill-on-close;
this is resource management, not an access-control security boundary. Apply
compatible process mitigations, deny child-process creation, and prohibit broad
handle inheritance. Do not pass game/process/token/thread handles into workers.
Keep executable/runtime assets separate from writable pack content and use
controlled image and dependency search paths.

Refuse scripted-pack startup in an elevated game by default. The initial slice
does not implement an elevated-game override. Future explicit support requires
a proven non-elevated launch path, not merely removing a few token privileges.
Validate worker AppContainer identity, integrity level, elevation, privileges,
and handles before executing pack code. If isolation cannot be established,
fail closed; never fall back to an ordinary child or an in-game interpreter.
No attempt to relaunch or change the game's privileges automatically.

The threat model includes malicious scripts and interpreter compromise, with
native bridge/supervisor/approved operation recipes trusted. It does not protect
against a hostile administrator, kernel compromise, or arbitrary untrusted
native code already loaded into the game. An elevated native bridge would remain
a privileged attack surface even when its worker is restricted.

## Typed host API and bindings

Use a versioned API, primitive values, explicit result types, and opaque handles.
Do not pass C++ containers, ownership-bearing pointers, or exceptions across the
script boundary. Native exceptions become structured errors; script exceptions
include handler identity and source location in the log, without MessageBoxes.

The worker invokes named, preapproved capabilities, not arbitrary addresses,
paths, symbols, shell commands, executable hook blobs, or native calls. A typed
write must target a host-issued field capability with a fixed type, range, owner,
allowed transition and lifetime; a function capability has fixed implementation
or an independently approved recipe. No worker message can extend these bounds.

Treat every incoming message as attacker-controlled. Enforce framing, maximum
sizes, schema/version, enum/range checks, request IDs, resource quotas, and
per-worker authorization before dispatch. Copy validated values before enqueueing;
revalidate native lifetime/state at execution. Use session-scoped handles and
generations so stale/replayed messages cannot mutate a new session.

Use local-only IPC with explicit restrictive ACLs and peer process/token checks.
If named pipes are selected, reject remote clients, guard first-instance creation,
and verify the expected worker rather than trusting a pipe name or PID alone.
Bind identity to the live process and launch session; do not use command-line
secrets as the sole authentication mechanism. Avoid client-driven impersonation
or any generic filesystem broker. Compatibility with AppContainer IPC must be
proven in Step 1; do not weaken ACLs to Everyone when a connection fails.

Deadlines bound queued requests and worker responses, but cannot undo completed
native effects. Reject stale work; record a definitive completion where possible,
otherwise report uncertainty. Worker death revokes capabilities and cancels
unstarted work. Native callbacks return documented safe errors/state without
waiting for worker recovery. No automatic retry of mutations or silent restart.

Initial capability groups:

- Pack lifecycle, logging, settings declarations, and request/event registration.
- Executable identity, module-relative binding resolution, typed checked reads,
  and expected-value writes through validated handles.
- Session file overlays, controlled INI updates, and integrity verification.
- Native hook plans, supported ABI descriptors, result marshalling, and explicit
  owning-thread execution requirements.
- Existing reusable display/D3D9 presentation services where their contracts
  are genuinely independent of Batman.

Bindings record module identity, supported executable hashes, RVA or validated
resolver, expected bytes, data type/width, permitted operations, and relevant
pointer-chain/lifetime requirements. Addresses are opaque typed handles, not
JavaScript Numbers; this avoids designing an x86-only pointer API.

Binding resolution must be unique and explicit. Reject mismatched fingerprints,
missing modules, unexpected instructions, invalid memory, and stale owners.
Heap pointers are resolved for their lifetime and never saved as reusable
addresses across reboots. A successful scalar write does not prove a subsystem
has reinitialized or streamed content has changed.

## Pack lifecycle and trust

Extend pack metadata with a handler entry point, host API version, declared
capabilities, build identity, and packaged script/source-map integrity metadata.
Validate paths beneath the pack root and resolve imports only from packaged
content and the host SDK. Do not expose ambient require, filesystem, network,
process creation, or arbitrary DLL loading.

Separate script approval from approval of privileged native binding recipes.
Moving an arbitrary memory-write or native-call description into pack metadata
does not make it safe. User-reviewed profiles fix executable identity, resources,
operations and parameter constraints before workers launch; scripts cannot mint
or alter profiles. Changes invalidate approval and require review. Hashes establish
integrity, not publisher trust. Native-capable recipes remain trusted content;
unreviewed arbitrary native recipes are not accepted by the restricted mode.

Initialize native services, validate bindings, then register and publish hooks.
On shutdown, block new entry, drain owned work, remove hooks, and only then
dispose script/native resources. Cross-pack references require explicit shared
ownership/dependencies; disabling one pack must not invalidate another's hooks.
Hot reload of installed native hooks is not part of the first release.

Reject failures before mutation where possible. After partial native mutation,
report uncertainty and prevent unsafe further operations; do not claim rollback
unless every affected operation has a verified inverse. Never conceal a failed
script by silently switching back to compiled Batman behavior.

## Developer and agent tooling

Start with a command-line interface that returns versioned JSON and concise
human-readable output. The same commands serve developers and agents; an editor
extension or agent-specific protocol adapter can be added later.

Discovery is a separate developer application, never a capability exposed to
shipped scripts or their bridge. Attaching to an elevated target requires separate
explicit developer authorization and is outside normal mod execution.

First commands cover executable fingerprinting, PE module/section inspection,
string lookup, disassembly/reference inspection, binding validation, and bounded
read-only memory snapshots for an explicitly selected process. Process identity
must be rechecked to avoid PID reuse. No remote calls, writes, injected code,
debugger attachment, or process launch are implicit in read-only commands.

Discovery output records input hashes, module-relative locations, expected bytes,
candidate count, tool/schema version, and supporting observations. Distinguish
candidates from validated bindings. A generator may produce a TypeScript binding
declaration, but publication requires explicit review and runtime validation.
Keep observations bounded; do not default to whole-process memory dumps.

Authoring tools type-check, bundle, validate metadata/bindings, and report errors
with source locations. Pin SDK/compiler dependencies and record build provenance.
Examples should demonstrate a small mod without exposing engine internals until
the author actually needs an advanced binding.

## Batman migration constraints

Move all Batman-specific runtime initialization, legacy command steps, display
response providers, graphics session policy, GFx layouts, and subtitle behavior
out of core projects. Its current communication ABI must remain behaviorally
compatible while implementation ownership changes.

Maintain session-only graphics, immediate menu reads, the label-only Apply row,
live resolution/fullscreen/VSync/effects, and the tested PhysX engine-field update.
Preserve existing subtitle persistence separately from session-only graphics.
Do not enable Stereo or broaden PhysX compatibility claims during migration.
Do not mix the old compiled backend and script backend in one active game session.

## Acceptance and verification

- A mod author changes settings/coordination/bindings and rebuilds the TypeScript
  pack without rebuilding HelenGameHook.dll.
- The core builds and initializes without Batman paths, classes, command names,
  addresses, or game-specific runtime initialization.
- A game-neutral fixture pack proves the API is not just a hidden Batman adapter.
- Existing declarative packs still work without scripts.
- A malicious fixture cannot access ungranted files, network endpoints, other
  processes or pack workers; spawn children; inherit a game/token handle; alter
  approved bindings; or bypass bridge limits. Test direct OS attempts from a
  native fixture in the same sandbox, not just absent JavaScript APIs.
- Elevated-game startup is refused before any script executes. Sandbox setup
  failure never launches an unrestricted worker. Job/token/ACL policy is inspected
  in addition to behavioral denial tests.
- Protocol tests/fuzzing cover malformed frames, integer/length overflow, unknown
  capabilities, peer spoofing, replay, queue exhaustion, disconnects and worker
  hangs. Resource attacks cannot induce indefinite game-thread blocking.
- Tests exercise wrong API versions, ambiguous bindings, unsupported executables,
  invalid handles, reentry, interruption, initialization failures, partial writes,
  teardown ordering, and cross-pack lifetime ownership.
- Discovery fixtures verify address/RVA mapping and clear ambiguity/error output.
- Existing runtime, routing, frontend, and session regression suites retain their
  behavioral coverage with tests moved to their proper owners.
- Batman manual parity is a final separate acceptance gate. Automated fixtures
  cannot establish visual effects, level transitions, or hardware compatibility.

## Non-goals for the first slice

General-purpose Win32/DirectX bindings; a complete FFI; arbitrary callback JS;
automatic address guessing or repair; a claim of protection from hostile native
recipes or administrator/kernel compromise; elevated-game overrides; hot reload;
an editor GUI; publishing/installing packs; migration of every game at once.

## Platform references

- [AppContainer isolation](https://learn.microsoft.com/en-us/windows/win32/secauthz/appcontainer-isolation): OS resource and process isolation model.
- [Restricted tokens](https://learn.microsoft.com/en-us/windows/win32/secauthz/restricted-tokens): token restriction is distinct from merely launching a child process.
- [Named pipe security](https://learn.microsoft.com/en-us/windows/win32/ipc/named-pipe-security-and-access-rights): explicit access control is required for the bridge.
- [Job Objects](https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects): grouping, limits and worker lifecycle controls.
