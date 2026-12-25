# Live Pack Admission Implementation Plan

> Use executing-plans inline on main. Keep installed packs and history unchanged.

**Goal:** Make the actual pack loader retain explicit live-profile requests, reject conflicting lifecycle ownership, and fail closed in runtimes without live activation.

**Architecture:** Build manifests request `liveScripts` by safe profile ID. The active pack set retains ordered requests and their original loaded pack/build owners. A pack cannot request both startup-only and retained-live workers: one worker owns its script trust domain. Live profile IDs are exclusive across packs and share the existing eight-script aggregate budget. Pack declarations request authority; independently installed profiles must still grant it.

**Tech Stack:** Existing C++20 split pack loader, native aggregate validator and CMake/Win32 regressions.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, staged live bridge and one-worker-per-pack ownership.

## Work

- [x] Extend `tests/HelenRuntime.Tests/StartupScriptPackTests.cpp` to load `liveScripts:["hud.live"]` through `PackRepository`, retain pack/build ownership through `ActivePackSetBuilder`, reject malformed/duplicate/oversized declarations and cross-pack profile collisions, reject mixed startup/live lifecycle declarations, and retain non-script compatibility.
- [x] Run `HelenStartupScriptPackTests` and observe missing live declaration behavior before implementation.
- [x] Add `LiveScriptIds` to `BuildDefinition` and `ActivePackSet`. Parse a bounded safe-ID array in `PackRepository`. Validate at most one live profile per pack, a shared aggregate budget of eight script workers, and unique profile ownership in `ActivePackSetBuilder` even for programmatically constructed inputs.
- [x] In `HelenGameHook.cpp`, refuse requested live profiles explicitly before any pack hook publication until activation is implemented; never silently run the old backend for a new live pack.
- [x] Build and run real loader tests on x64/Win32, plus full native runtime regressions.

Next required integration: independently installed live profile admission, retained session ownership and native menu delivery using the preserved requests. Admission alone is not runtime integration or migration completion.

Example accepted build field: `"liveScripts":["hud.live"]`. Examples rejected: null, numeric or object field; empty, traversal or duplicate ID; two live profile IDs in one pack; startup and live requests in one build; two active packs claiming the same ID. No enabled live request is silently ignored by the current DLL.

## Evidence

The first build failed on missing `LiveScriptIds` members in the real build/active pack types. After implementation, actual loader/merge fixtures passed in x64 and Win32, including exactly eight retained workers accepted and a ninth startup worker refused. Final fixture directories: `output/live-pack-admission-final-52f890bbd2d34261b941e6cb90724d47` and `output/live-pack-admission-final-d24368cfe19e4863bd04fe9c45e48e05`.

Full Release/Win32 native runtime and DLL build with `HelenStartupScripts=true` succeeded. The rebuilt `HelenRuntimeTests.exe` returned PASS, including Batman partial/recovered/failed-save sync, generated protocol and routing child tests. `git diff --check` reported no whitespace errors (existing LF/CRLF conversion warnings only). No installed game file or commit changed.
