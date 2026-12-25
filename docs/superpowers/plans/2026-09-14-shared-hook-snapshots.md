# Shared hook snapshots implementation plan

> Use executing-plans inline on main. No install or commit.

**Goal:** Install one explicitly shared native hook for identical declarations from multiple packs, never choose one of two conflicting patches.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

Optional Boolean `shared` on a native hook defaults to false for old packs. Duplicate hook IDs are accepted only when both declarations opt in and every operational field, relocation and blob byte agrees. Asset filenames may differ between pack roots; bytes must not. The active pack set snapshots shared blobs (1..1048576 bytes) while loading, and the installer consumes that immutable snapshot instead of reopening one pack's asset. This keeps checked shared identity tied to the installed bytes. Unsupported/absent assets, malformed sharing flags and conflicting fields fail before memory is patched. Nonshared duplicate behavior stays unchanged.

- [x] Add a real pack-loader/merge test with two shared declarations and watch current duplicate-hook rejection fail it.
- [x] Implement bounded shared blob admission and complete semantic equality in a focused service. Add retained immutable snapshot to the pack-scoped hook view; merge only verified matches. Compare all source-kind/slot/module/export/blob-offset relocation fields.
- [x] Teach BuildHookInstaller to require and use the shared snapshot; never silently reread a missing snapshot. Test a changed on-disk blob after admission to prove installation uses the admitted bytes.
- [x] Test malformed flags, shared/nonshared conflict, each significant metadata/relocation disagreement, differing/missing blobs and exact asset-size bounds. Run Win32/x64 pack tests and actual native hook installation tests.

This solves shared native patch identity, not permission to invoke a live menu export. Required live-interface admission and a real inline menu-call fixture remain separate required next steps. No shared default, hash-only equality, path-only equality, or runtime-slot remapping.

## Verification checkpoint

The real pack test initially failed because duplicate `menu.shared` IDs were rejected. It now merges identical blobs from distinct pack roots and differently named asset paths into one retained recipe. Win32 and x64 `HelenStartupScriptPackTests` pass (`output/shared-hooks-final-win32-a` and `output/shared-hooks-final-x64-a`). Tests reject each operational metadata and relocation field mismatch, malformed sharing flags, different/missing bytes and out-of-bound blob sizes, while retaining previously published state on failed merge.

The real native installer test separately failed with `Shared installation reopened changed on-disk bytes instead of its admitted snapshot`. It now verifies the executable blob contains the captured `90 C3`, not the later on-disk `CC C3`, verifies only one shared hook is installed and original target bytes are restored on removal, and refuses a shared declaration whose snapshot was removed. The full Win32 live-enabled native regression suite passes, including `FILE_ROUTING_HOOK_CHILD_PASS`. `git diff --check` passes. No installed game changes or commit.

Sharing is an explicit same-ID contract, not automatic deduplication of differently named overlapping patch targets. The required next integration is binding the live menu entry's hook to ready interface ownership and exercising the actual inline diversion through the real DLL. UI status/cancellation, Batman frontend assets, generic graphics extraction and final packaging remain outstanding.
