# Live subtitle frontend implementation plan

> Execute inline on main with TDD under the approved Batman migration spec. Preserve old assets; no game install or commit.

**Goal:** Generate a replacement ListItem from trusted original ActionScript with subtitle-only read/change/status/close behavior, preserving stock controls.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

**Design:** Original frontend/pause ListItem classes are identical. A development generator retains their stock methods under explicit Stock_ names and adds subtitle-specific dispatch. The six scale values and default state are derived by executing the compiled Batman subtitle handler at build time, not duplicated as native constants. Subtitle initialization reads once without writing. Only user changes enqueue, and only one can be pending. Render updates consume native status; no timers, legacy commands, control-code storage or toggle bursts. Pending values are not marked committed until Applied and scale readback matches. Busy retains the current value for another explicit user action; terminal/invalid results disable only this row. Destroy revokes the context once without promising rollback. Stock rows retain original behavior.

- [x] Add a behavioral Node test running actual ActionScript method bodies with a narrow native callback fixture. Demonstrate the original class lacks the new path.
- [x] Add a fresh-output generator and subtitle method fragment, test all six initial reads, both arrows, no writes on render, pending overlap, completion readback, Busy, failures and close. Validate stock-row forwarding separately.
- [x] Import the generated class into fresh copies of original GFx assets using the existing console-safe FFDec runner; export/decompile and rerun behavior tests on the compiled artifact.
- [x] Wire the verified class into dedicated-row structural asset generation and package injection; build resource deltas and verify exact reconstruction and resource inventory.
- [ ] Wire the resources into the approved live runtime pack and test installed-profile and complete pack inventories before proposing game testing.

This is part of subtitle integration, not completion of graphics migration or all-pack packaging. Closing cancels in-flight work; a mutation already admitted may finish, matching the explicit native lifetime contract.

## Class integration evidence

The original class failed the behavioral test by issuing `FE_GetSubtitleSize`; the generated class passed. `output/batman-live-subtitle-frontend-a/Pause.gfx` and `MainV2.gfx` were imported and decompiled by FFDec 25.1.3; both decompiled ListItem classes passed `Test-Frontend.js`. Original pause/frontend ListItem SHA-256 is identical: `F8856392CE2BB0CC3BEBB8969B7F6CE45366AAD78359522C9DD85100597493F8`.

The first pause compiler run logged a denied user-profile log path, then completed with exit 0 and passing behavior tests. The subsequent main-menu run redirected child-process APPDATA to `output/batman-live-subtitle-frontend-a/ffdec-profile`, restored it in finally, and completed without that error. No global configuration or installed game was changed.

These GFx outputs replace the class only; they do not yet add the dedicated row to original stock assets. Row layout/initialization, subtitle-off disabled presentation, parent-screen close/restore behavior, final game package injection and approved live pack staging are still integration gates. Node tests exercise emitted method bodies and a native boundary fixture, not Batman's actual GFx VM; the bytecode round-trip is additional compatibility evidence, not manual gameplay parity.

The repeatable `Test-FrontendRoundTrip.ps1` completed with exit 0 in `output/batman-live-subtitle-roundtrip-a`. Its report includes original input fingerprints and output hashes: Pause `E3B71AEC9B4FF675B125FFA70CC173901F8579034D65009737BBB2C1259A05B0`; MainV2 `CDABE0E8024F573C3073B2A49DFABD680C8D0CE35805407E2DBEEEA313A0EB73`. Both emitted classes pass behavior tests. No native rebuild was needed for this class-only change.

## Dedicated row checkpoint

`build-live-subtitle-structure` was first rejected by the previous builder, then implemented as a separate source-fingerprinted structure-only path. It reuses the existing pause/MainV2 geometry patchers and emits only row initialization, not legacy ListItem/HUD writers. Original XML identity is checked before creating fresh output.

`Test-RowAssets.js` first failed against the four-row original. Both generated and decompiled five-row assets now pass navigation and six-label initialization tests. `Test-FrontendRoundTrip.ps1 -DedicatedRows` also exports the compiled GFx to XML and requires exactly one depth-61 character placement with the correct class symbol and Y position for each menu.

Save isolation regression first showed `HasChanged()` exposing a subtitle-only change to the stock save path. Subtitle rows now return false there because persistence is separately owned; stock rows retain their original dirty tracking. Subtitle-off/unknown flag reads prevent changes, hide arrows and dim the row without inventing an enabled default. Normal mouse dispatch, keyboard wrap and policy-derived defaults pass on decompiled code.

Final verified run: `output/batman-live-subtitle-rows-final-a/report.json`, exit 0, outcome Pass. Pause SHA-256 `4AA2FEA8C8C99E5165A0AA389AED6BBCE0329C24106E291027A6E52C3E9ACC99`; MainV2 `6F0CE405552F952A0F511BB9FD5660CB9F3D55814F704595714AE6DA955E2C0A`. Generated class `BAE2C1D08503046F112E47EBF3E85AEB0AC5BCA2E0089093728E5730B164318D`.

