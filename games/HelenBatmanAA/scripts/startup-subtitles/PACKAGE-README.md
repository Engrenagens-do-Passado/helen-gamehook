# Experimental Batman TypeScript subtitles

This separate startup-only pack runs `scripts/handler.js` in the restricted x64
worker. The native x86 DLL accepts its bounded numeric result before publishing
the existing subtitle hook. No JavaScript runs on rendering/menu callbacks.

Default setting `3` maps to scale `4`. Values 0–5 map to 1, 1.5, 2, 4, 6, 8.
This package has no live subtitle menu, old observer, INI writer or startup command.
It deliberately retains the existing native hook blob and subtitle font texture.

## Installation (manual opt-in; not performed by staging)

Close Batman first. Back up the **entire existing** `Binaries/helengamehook` folder,
`Binaries/dinput8.dll` and `Binaries/HelenGameHook.dll` outside the game directory.
Move the existing Helen folder aside: do not merge this payload with V1 or leave
its old `packs.json`/subtitle backend active. Copy this package's `Binaries` contents
into Batman's `Binaries` directory. Only Steam GOTY executable SHA-256
`4DAC1F5E2AC6710B7378FDCE74601F616F4753E3756CB5FDA63C7519CC2EB028` is supported.

From this package directory, explicitly prepare the isolated worker:

```powershell
.\setup\Set-StartupScriptInstallation.ps1 -Action Install -ProfileId batman-aa-subtitle-startup -HelenRoot 'C:\Program Files (x86)\Steam\steamapps\common\Batman Arkham Asylum GOTY\Binaries\helengamehook'
```

Setup needs permission to change the copied worker's ACL; use an administrator
PowerShell for setup only if required by the install directory. **Run the game
normally, not as administrator**: the worker launcher refuses elevated hosts.
Setup creates one owned AppContainer profile and grants that SID read/execute on
the worker only. Runtime startup never creates profiles or changes ACLs.

The host profile records approval of the exact local worker build. This is not
publisher signing or a completed security audit. Do not trust arbitrary native
packs/DLLs merely because the JavaScript worker is isolated.

## Script changes

In the source repository, edit
`games/HelenBatmanAA/scripts/startup-subtitles/handler.ts`, then compile using:

```powershell
node tools/HelenScriptAuthoringProof/node_modules/typescript/bin/tsc -p games/HelenBatmanAA/scripts/startup-subtitles/tsconfig.json --outDir '<installed pack directory>\scripts'
```

Restart Batman to evaluate the changed script. No DLL rebuild or worker reapproval
is needed for a script-only change. The worker sees only `helen.input` and
`helen.onReady`; it cannot select paths, addresses or native calls.

Check `Binaries/helengamehook/logs/HelenGameHook.log` for `[startup-script]` and
`committed scalar=4 before hook publication`. Visually confirm subtitle size in
game; staging/fixture tests do not substitute for that visual acceptance.

## Removal

Close the game, then run the same setup command with `-Action Remove` **before**
moving/deleting the worker or changing the trusted profile. It restores the exact
original worker ACL and removes only the recorded owned profile. Receipts remain
for inspection; changed ACLs, hashes or ambiguous interrupted setup are refused,
not silently repaired. Restore your backed-up V1 files/folder afterward.

You can install this same experimental package again after a completed removal.
Setup first verifies that the worker identity and restored permissions still match,
then archives the completed receipt as `*.installation.history.<id>.json`. Active,
incomplete or mismatched receipts are never archived to make setup proceed.

An interrupted setup may require receipt inspection. Do not delete arbitrary
AppContainer profiles or rerun setup by removing its receipt. This experimental
tool intentionally does not guess ownership after an ambiguous interruption.
