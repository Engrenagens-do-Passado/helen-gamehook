# Startup script scalar implementation plan

> **For agentic workers:** Execute inline with superpowers:executing-plans and test-driven-development. Continue until the Batman pack/runtime slice exists; do not treat policy tests as the goal.

**Goal:** Produce an experimental TypeScript-driven Batman subtitle scale applied by the real native startup path.

**Architecture:** A bounded scalar proposal is evaluated in a disposable LPAC worker and committed once to unpublished Helen-owned slot storage. Trusted profile, worker approval and input capture are host-owned; scripts have no arbitrary address/file/native-call authority.

**Tech stack:** C++20 runtime, existing restricted worker, QuickJS-NG, TypeScript, PowerShell package/test tooling.

**Spec:** `docs/superpowers/specs/2026-09-11-startup-script-scalar-design.md`.

## Tasks

- [x] Add `StartupScalarCommit` to `include/HelenHook` / `HelenRuntime`. Test against real `RuntimeValueStore` through a standalone target before implementing. Constructor validates required slot and finite float32 bounds; `Commit(double)` consumes one attempt, rejects changed state and changes only the chosen slot.
- [x] Implement the typed scalar request/result worker session, reusing authenticated transport and bounded diagnostics without exposing proof-only APIs. Test wrong result type, NaN/infinity, protocol mismatch, failure and timeout.
- [x] Implement exact pinned worker-build verification before execution and a trusted startup profile distinct from untrusted script bytes. Do not rely on mutable successful-run receipts as publisher approval.
- [x] Resolve the proxy's loader-lock startup constraint with a tested one-shot handoff before adding worker launch to runtime initialization. Never launch or wait for the worker inside `DllMain`.
- [x] Extend pack definitions/loader and active pack startup with a declaration whose assets are scoped to its pack. Apply all required startup results before `BuildHookInstaller::Install`; reject failures without publishing dependent hooks.
- [x] Add a separate Batman subtitle TypeScript handler/profile using the supported executable fingerprint and existing native subtitle slot/hook. No legacy subtitle observer or startup command may run in that experimental pack.
- [x] Build and stage the DLL/worker/pack without touching the installed game. Verify runtime startup order, rejection paths, cleanup, declarative compatibility and actual Batman declaration integration. Preserve remaining security/manual acceptance gaps in the handoff.

## Current evidence

The existing slot registration occurs in `InitializeActivePackRuntime` before hook
installation. Legacy startup commands run later, so the experimental pack must
not retain `applySavedSubtitleSize` or the old observer path. `RuntimeValueStore`
already owns float32 storage consumed by hook relocations; no game-address write
capability is required for this first startup-only feature.

The source in `games/HelenBatmanAA/scripts/startup-subtitles/handler.ts` compiles
with the pinned local TypeScript compiler. `tools/HelenScriptRuntime` now contains
the scalar-only interpreter and authenticated scalar transport. Its first LPAC
integration run (`output/startup-scalar-green-a/report.json`) passed: compiled
Batman input `3` produced `4`, the worker exited successfully, cleanup completed,
and `StartupScalarCommit` updated real `subtitle.scale` storage while preserving
an unrelated slot. The deliberate red predecessor is in `startup-scalar-red-a`.

This remains a test supervisor, not game startup integration. It still uses the
fixture launcher and external recovery owner. Exact pre-launch worker approval,
production cleanup ownership, negative integration cases, pack loading and
startup wiring remain required. Do not stage this fixture launcher in the game.

## Current verified implementation checkpoint

- `StartupScalarCommit` rejects invalid constructor policies, nonfinite/out-of-range
  proposals, float32 rounding outside the approved range, stale values and repeats.
- `StartupScalarEngine` has only immutable `helen.input` and `helen.onReady`, uses
  a fresh bounded QuickJS context, rejects promises/jobs and enforces a shared
  absolute execution deadline. It does not run the old trusted fixture prelude.
