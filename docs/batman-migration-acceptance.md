# Batman migration acceptance ledger

## Winsock API-call diagnosis - 2026-09-21

`output/migration-winsock-calls-20260921-b/stderr.txt` observes NtOpenKeyEx
returning STATUS_ACCESS_DENIED for the machine registry root inside WSAStartup,
followed by startup returning 10107. The opt-in x64 trace preserves isolation
and API behavior. Diagnostic stderr correctly keeps its runner outcome Fail,
with recovered cleanup; it is not clean security acceptance. The
[investigation](batman-winsock-investigation.md) records identities and limits.
Connection-level coverage, retail visual parity and final authorization gates
remain open.

After the tracer addition, the clean Win32-supervisor/x64-worker run at
`output/migration-winsock-clean-20260921-b` retains twelve passing denial checks
and verified Blocked network coverage, empty stderr and recovered cleanup.
Strict result validation passes. An initial x86 C4127 warning-as-error was fixed
with an explicit compile-time architecture branch; the final build has no
compiler warning/error matches. The installed user-confirmed DLL is unchanged.

## Security investigation refresh - 2026-09-21

Fresh hostile verification at `output/migration-network-20260921-a` reproduces
twelve passing denial checks and WSAStartup 10107, with verified Blocked outcome
and recovered cleanup. A separate opt-in catalog probe measures trusted read
success and restricted access denied for the machine Winsock catalog. This is
supporting diagnosis, not a proven internal WSAStartup cause or network pass.
See [the investigation](batman-winsock-investigation.md) for trace identities,
diagnostic failure classification, and the remaining API-call tracing boundary.

Current inventory verification matches all 52 candidate entries and four
component-report hashes. The installed DLL still matches 291EB948... and the
local production DLL matches EDAD3064.... No installation, security policy,
approval receipt, game launch, commit, publication, or independent review changed.
Retail visual parity and the Winsock connection gate remain open.

## Fresh three-pack verification — 2026-09-21

Fresh components and combined inventory now exist at
`output/migration-refresh-20260921`. Staging rebuilt standalone graphics,
standalone subtitles and the shared frontend from verified retail inputs; all
component verifiers and `Test-CombinedLivePack.js` pass. QuickJS-NG was fetched
again and checked out clean at the existing pinned revision
`10b99693cdc3f37cdf05114bc2d5225de495c4a3`; workers are x64, DLL x86.

`output/migration-combined-runtime-20260921/report.json` passes the combined
normal-DLL fixture with cleanup=true: twelve graphics apply/restore pairs run
twice, all six subtitle states and native scale/persistent readback, five blocked
movie opens, unrelated movie allowed, and physical graphics INI unchanged.
Submissions include the pending-draw regression. This is not a retail gameplay,
exclusive-fullscreen, visual effects or security-escape test.

Selected fresh worker SHA-256:
`1942378ABEDF682B9023C8204DE1A9FE6D37DE034DC282E13C5389B5109E2411`.
Tested fresh DLL SHA-256:
`EDAD306496AC101C88FA8826F2FFCE8DEEC5D4351EA0B2D318534158EEFF2975`.
Fresh native runtime suite passes (including FILE_ROUTING_HOOK_CHILD_PASS);
test executable SHA-256:
`CE34522DA6493EEFBB6A84F84B90CABD3FB7A49E9F188B3F7B057490858C3D1C`.
Fresh VerifiedOwnerOperation, OwnerTransactionAdmission, LiveEventProtocol and
real-D3D X86RendererBinding suites pass. Seven pure policy groups pass.
Core extraction passes against the live/startup-enabled rebuilt DLL.

Warnings: the pinned upstream QuickJS source emits MSVC C4701/C4703
(potentially uninitialized variables/pointers) and C4702 (unreachable code),
recorded in `output/migration-refresh-20260921.log`. No interpreter patch or
warning waiver is implied. The test-project build temporarily rebuilt the local
DLL without live/startup flags; the explicit enabled rebuild above and combined
fixture followed it. The installed user-confirmed DLL remains 291EB948... and
was not overwritten. No commit, publication or independent review performed.
The older Winsock proof limitation and remaining retail visual parity are not
closed by these tests.

Repeated windowed resolution changes are user-confirmed working on 2026-09-21
with DLL `291EB948648580BF1433E64A29F3659D4F0236E8175266A53B694933EF0812DC`.
Two consecutive successful native Apply completions also appear in the log.
The prior pending-resize statements below are historical. Other manual parity
and isolation limitations are not waived by this confirmation.

## Current audit — 2026-09-21

