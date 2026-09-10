# TypeScript handlers and discovery tooling

Date: 2026-09-10
Status: proposed architecture for user review; implementation has not started.
Reference behavior: Batman V1 checkpoint `17a2215`.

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

1. Prove an embedded JavaScript runtime and typed host boundary in controlled
   Windows x86 fixtures. Include lifecycle, errors, execution limits, and a
   synchronous primitive request/response example. No game writes in this step.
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

- Core owns pack lifecycle, script instances, hook installation, file routing,
  D3D9 services, diagnostics, and resource lifetime.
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

Embed JavaScript in the existing native runtime, rather than introducing a
separate Node.js process or a timing-dependent IPC loop. Use a runtime adapter
so the engine implementation does not become the public handler contract.
Engine selection is an explicit Step 1 evaluation: Windows x86 build support,
license compatibility, memory/stack limits, interruption, source diagnostics,
and required ECMAScript support must pass fixtures before selection is final.
Do not commit to a library or version without checking its upstream sources.

Each handler has an isolated script context with serialized entry. Runtime
creation and evaluation happen outside DllMain. No concurrent entry or implicit
nested invocation is allowed. Reentry returns a defined error, not a deadlock.

Synchronous game requests execute only at a declared, validated owning-thread
boundary where the game needs an immediate result. Arbitrary render, file-I/O,
loader, and physics callbacks execute native plans, not JavaScript. Notifications
that do not need synchronous results can be delivered at explicit safe points;
never introduce polling timers to make immediate menu reads work.

Budgets bound script execution and memory. An interpreter interruption cannot
cancel an arbitrary in-progress native engine call: native operations require
their own preconditions and failure semantics. No async work may outlive the
request that owns a synchronous game result.

## Typed host API and bindings

Use a versioned API, primitive values, explicit result types, and opaque handles.
Do not pass C++ containers, ownership-bearing pointers, or exceptions across the
script boundary. Native exceptions become structured errors; script exceptions
include handler identity and source location in the log, without MessageBoxes.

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

Treat native-capable mods as trusted code. Capability restrictions and an
interpreter context reduce mistakes; they are not a security sandbox against a
malicious mod with native bindings. Hashes establish integrity, not publisher
trust. The tooling must make this distinction clear.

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
automatic address guessing or repair; a hostile-code sandbox; hot reload;
an editor GUI; publishing/installing packs; migration of every game at once.