- `ScalarSessionCodec` uses canonical 40-byte `HHSC` frames with distinct input /
  result directions, a nonzero 16-byte session and a finite binary64 payload.
- `ScalarSessionClient` checks LPAC self-policy and expected server PID. The host
  authenticates the retained worker and its token before delivering source/input.
- `PinnedWorkerImage` hashes the retained read-only image and keeps ancestor/file
  handles until exit. The real Windows sharing tests reject write/delete opens
  while pinned and verify release afterward. It does not grant approval itself.
- `output/startup-scalar-current-a/report.json`: compiled Batman handler input 3
  to native `subtitle.scale` 4, successful independent worker exit, exact cleanup.
- `output/startup-hash-green-a/report.json`: wrong expected worker hash refused
  before profile creation/process launch. The red predecessor accepted it and
  correctly failed the test (`startup-hash-red-a`).
- `output/startup-negative-{wrongtype,nonfinite,outofrange,throw,loop}-a`: all five
  real LPAC rejection cases passed, both native slots unchanged, cleanup true.
- SourceEnvelope, ReadyEvent, ScriptDiagnostic and ScriptCompletion regression
  executables were rebuilt and passed alongside all three new scalar unit suites.
- The real `HelenRuntime.vcxproj` Release/Win32 build passed with the new native
  commit implementation included in `bin/Win32/Release/HelenRuntime.lib`.

The test caller supplies an expected worker hash to exercise enforcement. This
is not publisher attestation or the production trusted profile/approval mechanism.
An adversarial worker that sends a valid value then exits nonzero still deserves
an explicit integration test before delivery; the current host checks its exit.

## Bootstrap constraint found during integration tracing

`HelenProxyDInput8/HelenProxyDInput8.cpp` calls `HelenInitialize` from process attach,
or calls `HelenInitializeAtStartup` which itself calls the same initializer. Thus
putting a worker wait in `InitializeActivePackRuntime` as originally located would
put that wait beneath the loader lock. The new opt-in bootstrap below avoids that path.

`ProxyBootstrapCoordinator` is not an adequate drop-in solution: it can retry failed
initialization, wait indefinitely, and race hook publication with game startup.
`InlineHook` also requires externally excluded concurrent execution and complete
relocation-safe instructions. Do not defer initialization to an arbitrary timer or
background thread and assume these requirements hold.

`EntryPointBootstrap` now implements a native, one-shot x86 process-entry handoff
after DLL initialization. It restores the original five entry bytes before calling
the initializer, so it never copies/relocates a partial original instruction into a
trampoline. The handoff saves/restores integer registers, flags and FPU/SSE state;
pins its dependencies; and retains patch recovery ownership until restoration.
Failure is terminal, late/dynamic arming is refused, and no callback runs in attach.

`HelenGameHook/EntryBootstrapRuntime.cpp` and the proxy use it only when built with
`/p:HelenStartupScripts=true`. The ordinary V1 source build retains its existing
bootstrap. The script mode cannot be combined with `HELEN_ENABLE_STARTUP_HOOKS`,
whose authorization window is specifically loader-lock-only. Proxy exports query
the terminal result instead of retrying `HelenInitialize`.

Verified under `output/bootstrap-red-a/build/Release`:

- `HelenEntryBootstrapHost`: the real entry handoff finishes before executable CRT
  initialization; original entry bytes are restored before callback work; duplicate
  arming is refused; a newly created native thread runs and exits during the callback,
  proving the loader lock has been released.
- `HelenEntryBootstrapFailureHost`: callback failure remains terminal, without
  preventing the original executable entry/CRT from running.
- `HelenDynamicBootstrapHost`: late LoadLibrary neither initializes nor changes the
  running executable's entry bytes.
- `HelenRealRuntimeBootstrapHost`: imports the actual opt-in `dinput8.dll` and
  `HelenGameHook.dll`, verifies runtime success before its CRT initialization, and
  emits `RealRuntimeEntryBootstrap` Pass. Its real runtime log confirms command
  surface/module-routing initialization and `HelenInitialize complete` with no pack.
