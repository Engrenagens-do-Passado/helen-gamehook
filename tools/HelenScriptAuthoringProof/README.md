# TypeScript authoring proof

This is a development fixture, **not an installable Batman pack or the final SDK**.
It proves that a TypeScript script can change without rebuilding native binaries,
then execute in the existing LPAC worker through a narrow read-only bridge.

The fixture registers `helen.onReady(() => ...)`, then reads
`helen.readSnapshot()`, returning the fixture value 42 once.
Registration is allowed once during source initialization. The worker invokes
the callback once after successful initialization, under the same execution
deadline. The callback returns 42 for this proof; callback exceptions fail the
run. Promise returns and queued jobs are rejected, not silently scheduled.
There is no filesystem, network, process, address, or arbitrary native-call API.
Type declarations provide editor/compiler feedback; native validation and OS
isolation remain the enforcement boundary.

## Build a fixture pack

Run from the repository root with Node.js available for development:

```powershell
npm.cmd ci --prefix tools/HelenScriptAuthoringProof --ignore-scripts --no-audit --no-fund
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/HelenScriptAuthoringProof/Build-FixturePack.ps1 -OutputRoot C:\dev\helenhook\output\my-typescript-pack
```

Edit `handler.ts`, then build to a new output directory. The result is one
`handler.js` and a canonical `manifest.json` containing its SHA-256 digest and
the fixed proof capability. Do not hand-edit the manifest; rebuild it.
Node and TypeScript compile the source but never execute the emitted handler.
Neither is used in the game or worker at runtime.

## Run with already verified native binaries

Use an existing successful native run receipt created by
`tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1`, built with ready-event support. The current engine
source checkout must still match its pinned revision. Use a fresh output folder:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1 -SourceRoot C:\dev\helenhook\output\quickjs-ng-v0.16.0-evaluation -OutputRoot C:\dev\helenhook\output\my-typescript-run -Restricted -SupervisorPlatform Win32 -PreparedNativeRoot C:\dev\helenhook\output\ready-worker-green-a -PackRoot C:\dev\helenhook\output\my-typescript-pack
```

`-PreparedNativeRoot` verifies and copies the exact recorded binaries; it does
not run a native build. The runner checks the copied hashes again, validates the
pack before launching, and checks worker hash/ACL restoration and fixture cleanup.
Its report records `packSha256` and `nativeRebuilt: false`.

For the first native build, replace `-PreparedNativeRoot ...` with `-BuildRoot`
pointing to an existing evaluation CMake cache, or omit both to build from scratch.
The native supervisor accepts only bounded source bytes; no pack directory is
granted to the worker.

## Limits

- This proof accepts only explicitly selected generated packs beneath repository
  `output`, with the exact proof API/capability and a 4088-byte source limit.
- The file reader rejects observed reparse points and captures files with
  write/delete sharing denied. It is not a production pack-directory race-proof
  loader; ancestor-handle pinning and hostile archive ingestion are not claimed.
- Manifest hashes prove byte integrity, not publisher trust. Production approvals,
  imports/bundling, asynchronous events, promise-job budgets, source-map diagnostics,
  discovery, real bindings, and Batman migration remain separate work.
- Native sandbox aggregate acceptance remains Blocked by the separate Winsock
  setup probe. These fixture successes are not a sandbox security certification.
- No game is launched or changed by these tools.

## Tests

`Test-Authoring.ps1` checks valid compilation and rejected API/global misuse.
`Test-PackValidation.ps1` checks manifest/source rejection.
`Test-PackLaunchRefusal.ps1` verifies tampered source is refused before native run
setup. Each accepts a fresh `-OutputRoot`; launch refusal also requires
`-SourceRoot` and `-PreparedNativeRoot`.