Dedicated geometry, row initialization and disabled presentation gates are now met in automated fixtures, superseding the earlier class-only checkpoint. Final package injection, installed-profile staging, all-pack combinations and actual game parity remain required. Stock volume changes may still invoke the game's own save path; absence of original-INI interference from that path requires integration verification, not an inference from the subtitle-only dirty-state test.

## Package and delta checkpoint

`Stage-SubtitlePackages.ps1` accepts only a current, source-fingerprinted dedicated GFx report. It rebuilds the package patcher, verifies original retail package hashes, injects each movie with normal verification enabled, extracts it again, and requires byte-identical GFx. It then emits exactly two virtual-file declarations and fresh HGDL resources. `Test-SubtitleDeltas.js` independently decodes every chunk and requires exact reconstructed target bytes, complete payload coverage and matching manifest/header identities.

The delta test first failed against the prior package-only output because the required resource manifest was absent. The implemented stage passed in `output/batman-live-subtitle-deltas-a/report.json` (exit 0). BmGame package SHA-256: `09CA7347D22F3F8A49728E739D19868A438E1E390F31A783F5491B34BFB43397`; Frontend: `2E794C39A9CB62AAA7845C12A051CB5D4B6ADAB7B8672E4FAEA652C531E010BE`. Both match the preceding independently staged package run. Original files remain unchanged.

Package verification exposed a physical/logical header comparison bug: the physical compression table extends beyond BmGame's logical header (payload starts at byte 109). The verifier incorrectly normalized those payload positions. A synthetic overlapping-table regression failed at byte 92 before the fix. Only the table intersection with the logical header is now normalized; flags/count and all payload bytes remain checked. All three patcher tests passed on September 14. This fixes verification, not the compressor, and does not bypass round-trip validation.

These resources are not a runtime pack or release. Live profile/recipe staging, stock-save interference, all-pack combinations and manual game parity remain outstanding. Recompression makes the resource deltas approximately 69 MB and 4.3 MB; no compactness claim is made.

## Live pack declaration and staging checkpoint

The new `live-subtitles/pack` declares only the saved font setting, scale slot, scale hook and shared numeric menu hook. `profile-template.json` owns events 23/24 and the four frontend callbacks; it must be resolved with a rebuilt worker hash and fresh container identity. The startup-only pack first failed the live declaration test; the new declaration passes. The startup installation also failed the staged-payload test for its absent live profile.

`Stage-LiveSubtitlePack.ps1` rebuilt all generated subtitle assets and the worker and emitted `output/batman-live-pack-a/report.json`, exit 0, outcome Pass. The exact 13-file payload passed inventory, recipe, texture and actual compiled-handler tests. Its profile passed the real Win32 native profile parser separately; missing candidate input and the unresolved template were rejected. QuickJS's full rebuild emitted third-party compiler warnings; no warning-free worker-build claim is made.

The staging report explicitly excludes native admission and gameplay. Actual pack loading/ownership binding, restricted-worker execution of this staged profile with fixture INIs, complete hook-DLL integration, stock-save interaction and combined-pack compatibility remain required. No installed profile, game modification or commit occurred.

## Actual native admission checkpoint

`BatmanLiveSubtitlePackTests` and `Test-LivePack.ps1` now exercise the staged package without replacing its declarations with a neutral schema. The production pack repository and active-set builder accept its real fingerprint/declarations, reject the wrong executable size, and bind the staged profile to the scale slot and persistent setting. The isolated worker runs the staged JavaScript. Fixture-only Documents resolution prevents any real user INI access.

`output/batman-live-admission-a/report.json` passed with cleanup true and exit 0. All six menu changes verify font persistence, native scale publication, preservation of the other key/file and recovery marker cleanup. Saved-state initialization is read-only and its event rejects ordinary submission. The native test host SHA-256 is `5F3753747E0461CA658ED312089A3270C6BC8F33D9C99256D9D158782FDF7F0C`; the worker is `0B4ABB16E7FD5E4320EEC1345D778759D5C74EE1F8038BB7DEE0E85A28A7E3B3`. The exact temporary installed profile was removed and copied-worker ACL/hash restored. This does not execute the game's machine-code hooks or establish gameplay parity.

The minimal declarative skip-video source now lives in `scripts/skip-videos/pack` and composes with the staged subtitle pack through `Test-LivePack.ps1 -IncludeSkipVideos`. `output/batman-live-with-skip-b/report.json` passes (cleanup true); the native active set preserves the five normalized missing paths without another worker/command owner and all six subtitle changes still succeed. An initial test expectation mistakenly used mixed-case paths; the documented native lowercase normalization required a test-only correction. Graphics composition and actual hook/video execution remain outstanding.