- Actual Release/Win32 proxy/runtime build passed. Four existing LNK4104 proxy COM
  export warnings remain; they are not new script or bootstrap errors.
- Read-only `dumpbin /imports` confirmed Batman's supported executable statically
  imports DINPUT8.dll / DirectInput8Create; `/headers` reports x86 and entry RVA
  `0x0163826F`. Batman was not launched or modified.

The real-runtime test currently has no active pack and does not yet launch the
scalar worker. Production profile ownership, pack activation and the combined
runtime/worker/slot test remain outstanding; the bootstrap result is not completion.

The repository `bin/Win32/Release` DLLs currently contain the opt-in bootstrap build.
Do not treat that directory as a freshly verified V1 installation package.

Production cleanup ownership also remains open. A possible design is installation-
owned LPAC identity and exact worker read ACL, with runtime launching only already
prepared resources and changing no profile/ACL state. That would avoid a game crash
leaving temporary startup grants behind, but must be implemented and tested before
the fixture supervisor can be replaced in a real pack.

## Integrated implementation (supersedes the earlier component checkpoints)

The production path now exists in `HelenGameHook/StartupScriptRuntime.cpp` and is
called after config/slot registration, before file/native/graphics hook installation.
Only the opt-in process-entry initialization thread may invoke it. Ordinary builds
explicitly reject requested startup scripts; packs without requests keep their
existing activation path. Profiles are strict, bounded host documents selected by
pack/build ownership. Script bytes are read from the pack, with pinned ordinary
ancestors and a bounded single-link leaf. Worker bytes/ancestors remain pinned
against modification through independently checked process exit.

`PreparedScalarHost` / `PreparedWorkerLauncher` make no persistent profile/ACL
changes. Explicit `Set-StartupScriptInstallation.ps1` prepares one generated owned
container and the worker's read/execute ACE. Its receipt records original/installed
ACLs and worker identity. Removal refuses changed identity/permissions and restores
the exact original ACL before deleting the owned profile. An ambiguous interrupted
setup is an explicit inspection/recovery case, not silently adopted ownership.

### Actual proxy/DLL/worker/hook evidence

`bootstrap-tests/Stage-ScalarRuntimeFixture.ps1` stages the real Win32 DLL and proxy
with a fingerprinted x86 executable containing a native floating-point probe. The
real pack installer detours that probe to load `subtitle.scale` from real runtime
storage. `Test-ScalarRuntime.ps1` uses the explicit setup/removal tool around the
actual process. It does not call `StartupScalarCommit` directly or mock startup.

- `output/actual-script-red-b`: real hook returned its initial 1.5, not expected 4,
  before script activation was wired. This is the deliberate missing-feature red.
- `output/actual-script-case-valid-a`: compiled Batman handler input 3, actual
  native hook returned 4; runtime completed before host CRT; setup cleanup passed.
- `output/actual-script-case-{outofrange,wrongtype,wrongowner,wronghash,loop}-a`:
  each rejects for its specific logged reason, runtime remains unsuccessful and
  original probe returns 1 (the hook was never published); exact cleanup passes.
- `output/actual-script-nonzero-a`: adversarial authenticated worker sends 4 then
  exits 7. Host rejects the otherwise valid reply; original probe remains intact.
- Bootstrap success/failure, dynamic-attach refusal and actual no-pack runtime
  cases were rerun successfully after adding the initialization-thread guard.
- `output/batman-startup-scripts-a`: separate Batman payload produced by
  `Stage-BatmanStartupSubtitles.ps1`; production pack loader/active-set tests pass,
  pack-scoped blob/texture resolve, and no legacy commands/observers/bindings remain.
- Read-only hashing reconfirmed the installed Batman EXE matches the staged pack's
  exact supported SHA-256. No Batman file was changed and the game was not launched.

The supplied setup profile approves this exact local build; it is not publisher
attestation. The JavaScript isolation is not a sandbox for arbitrary native packs
or DLLs. The native DLL still contains the preexisting Batman C++ services; this
slice does not claim their full migration, live menu scripts or general production
security certification. Manual installation and in-game visual acceptance remain
separate opt-in actions, as specified. The staged README explains them.

