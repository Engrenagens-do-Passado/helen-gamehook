# Helen GameHook

## Arkham accessibility projects

See the [Arkham handoff](docs/arkham-handoff.md) for verified results, open issues and coordination across the four mods.

Clone all four adapters at their pinned commits. Use a new directory for this layout. Back up any existing work before migrating from the former embedded Asylum folder.

~~~sh
git clone --recurse-submodules https://github.com/Engrenagens-do-Passado/helen-gamehook.git
cd helen-gamehook
git submodule status
python -B tools/check_sources.py . --recursive
~~~

[Asylum](https://github.com/Engrenagens-do-Passado/batman-aa), [City](https://github.com/Engrenagens-do-Passado/batman-ac) and [Origins](https://github.com/Engrenagens-do-Passado/batman-ao) currently build together with the Win32 host. [Knight](https://github.com/Engrenagens-do-Passado/batman-ak) runs a separate x64 D3D11 panel. See the [campaign evidence](docs/accessible-captions.md) for coverage and limitations.

Use [HelenCaptions](tools/HelenCaptions/README.md) to build local catalogs. Set the DemakeHarnessRoot environment variable to a checkout of demake-harness containing src/Unreal3/Unreal3.csproj. Use .NET 10 for the importers and Node 24 for [GameAccessibility](tools/GameAccessibility/README.md). Run npm ci and npm test from tools/GameAccessibility. Asylum additionally needs the original English startup package, FFDec and the local GFx build inputs described in its repository. The projects contain source and recipes. Keep installation files, compiled packs, media, databases, indexes and screenshots local.

Before publishing, run the source check above and inspect the staged diff in each repository. The check scans the index, including file types, binary content and common secret patterns. It cannot establish redistribution rights. Push the mod's reviewed commit before updating its submodule pointer. Older revisions predate this source-only layout. Use the current tree for development.


`Helen GameHook` is a generic Windows game-hook runtime intended to be dropped next to a game executable through a proxy DLL such as `dinput8.dll`.

This repository currently contains:

- `HelenRuntime`: shared utility/static library
- `HelenGameHook.dll`: generic runtime/dispatcher
- `dinput8.dll`: proxy bootstrap DLL
- `games/HelenBatmanAA/scripts/live-graphics`, `live-subtitles`, and `skip-videos`: maintained Batman pack sources; see the [current workflow](games/HelenBatmanAA/README.md)
- `tools/HelenGameHook.Editor`: C# GUI/editor skeleton

## Intended architecture

1. The game loads `dinput8.dll`.
2. The proxy forwards `DirectInput8Create` to the real system `dinput8.dll`.
3. The proxy also loads `HelenGameHook.dll`.
4. `HelenGameHook.dll` discovers patch packs in `helengamehook\packs\` next to the game executable.
5. The runtime selects enabled packs whose executable declarations and exact build fingerprints match the current process, validating their combined ownership.
6. The runtime exposes generic commands, patch primitives, and config plumbing to that pack.

## Current status

This is a working Batman-first vertical slice, not a finished general-purpose framework. It includes:

- proxy bootstrap
- runtime logging
- JSON pack loading
- pack discovery and build matching
- virtual file replacement in RAM
- declarative command execution
- native blob-backed hook installation
- isolated TypeScript pack policy with bounded, host-approved native operations

The old Batman-specific native backend is no longer linked into the runtime. Legacy pack declarations under `games/HelenBatmanAA/helengamehook/packs` are preserved historical inputs, not current release packages. The three-pack migration has automated normal-DLL coverage; final staging and gameplay validation are tracked in the [migration evidence](docs/superpowers/plans/2026-09-14-native-menu-catalogs.md).

## Shared accessible captions

The [caption renderer and Arkham validation notes](docs/accessible-captions.md) cover Arkham Asylum, City, Origins and Knight. The native library can render a caption panel offscreen. In-game presentation and event capture still need verification for each title.

## Live game navigation tools

Do not drive Batman or any other game with ad-hoc OS-global keyboard automation such as PowerShell `SendKeys`, `System.Windows.Forms.SendKeys`, or scripts that only call `SetForegroundWindow` and then type. Those inputs can land in the wrong foreground app.

Use the HelenUI navigation tooling instead:

- `C:\dev\helenui\plugins\navigator-service`: the session-based navigation plugin/service for capture, recognition, targeted keyboard input, and project-driven navigation.
- `C:\dev\helenui\plugins\screenshot-cli`: window capture helper used by the navigation service and diagnostics.
- `C:\dev\helenui\plugins\recognition-cli`: recognition pipeline for matching screenshots against HelenUI project JSON.

For Batman live tests, start a navigator session against the `ShippingPC-BmGame.exe` window and let `navigator-service` send inputs through its session API or `navigateToScreen` flow. If a one-off diagnostic script is needed, it must call the navigator service or a targeted input primitive, not global `SendKeys`.

It does not yet include:

- a finished developer GUI workflow
- broader multi-game tooling
- a polished public modding SDK

## Build

Open [HelenGameHook.sln](C:\dev\helenhook\HelenGameHook.sln) in Visual Studio 2022 and build `Release|Win32`.

Output layout:

- `bin\Win32\Release\dinput8.dll`
- `bin\Win32\Release\HelenGameHook.dll`
- `games\HelenBatmanAA\helengamehook\packs\batman-aa-subtitles`
- `tools\HelenGameHook.Editor`

## Next steps

1. Clean up the Batman-first runtime slice.
2. Normalize the Batman pack/tooling layout under `games\`.
3. Continue generalizing pack authoring without reintroducing per-game DLL logic.
