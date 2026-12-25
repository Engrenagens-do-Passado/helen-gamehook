# Session INI Publication Extraction

> Execute inline on main with tests first. No installation or commit.

**Goal:** Make the real session-only graphics writer consume a game-neutral, named INI edit service that can also serve approved script operations.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

**Architecture:** `IniValueEdit` holds immutable validated ASCII section/key/value text. `SessionIniOverlay` owns no game policy: it resolves one approved redirected route, stages all edits, verifies them, and publishes through the existing routing compare-and-replace operation. The original file is never a write destination. `StagedFileCopy` owns the private sibling lifetime. `SessionGraphicsOverlay` becomes a thin Batman draft-to-edit adapter until that mapping is replaced by the TypeScript policy.

Preserve Win32 profile editing here, including final newlines and original ANSI/UTF-16 encoding. The separately extracted text codec has deliberately different canonical output formatting and must not silently change this established session writer's byte contract.

## Implementation

Create `include/HelenHook/IniValueEdit.h`, `SessionIniOverlay.h`, `StagedFileCopy.h`; create implementations under `HelenRuntime`. Remove the old game-local staging helper after migration. Modify the core project and session build/test entry points.

Interfaces: `IniValueEdit(wstring section,wstring key,wstring value)` with immutable Section/Key/Value; nonempty bounded printable ASCII, no line/key/section injection, no edge whitespace. `SessionIniOverlay(FileWriteRoutingService&,filesystem::path original)`; `RequirePath() const`; `Stage(span<const IniValueEdit>) const`; `ReadBytes(path)` for existing integrity callers. Stage refuses duplicate case-insensitive section/key edits and batches above 64 before touching staging files. `StagedFileCopy(source)`/`GetPath()`/`Close()` owns private sibling cleanup; explicit Close reports errors, destructor logs secondary cleanup failure during unwinding.

- [x] Add neutral real-file test cases: ANSI and UTF-16 exact output, unchanged original, repeat/reverse edits, missing-key batch refusal without partial publication, duplicate edits, newline injection, tracked-open refusal and invalid route ownership.
- [x] Observe absent generic implementation. Extract session mechanisms without Batman fields, section names, encodings or draft types; retain route-policy checks, captured-byte comparisons and verified readback.
- [x] Replace the production Batman adapter's transaction implementation with named edit construction and a call to SessionIniOverlay. Move private staging ownership into the core, updating all build references.
- [x] Build the runtime, run neutral Ini and existing Overlay/Delta/Backend/Payload/Physx fixtures; verify actual session candidate builds with the changed source graph. Record test paths/results and remaining script binding work.

This is a native service boundary, not a general worker filesystem capability. Approved profiles, lifecycle/resource claims and queued script operations still have to restrict which target and edits a worker may request. Preserve current native failure lockout behavior; do not infer full TypeScript migration from these tests.

## Evidence, 2026-09-13

- Neutral test first failed with the absent shared publisher header. Final expanded
  neutral fixture `output/session-ini-e69b2bd093064e9ebecba7e355559dd1` passed:
  64-edit success/65-edit refusal against existing keys, invalid syntax, exact
  ANSI/UTF-16 output, original preservation, failed cleanup reporting and no leaked
  staging files are exercised, along with the originally planned cases.
- Existing fixtures passed after the Batman adapter switched to the shared service:
  - Overlay: `output/session-overlay-9b68515834ee4336ae910f1612419e5d`
  - Delta: `output/session-delta-b21dae9bd5d04b67acbf5adadf69416a`
  - Backend: `output/session-backend-20221d2c232d4ae9810bae351fd14388`
  - Payload: `output/session-payload-3588855f5fe84b7185d91879a1b4335c`
  - Physx: `output/session-physx-d5f24f51a0374d2b8fb6e4420fc7f7ea`
- Fresh actual session build: `output/session-ini-extraction-native-a`.
  Its build log includes the shared service, edit and staging objects together with
  the real session backend/native adapter. Source hashes are checked before/after
  compilation by the build script and retained in `source-manifest.json`.
  - HelenGameHook.dll: `0444015EC1503EE571976B83A48C40D62ACC694099A1810B74483D4368867C74`
  - dinput8.dll: `B15A77320A6BE90AFDA2047BBA6E15D4B20A8300C7229A4E5872B1F956DFD7D2`
  - HelenRuntime.lib: `7102A01C06B52FEBD9D72EEC8EA916C42FC990B75CC3E802B83EF04A2992E923`
  The existing proxy COM exports emit LNK4104 warnings; the build succeeds.
- Game-local `SessionStagingFile.h/.cpp` were replaced by the core-owned
  `StagedFileCopy`; their original tracked versions remain recoverable in Git.
  No installed game, user INI, or save was modified.

Next required boundary: capture native file baselines before worker evaluation,
admit only profile-bound numeric edits, and correlate/cancel publication through
the live supervisor. Current SessionIniOverlay is synchronous native machinery;
no worker can invoke it yet. Script runtime loading/menu binding and native graphics
recipe extraction remain unfinished.
