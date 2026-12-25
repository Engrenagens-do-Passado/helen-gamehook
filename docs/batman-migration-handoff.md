# Batman migration candidate handoff

## Winsock call identified - 2026-09-21

The fixture API trace now observes NtOpenKeyEx opening the machine registry root
with MAXIMUM_ALLOWED, returning STATUS_ACCESS_DENIED inside WSAStartup; startup
then returns 10107 before socket creation/connect. See the
[call trace and scope](batman-winsock-investigation.md). This supersedes the
unidentified-call statement below. It explains the setup blocker without changing
isolation, but does not pass or waive connection-level verification. Retail
visual parity and separately authorized review/commit/handoff remain open.

## Security continuation - 2026-09-21

The fresh hostile proof still reports Blocked at WSAStartup 10107; twelve other
denial checks pass and cleanup succeeds. The new fixture-only, opt-in catalog
probe measures a registry access denial without changing isolation. Read the
[Winsock investigation](batman-winsock-investigation.md) before further work:
the specific failing call inside WSAStartup remains unidentified. Diagnostic
traces deliberately fail strict acceptance and must not replace the clean run.
The 52 candidate entries and four component reports match their inventory hashes;
the user-confirmed installed DLL remains 291EB948.... Remaining visual/security
gates and authorization requirements are unchanged.

## Fresh candidate, not installed — 2026-09-21

`output/migration-refresh-20260921/candidate/helengamehook` is a newly rebuilt
three-pack candidate with exact inventory in its parent `report.json`. Its fresh
x64 worker and live/startup-enabled x86 DLL pass the combined normal-runtime
fixture at `output/migration-combined-runtime-20260921/report.json`, cleanup=true.
See the acceptance ledger's fresh verification section for hashes, native/policy
regressions and upstream compiler warnings. It is not a published release and
does not contain installation approvals or the hook/proxy DLLs.

The installed, user-confirmed build remains unchanged. Do not replace its worker
without separately updating and verifying the machine-local approval. Remaining
security/visual acceptance gates still apply; this candidate's success is not
full migration completion.

## User-confirmed repeated resolution changes — 2026-09-21

The user confirmed the rendering-barrier correction works. The installed log
independently records two successive Apply/Status pairs ending in status 2 with
worker state 2 (lines 1032597..1035656 at inspection). Repeated in-game resolution
changes are accepted for DLL 291EB948...; this supersedes the pending confirmation
below. It does not certify all visual effects, subtitles, or security gates.

Continuation ruling: finish fresh three-pack staging and combined verification
inline; do not replace the working installation, commit, publish, launch Batman,
or start an independent review without renewed authority. Older missing output
reports will not be used as current artifact provenance. The existing handoff
and acceptance ledger remain the chronological execution record.

## Latest installed correction — 2026-09-21

The first windowed resize succeeded in the user's test. Subsequent Apply requests
failed before the rendering barrier. The corrected DLL now reaches the existing
barrier before requiring an idle renderer. Installed SHA-256 is
`291EB948648580BF1433E64A29F3659D4F0236E8175266A53B694933EF0812DC`;
this supersedes the DLL identity in the earlier audit below. A normal-DLL pending
draw regression fails on the old DLL and passes 24 transactions on the new one.
Backup: `output/batman-before-draw-barrier-20260921`. See
[investigation and evidence](batman-direct-apply-investigation.md). Repeated
in-game resizing with this correction remains unconfirmed.

## Current-state audit — 2026-09-21

The original candidate and installation reports below are historical references,
not currently available evidence: `output` was empty at this audit's start.
This also means the repository-local backups cited below are unavailable.
The separate installed `Binaries/helengamehook.pre-migration-20260914` directory
still exists; its contents were not re-certified by this audit.

The installed and local production DLL both hash to
`73919A62336592C6955B3781E16A3A4ADFA136B230896F1749CF3AFA7DB22039`.
Installed graphics `files.json` hashes to
`E761DCE1C34AD5A4930CF74BE104435B30B2CE79BB1CE1796CA86E0CBDECE905`,
and its frontend delta hashes to
`C5CAD21933BCD2026D18FD15BFEBE9389B5492118D93F432B261403295B8D4C4`.
These are the direct-menu-call and windowed-backbuffer-capacity fixes described
in [the investigation](batman-direct-apply-investigation.md), not the original
candidate identities below. Both installed profiles pin the actual worker hash
`D69E1377199D2D503D72F4BC0C2F3C28C5552E5C7718A30036090D65FB4DF928`.
Only the three migrated packs are enabled for Batman.

Fresh core-extraction, installed graphics/subtitle handler, frontend reads/draft,
catalogs/resolution/rows/screen/timeline, and newly compiled resolution-policy
checks pass. These do not replace a fresh staged-artifact/native fixture audit.
No game process was running. The installed log was last written September 14;
its last Apply still records the old 1680x1050 versus 1920x1080 failure. There is
no logged post-fix Apply result, so in-game confirmation remains pending.