### Completion audit for the requested simple Batman implementation

- Real runtime startup, not only a supervisor: actual proxy/DLL/LPAC/hook test
  passes with the compiled Batman handler; the red predecessor observed 1.5.
- Trust boundary and timing: actual rejection cases preserve the original hook;
  bootstrap tests prove before-CRT execution after loader release; profile/codec/
  scalar/engine/pinned-file tests pass on fresh reruns.
- Resource ownership: all seven combined positive/negative cases complete exact
  ACL restoration and owned profile removal. Interrupted installation ambiguity
  remains explicitly documented, with no automatic ownership guess.
- Actual Batman deliverable: the separate staged pack passes production loading,
  resolves its two intentionally reused native/texture assets, and excludes old
  subtitle writers. The installed game's hash matches its declared fingerprint.
- Build identity: final Release/Win32 proxy/runtime build succeeds; all 14 staged
  payload files match their inventory, and DLL/worker hashes match build outputs.
- Regressions: SourceEnvelope, ReadyEvent, ScriptDiagnostic, ScriptCompletion,
  StartupScalarEngine, ScalarSessionCodec, PinnedWorkerImage, StartupScriptProfile,
  StartupScalarCommit and StartupScriptPack tests pass. No-pack bootstrap passes.
- Scope limits: no Batman launch/installation or visual claim; no live menu-script
  support, complete native Batman migration, publisher attestation or independent
  security-review claim. Changes remain uncommitted on the requested main branch.

## Follow-up: repeat installation

`Test-StartupScriptReinstall.ps1` reproduced a second-install failure after a fully
successful removal (`output/script-reinstall-red-a`): CreateNew encountered the
retained completed receipt. Setup now archives only a `Removed` receipt whose
worker path/hash, container, schema and original ACL still match. The historical
receipt is retained byte-for-byte; a new CreateNew still refuses competing setup.
Receipt directories are pinned ordinary descendants before mutation. Active or
ambiguous receipts are not treated as completed installations.

`output/script-reinstall-guards-a` passes two actual runtime cycles and ten refusal
cases (active/incomplete phases and mismatched identity/ACL/schema), preserving
original permissions and history. This is not automatic interrupted-setup recovery.

Final follow-up evidence: `output/script-reinstall-final-b` passes the two real
runtime cycles and all ten refusal cases with directory pins enabled. Receipt
directory handles deny deletion/replacement but permit child-file operations;
read-only sharing had correctly prevented receipt archival in `final-a` and was
fixed without releasing namespace ownership. `script-setup-reparse-red-b` proves
the directory guard catches a real previously accepted junction; both
`script-setup-reparse-final-config` and `script-setup-reparse-final-profiles` refuse
redirection without profile/ACL/receipt changes. Test junctions were removed and
their fixture directories restored.

The current staged payload is `output/batman-startup-scripts-c`, superseding the
earlier a/b snapshots. All 14 inventory entries verify, both setup files match
the tested source, and the production Batman pack loader passes on this payload.

## Installation and in-game acceptance

On September 11 the user authorized installation of subtitle sizing in Batman.
The previous 146 files (complete Helen folder plus both DLLs) were hash-verified
in `output/batman-before-typescript-20260911-a`. Only the experimental TypeScript
subtitle pack was installed; the previous subtitle/graphics packs remain backed up,
not enabled alongside it. All 11 installed payload files, the owned sandbox setup
receipt and worker ACL were verified, and the production loader accepted the
installed pack. No game was automatically launched during installation.

On September 13 Helena reported: "yep, the size is scale 4". This supplies the
manual in-game acceptance for the first startup TypeScript subtitle feature.
Live scripting, complete Batman-native-code migration and independent security
certification remain outside this slice. The earlier uncommitted/not-installed
notes above describe intermediate checkpoints, not this accepted handoff.