See the [current-state handoff audit](batman-migration-handoff.md) for freshly
checked installed identities and tests. The reports under `output` referenced
below are no longer present and must be regenerated before release certification;
the following September 14 results are historical, not fresh verification.
User testing confirmed video skipping, menu entry and an actual window resize,
but exposed an Apply lock. The corrected DLL is installed; post-fix in-game
Apply/menu availability remains unconfirmed. This supersedes the older blanket
statement below that no migration manual testing had occurred. Full manual
parity and the separately documented Winsock proof limitation remain unresolved.

Updated 2026-09-14. Following explicit user approval, the verified candidate is
now installed for manual testing; see the [installation checkpoint](batman-migration-handoff.md).
The old mod/DLLs/configuration were backed up, all installed payload bytes and
runtime hashes were checked, and both restricted-worker approvals were installed.
No game was launched or commit made. Manual parity and the Winsock coverage
limitation remain unresolved.

## Current candidate identities

- Three-pack candidate: `output/batman-migration-final-a/candidate/helengamehook`.
- Component provenance: `output/batman-migration-final-a`; graphics and subtitles
  have separate standalone staged components.
- Candidate report SHA256:
  `1662C12B710F4AE774F876E23B3442E82AC29C75003E4EC897C32C6D88537B62`.
- Tested production DLL: `bin/Win32/Release/HelenGameHook.dll`, SHA256
  `234D749F37E5112399D599BC9E2719AFD826686F90F57B79D10DD42642C7FDBD`.
- Combined candidate worker SHA256:
  `D69E1377199D2D503D72F4BC0C2F3C28C5552E5C7718A30036090D65FB4DF928`.
- Graphics handler SHA256:
  `2DBC59229DFBCB956A32C24DE9A8AA5A504021F685885297F5B5AA2AE35697F2`.
- Subtitle handler SHA256:
  `7E7256D6A3AEDEA77F35C06445383AA04AA6C66721C3DADAC57B949936268F23`.

The pack candidate intentionally contains neither a hook/proxy DLL nor machine
installation approvals. These identities identify tested inputs; they do not
make an arbitrary directory assembled from older outputs a verified release.

## Requirements and evidence

| Requirement | Current evidence | Boundary / remaining audit |
| --- | --- | --- |
| Batman removed from production core | Clean live/startup-enabled Win32 DLL build; `Test-CoreExtraction.js` passes project inventories and DLL scan | Historical source remains uncompiled; this is not deletion of unrelated work |
| Three packs and exclusive shared resource ownership | Fresh staging report; `Test-CombinedLivePack.js`; `output/batman-final-native-admission-a/report.json` | Native admission verifies the unchanged retail-targeted candidate, fingerprints, shared hook and callback ownership, not retail engine execution |
| All three packs selected | Candidate `config/packs.json`; combined verifier; normal fixture preserves/remaps this actual selection | Older candidates without this selector are superseded |
| Restricted workers and live combined behavior | `output/normal-combined-final-a/report.json`, 55 exchanges, cleanup=true | Uses actual handlers, worker, production DLL and inline bridge with fixture-owned native bindings |
| Six subtitle sizes and saved/persistent state | Same combined fixture: initialization, seven changes covering all sizes and restoration, native scale blob and persistent INI readback | Visual font texture replacement in Batman has not been re-tested |
| Five startup videos suppressed | Same fixture: real hooked opens fail as missing, unrelated movie opens; physical files remain unchanged | Not a playback test in Batman |
| Graphics effects, PhysX, VSync, MSAA and windowed dimensions | Same fixture: twelve supported setting apply/restore pairs, repeated after subtitle changes; driver dimensions/interval and raw setting readback | No claim that the fixture renders MSAA or PhysX visually |
| Exclusive fullscreen | `output/normal-fullscreen-a/report.json`, two exchanges, cleanup=true | User-authorized separate test; real driver fullscreen/windowed state, backbuffer, desktop dimensions/format/refresh restoration |
| Graphics persistence separation | Outer normal-fixture checks keep the physical original INI unchanged; native reload reads session overlay | More detailed refusal/uncertainty coverage belongs to the transaction suites, not successful-apply checks alone |
| Generic regression migration | Fresh `HelenRuntimeTests.exe` run: `FILE_ROUTING_HOOK_CHILD_PASS`, child exit 0, `PASS` | Exact test executable SHA256 `A2F27717227AB17C0AC58C58B7B70C5C937B4FE6F0E8B3BC8252CAD170C633B2` |
| Current documented workflow | Root/game/pack READMEs distinguish current staging from historical experiments; retired deploy refuses before mutation | No new installation was performed |
| Pure policy behavior | Fresh `Test-Policies.ps1` run: seven groups pass; bundle `output/batman-policy-e7792084a2b24d14ae0953ff6a404f30/Policies.js` | Exhaustive mappings, malformed input, immutable presets and changed-field plans, unsupported Stereo |
| Mutation uncertainty guard | Fresh build/run of `HelenVerifiedOwnerOperationTests`: `VERIFIED_OWNER_OPERATION_PASS` | Five phase failures, original exception propagation, no automatic retry, post-mutation lock, invalid publication, stale baseline, foreign-thread/reentrant refusal; actual handoff successful/failed readback repeated twenty times |
| Transaction ownership and cancellation | Fresh build/run of `HelenOwnerTransactionAdmissionTests`: `OWNER_TRANSACTION_ADMISSION_PASS` | Bound native admission, successful publication, readback mismatch, generation cancellation and close before owner mutation; fixture transaction is not the retail graphics engine |
| Bounded event protocol | Fresh build/run of `HelenLiveEventProtocolTests`: JSON outcome Pass | Actual codec/session framing, malformed/wrong-identity/stale messages, numeric/event contract bounds and thread ownership; does not alone prove OS isolation |
| Standalone graphics | `output/normal-standalone-graphics-final-a/report.json`, 24 exchanges, cleanup=true | Exact final graphics worker/handler and normal DLL; all twelve setting apply/restore pairs without subtitle hooks |
| Standalone subtitles | `output/standalone-subtitle-final-a/report.json`, Pass, cleanup=true | Unchanged staged pack, actual loader and restricted worker; fixture Documents; worker SHA256 `09C6921B6DB1D456432CBBE3CDD3FEA69B0E61D2CEF6DD277343191178EB28EB`; machine-code hook execution covered separately by normal combined fixture |
| Graphics-specific failure boundaries | Fresh `HelenX86RendererVsyncTests` run: capture, display, owner dispatch, owned execution, full transaction and renderer PASS markers | Stale baseline leaves overlay unchanged; corrupted post-apply mirror locks reads/catalogs/retries; original INI stays unchanged; checks 26 supported fullscreen catalog entries without entering fullscreen |

