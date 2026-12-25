# Selective subtitle persistence synchronization

Continue inline under the approved migration design. Do not install or commit.

The existing subtitle writer uses a trusted routing transaction, but full-file synchronization overwrites unrelated session-only settings when the subtitle key shares the graphics INI. Preserve the legacy full-sync API for full-file saves; add a generic key-selective settlement for persistent subtitle writes and future approved TypeScript persistence.

- [x] Reproduce loss of a same-file session graphics edit through the actual subtitle writer.
- [x] Add bounded selected-INI synchronization to the trusted transaction. Validate original committed values, stage changes against the existing overlay, replace under the retained routing lock, verify readback and latch affected routes on uncertainty. No restore-from-original fallback.
- [x] Switch only the existing subtitle save to selected synchronization; retain full graphics save behavior.
- [x] Test same-file preservation, missing/invalid original key refusal, duplicates, encoding and unrelated route preservation; run the full native suite and real DLL bridge regression.

This is shared persistence mechanism extraction, not completion of the TypeScript persistent target, saved-state initialization or Batman menu integration.

## Evidence

- The added actual subtitle-writer regression failed before implementation with `Subtitle save erased an unrelated session setting in the same INI.`
- `SynchronizeIniEdits` now bounds selections to 1..64 unique case-insensitive section/key pairs, verifies requested committed values, updates a staged copy of the existing overlay, replaces it under the existing transaction lock and verifies readback. Failure latches affected routes. Full `Synchronize` behavior remains unchanged.
- Seven real routing cases cover ASCII/UTF-16 successful preservation, empty selections, duplicate targets, mismatched committed values, absent committed keys and 65-edit refusal. Invalid cases verify unchanged overlay bytes and failed-route state.
- Actual IAT-hook child exercises selective synchronization with the route lock retained. `StagedFileCopy` now uses native CopyFile/DeleteFile exports, preventing recursion through installed executable imports during routing-owned staging.
- Full Win32 native tests pass, including subtitle/sibling-path persistence and full graphics save/recovery children. An incremental test PDB emitted LNK4020; all test sources were rebuilt into fresh `output/selective-clean-tests-obj-a`. Final scoped `HelenRuntimeTestsIntDir` build and full run exited zero without warnings. The test-only property avoids propagating a global IntDir into referenced projects.
- Final test SHA-256: `4B6D038F5BCE42FE4609CFC84F29A12B38E60C94F89616328CDAF248995A7CF4`.
- Real Win32 proxy/DLL + x64 LPAC worker regression: `output/selective-sync-live-dll-a/report.json`, Pass and cleanup true. DLL SHA-256 `10845A4E10F3D8B6BCDCB353802698B16331AA880005A4B2269C9C13F5C5D649`.
- No game installation or commit. This preserves one necessary persistence invariant; the TypeScript persistent target and initialization/menu wiring remain unfinished.