### Rebuilt frontend evidence

Fresh strict TypeScript compilation in `output/migration-recheck-20260921`
produces graphics and subtitle handlers byte-identical to their installed files;
both handler suites pass. All 29 installed graphics recipe files match current
source. The installed font texture matches its reviewed SHA-256.

`output/migration-combined-frontend-20260921/report.json` now records a fresh
passing combined GFx round trip, including recovered controller, timeline, rows,
resolution, geometry and subtitle checks. The builder reported zero warnings
and errors. `output/migration-combined-package-20260921/report.json` records a
fresh passing package injection, exact GFx extraction and delta reconstruction;
the patcher build also reported zero warnings and errors. Both generated
`files.json` and `Frontend.umap.hgdelta` match the installed bytes exactly.
No installation was changed. This restores frontend provenance, not the missing
native, worker-isolation, standalone-subtitle or full candidate reports.

## Installation checkpoint

After explicit user approval, this exact candidate was installed on 2026-09-14.
All 52 payload files and both runtime DLL hashes were verified, with exactly two
new live-profile approval receipts. The previous startup-subtitle approval was
removed before replacement. No game was launched and no commit was made.

Backup: `output/batman-install-backup-20260914`, including old DLLs, mod files and
user configuration. The old mod directory also remains beside the active one as
`Binaries/helengamehook.pre-migration-20260914`. Installation evidence is
`output/batman-install-backup-20260914/installation-report.json`. Configuration
bytes were checked unchanged after installation. Manual acceptance is pending.

The following handoff specification predates installation. This remains a
development candidate, not a released or manually accepted Batman build.
Game launch has not been authorized or performed by the agent.
Do not use the retired `Deploy-Batman.ps1` or mix these packs with legacy graphics
or subtitle packs.

## Exact inputs

| Input | Location | SHA256 |
| --- | --- | --- |
| Production Win32 DLL | `bin/Win32/Release/HelenGameHook.dll` | `234D749F37E5112399D599BC9E2719AFD826686F90F57B79D10DD42642C7FDBD` |
| Production proxy | `bin/Win32/Release/dinput8.dll` | `9DB8F52BA91F95DB65D1A6689EAC8BF06A13C6C808612F18C9B68E9F2888808E` |
| Three-pack inventory report | `output/batman-migration-final-a/candidate/report.json` | `1662C12B710F4AE774F876E23B3442E82AC29C75003E4EC897C32C6D88537B62` |

Pack payload root: `output/batman-migration-final-a/candidate/helengamehook`.
The report inventories every payload file by size and hash. The proxy hash above
matches the proxy used by the passing normal-DLL fixtures. The DLL was built with
both `HelenLiveScripts=true` and `HelenStartupScripts=true`.

Recheck the actual candidate before any future handoff:

```powershell
node games/HelenBatmanAA/scripts/Test-CoreExtraction.js bin/Win32/Release/HelenGameHook.dll
node games/HelenBatmanAA/scripts/Test-CombinedLivePack.js output/batman-migration-final-a/candidate output/batman-migration-final-a
```

The combined manifest explicitly selects all three packs. Graphics exclusively
owns the combined Frontend resource; subtitles owns the separate pause resource.
The common worker is selected and pinned in both profiles. Profile approval is
machine-local and separate from copying files; no approval receipt is shipped in
the candidate. Never copy temporary fixture approvals into the game.

## Verified automated behavior

The [acceptance ledger](batman-migration-acceptance.md) records fresh policy,
frontend, full native regression, unchanged candidate admission, normal-DLL
combined/standalone graphics, standalone subtitles, exclusive fullscreen,
graphics failure paths, protocol and restricted-worker results. Physical graphics
INI files remain unchanged in the normal fixture; subtitle persistence is tested
separately. Temporary worker permissions were cleaned up.

## Gates still requiring a decision or external acceptance

- Native Winsock connection coverage remains blocked at WSAStartup error 10107.
  Twelve other hostile native scenarios pass, including direct native IPv4/IPv6
  TCP/UDP endpoint denials. This is not a fully passing sandbox aggregate and is
  not silently waived by this handoff document.
- The migrated candidate is now installed but has not been manually tested in Batman.
  Visual font texture, rendered effects/AA/PhysX, menu navigation and level
  transitions cannot be certified by the fixture results.
- The runtime test relink reported PDB type-record warnings; executable tests
  passed, but debug-symbol quality is not certified.

After explicit authorization, manual acceptance should cover entry into the main
menu and Continue Game, all six saved/live subtitle sizes and texture appearance,
five skipped videos, independent option reads, left/right arrows, label-only Apply
completion, windowed resolution/fullscreen/VSync, visible effects and experimental
PhysX. Test graphics-session isolation across restart separately from persistent
subtitle size. Back up the existing installation/configuration before replacement;
do not infer permission to modify it from this checklist.

Installation was separately authorized as recorded above. No commit, game launch,
ZIP publication or security-gate waiver was performed.