The supplementary renderer fixture failed with D3DERR_NOTAVAILABLE in the
restricted command environment, then passed unchanged in the normal desktop
context. Do not substitute the failed run for the successful one. This fixture
build uses the explicit static support library
`output/native-runtime-static-a/HelenRuntime.lib`; the separate normal-DLL
fixtures above prove the final production DLL path. They are different evidence.

## Refreshed isolation evidence

`output/migration-sandbox-final-a` rebuilds the native proof supervisor (Win32)
and hostile worker (x64). Protocol, Launch and Bridge pass. Hostile checks deny
file read/write, process read/write/handle duplication, children, excess memory,
cross-worker pipe access and direct native IPv4/IPv6 TCP/UDP socket opens, each
with a successful unrestricted positive control. Cleanup reports recovered=true.

The aggregate outcome is **Blocked**, not Pass: the Winsock connection scenario
stops at WSAStartup with error 10107 rather than reaching the expected denied
connect. Do not weaken isolation, alter system networking, or relabel this result
to obtain a green run. Direct native socket denial is additional evidence, not
proof that the Winsock connection scenario ran successfully.

The proof launcher and production `PreparedWorkerLauncher` use the same inspected
LPAC/no-capability policy, no inherited handles, child restriction, suspended
job-bound creation, token verification, 128 MiB memory bound and 10% CPU hard cap.
They are separate launch implementations; the proof is not execution of the
production launcher itself. Production launcher checks the unelevated host gate
before process creation and verifies the suspended worker before returning it.

Exact staged live-worker checks also pass with cleanup=true:
`output/live-loop-final-a/report.json` (infinite-loop interruption/terminal
lifecycle) and `output/live-hash-refusal-final-a/report.json` (wrong approval hash
refused). These use the candidate worker SHA256 recorded above and the rebuilt
live integration supervisor, rather than the native proof worker.

The native test relink completed with LNK4020 warnings concerning type records
in `HelenRuntime.pdb`. The tests passed, but this is not a warning-free debug
symbol build. Treat debug-symbol quality as separate from executable test results.

## Outstanding completion audit

Fresh frontend verification against the final combined GFx's recovered scripts
passes: independent reads, draft state, row behavior, resolutions and compiled
controller tests. The unchanged combined candidate verifier also passes after
these runs. Source checks and recovered-script checks are distinguished from
actual visual movie execution in Batman.

The [handoff record](batman-migration-handoff.md) pins the compatible production
DLL, proxy and complete pack inventory without creating an installation or
approval. Standalone and graphics-specific negative-path evidence is recorded
above. Full completion remains unproven: the sandbox aggregate's Winsock gate is
unresolved, and manual Batman parity requires separately authorized acceptance.

Manual Batman parity is **not performed for this migration**. Earlier user
confirmation belongs to the previous installed implementation and must not be
presented as confirmation of these new scripts. Any installation/manual
acceptance is a separate authorized handoff, not an automatic next action.

See [the migration specification](superpowers/specs/2026-09-13-batman-pack-migration-design.md)
and [chronological implementation evidence](superpowers/plans/2026-09-14-native-menu-catalogs.md).
