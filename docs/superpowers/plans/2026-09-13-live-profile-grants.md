# Live Profile Grants Implementation Plan

> Execute inline on main with executing-plans and test-driven-development. No installed-game writes or commit.

**Goal:** Parse independently installed live-worker approvals into immutable event contracts and explicit scalar/session-INI grants.

**Architecture:** `LiveScriptProfile` owns worker/source identity and 1..32 named `LiveEventProfile` entries. Each entry has an exact numeric `LiveEventContract` and a tagged `LiveScalarGrant` or `LiveIniGrant`. No target is obtained from JavaScript. Runtime activation must additionally match profile/pack/build IDs and resolve grants exclusively against that pack's declared resources before constructing native targets.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md` and the approved separate host authority in `2026-09-10-typescript-handlers-design.md`.

## Schema

Version-one profile has exactly nine fields: schemaVersion, id, packId, buildId, source, worker, workerSha256, containerName, events. Source and worker are normalized relative paths, respectively `.js` beneath the pack and `.exe` beneath the Helen root. Identity rules retain the installed uppercase SHA-256 and `HelenHook.Script.` plus 32 lowercase hex container name.

Events have exactly id (nonzero uint32), name (bounded ASCII identifier), inputs, outputs, target. Constraints are exactly minimum, maximum, integerOnly. Each array is at most 64 elements. Scalar target is exactly kind=`scalar`, slot, minimum, maximum; result arity must be one. Session target is exactly kind=`session-ini`, route, allowedMask, fields; fields are exactly section, key, minimum, maximum, format (`integer` or `boolean`). At most 31 unique case-insensitive fields, nonzero subset mask, at least one input mask, exact N+1 output arity. Names, IDs and slot/route declarations are native data, never executable addresses. Profiles are at most 65536 bytes; invalid/missing/unknown fields, duplicates and excessive JSON nesting fail explicitly.

## Work

- [x] Add `LiveScriptProfileTests.cpp`, compile against the absent API, then implement `LiveScriptProfile.h/.cpp`, `LiveEventProfile.h/.cpp`, `LiveScalarGrant.h/.cpp`, `LiveIniGrant.h/.cpp`, and shared strict `LiveProfileReader.h/.cpp`.
- [x] Tests parse one neutral mixed-operation profile and exercise the produced contracts and grant encodings. Mutations reject unknown/missing fields, malformed source/worker/container identity, unknown target kind, wrong arities/ranges/masks/formats, duplicate event IDs/names/INI fields, and oversized documents.
- [x] Test repeated JSON keys and excessive nesting before using the general parser for approvals. Fix the underlying `JsonParser` to reject duplicate keys and bound recursive value depth; preserve valid manifest behavior and verify existing startup-profile and pack-loader suites.
- [x] Build/run profile tests x64 and Win32. Keep declarations separate from native resource resolution and activation; do not claim parsed authority means a pack is activated.

These grants cover the implemented scalar and session-INI targets. Persistent INI transactions, native engine recipes and their independent grants remain required for Batman parity; unsupported kinds are rejected, not silently substituted.

## Evidence

Test-first build failed on missing `LiveScriptProfile.h`. After initial implementation, a document containing both `schemaVersion:1` and `schemaVersion:2` was incorrectly accepted: the shared JSON object parser ignored `map.emplace` failure. Rejection of duplicate keys exposed the independent missing recursion bound. Both defects were fixed at the parser; tests now accept 63 nested arrays plus a scalar (64 active values), reject the next level, accept 32 distinct event grants and reject 33 without relying on duplicate-ID checks.

Final x64 and Win32 `HelenLiveScriptProfileTests.exe` runs return `LIVE_SCRIPT_PROFILE_PASS`; executable SHA-256 values are respectively `6582069891F4E67061F03C84639F82258CECCAD3D0FD4D2D6C2F3ADD7553EF26` and `E3C9A5C6A64D6E8A07F4D28B34EB51ACCA817C8D9C583054C877CC6DAA85C744`. Existing startup-profile and real pack-loader regressions pass on both architectures; fixture roots are `output/live-profile-pack-ab01726ee4bb4141b78011f83e8b4e96` and `output/live-profile-pack-f3b7a2f94cd841a7bf3975b77403725b`.

The full native runtime/DLL rebuild with startup scripts enabled succeeded and the rebuilt runtime suite returned PASS, including persistence/recovery, generated protocol and routing child cases. No installed game files or committed history changed. Host profile parsing is implemented; pack-owned resource resolution, retained runtime ownership and menu activation are still required.
