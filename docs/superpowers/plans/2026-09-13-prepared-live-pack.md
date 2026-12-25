# Prepared Live Pack Session Implementation Plan

> Execute inline on main with executing-plans and test-driven-development. Never install into Batman or commit during this stage.

**Goal:** Load an independently installed profile and compiled pack source into an owned prepared live session, and prove it using an actual neutral split pack.

**Architecture:** Extract the existing startup-only pinned bounded reader into `ScriptAssetReader`, retaining ancestor/file pinning and exact byte limits. `PreparedLivePack::Create` reads `config/live-profiles/<id>.json`, validates and binds own-pack grants, snapshots the bounded source, pins the approved worker and derives the installed container SID without creating profiles/ACLs. A separate Start/Stop owns the supervisor outside loader lock; named event submission uses approved contracts and the nonwaiting native mailbox. Dependencies remain alive until the worker joins.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, prepared activation, native-owned resources and neutral fixture requirement.

## Tasks

- [x] Add real-file `ScriptAssetReaderTests.cpp`: exact-byte snapshot, missing/empty/oversized files, hardlinks, relative paths and conflicting writer handle refusals. Observe missing API; extract reader from `StartupScriptRuntime` and update the startup project build. Preserve existing startup behavior.
- [x] Create `PreparedLivePack.h/.cpp` with factory loading, explicit Start/Stop, named bounded submission, completion consumption and native state/error access. Require the construction thread for producer methods in this first integration; do not assume this automatically matches Batman's callback thread. Game-thread binding remains an explicit integration gate.
- [x] Add a neutral split-pack fixture with TypeScript handler, scalar slot, session route and host-profile template. A native fixture loads it through `PackRepository`/`ActivePackSetBuilder`, then uses `PreparedLivePack` rather than manually constructing grants, image or SID. Assert real native scalar/session updates and unchanged original file.
- [x] Extend explicit installation tooling to select startup or live profile directories while preserving default startup behavior and exact receipt cleanup. Fixture runner stages fresh outputs, compiles TypeScript, installs only its temporary profile/copied-worker permission, runs the native session and removes the owned setup with byte/ACL checks. Test Win32 host/x64 worker and rejection cases; never weaken the existing fixture-recovery namespace to cover installed profiles.
- [x] Run shared-reader/startup/profile/pack regressions and record exact fresh fixture evidence. DLL integration, initialization events, saved subtitles and owning-thread menu dispatch remain required, not implied complete by the neutral session.

## Verification evidence

- Both architectures build `HelenPreparedLivePackTests` with `/W4 /WX`.
- Actual x64 host/x64 worker: `output/prepared-neutral-x64-Valid-c/report.json`, Pass and cleanup true.
- Actual Win32 host/x64 worker: `output/prepared-neutral-crossbit-{Valid,WrongHash,ForeignPack,BadSource}-c/report.json`, all Pass and cleanup true. Reports record host, worker and staged source SHA-256.
- Win32 host SHA-256: `936127B14E9476B1CFF11144F96FBAF8362FF7F41A04622D6CDF248393FE26B6`.
- x64 host SHA-256: `8B3D5755F98D044A5A3A06DB444DF3AD5293B5A248DE8CF076E1EE5AAF7F6930`.
- x64 worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
- Fresh shared-reader, live-profile, startup-profile and actual pack-loader regressions passed on x64 and Win32. Rebuilt startup-opt-in DLL and full `HelenRuntimeTests.exe`: PASS.
- Test-first failures included missing reader/session API and missing setup Kind selection. Fixture integration caught the pinned TypeScript 6 compiler's required deprecation opt-in and an omitted session lifetime in the fixture route; corrected fixture inputs then passed unchanged production admission.
- The prepared production launcher does not emit the older fixture-only ownership journal. These results prove checked native lifecycle and exact installed-profile/ACL cleanup, not independent per-process journal evidence or a forced-crash cleanup test. No test-only journal hook was added to production.

## Remaining migration gates

This component plan is complete, not the full Batman migration. DLL activation still refuses live packs. Construction-thread producer ownership is explicit; real game-thread handoff, initialization/saved-state events, persistent subtitle transactions, texture/menu parity and native graphics recipe extraction remain. No installed Batman files were changed, no commit was made, and no fresh full-pack release is claimed. The existing startup installer defaults remain unchanged; a fresh end-to-end startup reinstall cycle was not rerun in this checkpoint.
