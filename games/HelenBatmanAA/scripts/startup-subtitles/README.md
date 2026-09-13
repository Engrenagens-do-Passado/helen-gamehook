# Experimental startup subtitle script

`handler.ts` maps Batman's six subtitle size states to `1, 1.5, 2, 4, 6, 8`.
The startup profile supplies one setting as `helen.input` and commits
the returned number to the native `subtitle.scale` slot before hook publication.

The real opt-in DLL now runs this through the isolated worker before native hook
publication. `Stage-BatmanStartupSubtitles.ps1` produces a separate payload with
the compiled script, native recipe/texture, exact worker approval and explicit
sandbox setup/removal tool. See `PACKAGE-README.md` for installation and limits.
Do not merge it with the working V1 pack or combine both subtitle backends.
This first script is startup-only, not a live menu setting implementation.

Compile with the repository's pinned authoring compiler:

```powershell
node tools/HelenScriptAuthoringProof/node_modules/typescript/bin/tsc -p games/HelenBatmanAA/scripts/startup-subtitles/tsconfig.json --outDir output/batman-startup-script
```

Build the native side from a Visual Studio developer PowerShell:

```powershell
msbuild HelenProxyDInput8/HelenProxyDInput8.vcxproj /p:Configuration=Release /p:Platform=Win32 /p:HelenStartupScripts=true /m:1
```

Build the worker using the verified QuickJS checkout described in
`tools/HelenScriptEngineEvaluation` (the existing evaluation CMake configuration
pins no OS modules into the interpreter):

```powershell
cmake --build output/script-source-green-a/build --config Release --target HelenStartupScalarWorker
.\games\HelenBatmanAA\scripts\startup-subtitles\Stage-BatmanStartupSubtitles.ps1 -OutputRoot "$PWD\output\batman-startup-new" -RuntimeBuildRoot "$PWD\bin\Win32\Release" -WorkerBuildRoot "$PWD\output\script-source-green-a\build"
```

The stage command compiles the handler again and requires a fresh output directory.
It includes only the current DLLs/worker, new manifests, compiled handler, the two
intentional native/texture assets, setup tool, instructions and a hash inventory.
No installed game files are read or changed by staging.
