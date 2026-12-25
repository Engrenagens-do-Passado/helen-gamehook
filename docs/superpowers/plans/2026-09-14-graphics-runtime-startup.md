# Graphics factory and normal runtime startup

Continue inline on main. No game installation, game launch, or commit.

## Implemented

`X86GraphicsTransactionFactory` now owns one optional `X86RefreshStartupPlan` while constructing the sole graphics recipe. The plan copies exact executable identity and refresh metadata; `TakeStartup` transfers it once and seals further construction. It retains no temporary route resolver, pack parser, or asset-file reference. Multiple graphics owners are refused; subtitle and skip packs need no graphics owner.

The normal `LiveScriptRuntime::Create` supplies that factory when session routing exists, prepares all sessions, then retains the transferred plan. Publication still requires all workers Ready on the entry thread. Immediately before callback publication it resolves the refresh site, checks the installed pack-hook ownership range, and installs through the existing one-attempt exact-build refresh installer. A missing source/route/recipe or failed startup requirement cannot produce published callbacks.

`BuildHookInstaller` now records the actual overwrite length separately from resume address and provides `RequireUnclaimedRange`. Adjacent ranges are allowed; overlap with either edge of an installed hook is refused. Removal releases those claims. This check uses installed resolved targets, so it also covers hooks originally located by a pattern.

`GraphicsRuntime.targets` explicitly includes generic native graphics sources in the live-enabled DLL, with no fixture source or Batman literal offsets. The old Batman implementation is still present pending full menu/pack replacement; this change is not legacy removal.

## Evidence

- Test-first factory build failed for missing `TakeStartup`; Win32 `output/graphics-startup-transfer-a` passed retained fingerprint/refresh identity, one-shot transfer and out-of-entry install refusal.
- Test-first native build failed for missing overwrite-range inspection. The complete Win32 native suite subsequently passed, including actual installed-hook edge overlap and adjacent-range checks.
- The real executable-entry refresh fixture now installs through `X86RefreshStartupPlan`. Valid hidden D3D refresh, deliberate readback mismatch refusal, wrong executable hash, wrong original code, and retry refusal all pass. Its mismatch diagnostic is expected negative-test output.
- The normal Win32 Release DLL built with `HelenLiveScripts=true` and `HelenStartupScripts=true`; SHA-256 `5FE2CB5235BBFB0F2241B4B0967483A488EEE760959CA9B42CD028D004741A53`.
- Rebuilt actual proxy/DLL host: `output/live-dll-bootstrap-b`. Fresh neutral inline-menu integration (`output/graphics-runtime-neutral-dll-a`) and wrong-worker-hash rejection (`output/graphics-runtime-wronghash-dll-a`) both pass with cleanup true. These profiles contain no graphics owner and therefore verify non-graphics regression through the new normal runtime, not the graphics-startup branch itself.

## Remaining full-migration work

Add graphics-specific normal-DLL transaction execution coverage, finish immediate graphics reads/catalogs and menu events in the new pack, assemble subtitle/skip/graphics combinations, and retire legacy Batman native code after replacement coverage. The existing owned-graph real D3D and prepared-worker message tests exercise those components separately, not an installed Batman menu. No actual Batman parity claim is made. The fixture static runtime library predates the new hook-range metadata; rebuild it before any new test depends on that changed installer ABI.

## Actual DLL graphics startup fixture

`Test-PreparedLivePack.ps1 -RuntimeDll -Case GraphicsStartup` stages a fresh graphics recipe using its 28 declared assets, binds its config route to the fixture-owned redirected file, and replaces only the refresh descriptor with an exported fixture code site. The host samples that site during CRT initialization and requires the patch before `main`. It also exercises the existing neutral live events. No graphics transaction is submitted: the remaining engine addresses are descriptor data only, never invoked by this test.

`GraphicsCodeRejected` changes the expected conditional-branch displacement and requires the precise code-mismatch diagnostic, no published live callbacks, and no refresh patch. Both cases require the actual DLL; they cannot silently run through the standalone prepared-session factory.

- Initial staging run `output/graphics-owner-startup-dll-a` failed before launch because mandatory PowerShell array binding rejected blank dumpbin output lines. Allowing empty strings in that text-list parameter fixed staging; the exact unique export check remains mandatory.
- `output/graphics-owner-startup-dll-b`: graphics startup passed, cleanup true.
- `output/graphics-owner-code-rejected-dll-a`: wrong code rejected for the expected reason, cleanup true.
- `output/graphics-startup-inline-regression-a`: existing inline-menu regression passed, cleanup true.
- All three use runtime SHA-256 `5FE2CB5235BBFB0F2241B4B0967483A488EEE760959CA9B42CD028D004741A53` and rebuilt host SHA-256 `2133789F5C04A2217E123BEECFDF79112A08254F09256180D9636D5F40AC3DFB`.

This closes graphics startup coverage through the normal DLL, not end-to-end graphics execution or Batman parity. No game installation or launch occurred.

## Actual DLL graphics request and recovery

`-Case GraphicsStartup -RuntimeDll -GraphicsRequest` additionally submits the real 30-number graphics menu request through the exported menu dispatcher. The compiled fixture worker delegates that shape to the actual `BatmanGraphics.GraphicsEvents.Handle`, retaining the small owner-fixture event for its one-number input. The normal DLL validates the 16-number proposal and dispatches its owned graphics transaction through the real private owner window. Only the test harness waits/pumps messages, with a five-second failure deadline; no production polling or timers were added.

The staged config filename descriptor deliberately uses RVA `4294967292`, outside the host image. `MainImageWideStringBinding` refuses it before reading memory, so no remaining game address is reached. Two requests must finish as recoverable native `Rejected` (6), not worker `Failed` (5), successful `Applied` (2), or sticky `Locked` (7). A subsequent subtitle request must apply in the same worker. Existing wrapper assertions check the original preferences bytes, exact redirected preferences bytes, final font bytes and recovery cleanup. This is request/dispatch/preflight coverage, not successful native graphics mutation.

The first fixture assertion incorrectly expected 7 for rejection; captured status 6 and inspection of `LiveMenuStatus.h` identified the test error. No runtime change was needed. Final `output/graphics-request-dll-d` passes with explicit `graphicsRequestRejected` host evidence and cleanup true. The wrapper requires that evidence when requested, preventing an older startup-only host from satisfying this case.

Final regression runs `output/graphics-request-inline-regression-a` and `output/graphics-request-code-regression-a` also pass with cleanup true. All three use host SHA-256 `050E140EFB4D340AC84ADE9D8278F359A71665118902EF3CCCC5931070FBC035`, compiled script SHA-256 `83E7D0C1A3144C651CC2FE414C01AF627B6F1D5703338AB9833B77FAA55BEC7E`, and the unchanged live runtime SHA above. Successful graphics Stage/Apply/Verify/Publish through the normal DLL remains the next integration gap.

## Successful native owner-message graphics application

`GraphicsDispatchFixture` now transfers a separately constructed owned graphics graph into `ApprovedOwnerTransaction`, enables its real private message window, and submits two literal proposals from a distinct native supervisor thread. It does not call `Pump` directly. The fixture main thread dispatches Windows messages until the production mailbox signals completion, checking exact ticket/generation/event identity and the seven normalized verified state values rather than the eight proposal values.

The first request changes actual hidden D3D presentation from width 64/VSync off/scalar 1 to width 73/VSync on/scalar 2; the second restores width 64/VSync off/scalar 1. Existing fixed-ABI callbacks require saving disabled, reload/apply ordering, complete cache agreement and real device Reset. After both requests, the enclosing fixture checks exactly two native Apply calls, restored scalar/cache values and unchanged original INI bytes. The original direct-transaction stale-baseline, no-op, mirror-corruption and sticky-lock cases still run afterward.

The first run correctly refused `GetCurrentProcess()` because its pseudo-handle equals `INVALID_HANDLE_VALUE`. The fixture now owns a duplicated synchronizable process handle for its bounded native-only submitter lifetime. This is not a script worker security test. Failure paths close the mailbox and join the submitter before destroying the registration.

Final Win32 run emitted `GRAPHICS_OWNER_DISPATCH_PASS` plus all existing capture/display/owned/transaction/renderer markers and checked 26 fullscreen modes. Root: `output/graphics-transaction-28512-37409906`; executable SHA-256 `9FF33578E4CFF4359D524047AFC3770897783D297DF439AB3C7A747DBDB9FDB1`. Build and `git diff --check` passed. This closes native successful execution across the owner-message boundary; it still supplies literal proposals, not a real worker or normal DLL. Combining the real worker/DLL startup with this successful native fixture remains required before claiming end-to-end application coverage.

## Real restricted worker driving successful graphics changes

The separate `HelenGraphicsWorkerDispatchTests` target now runs the same owned graph and independent success/restore assertions with `LiveWorkerSupervisor`, a pinned actual worker, a fresh capability-free profile, and a scoped executable grant. The existing native-only target retains literal transport for isolation. `GraphicsWorkerDispatchFixture` requires explicit runner-provided worker path/hash/source, bounds source loading, and keeps the supervisor alive only inside the profile/grant lifetime. It never selects the installed game worker. Normal exception unwinding stops and joins supervision before the registration or native state can be released.

`live-tests/graphics-dispatch.ts` computes the change mask and proposes the fixture's six-field draft. It does not apply values or report native success. The returned completion still has the independently checked seven-field native verified state, distinct from the worker's eight-field proposal. The main thread uses the real message dispatch; no manual `Pump` bypass is used.

The existing `Test-LiveWorker.ps1` runner accepts `-GraphicsHostBuildRoot` only with its Valid case. It copies both executables into a fresh output, supplies inputs only to that child, requires `GRAPHICS_WORKER_DISPATCH_PASS` and final renderer success, and retains its existing bounded capture, worker hash/ACL checks, ownership journal recovery and explicit cleanup reporting.

`output/graphics-worker-execution-a` passed with cleanup true; actual hidden D3D execution root `output/graphics-transaction-34904-37637843`. Worker SHA-256 `0B4ABB16E7FD5E4320EEC1345D778759D5C74EE1F8038BB7DEE0E85A28A7E3B3`, supervisor `09ABB86303C31D9A40284FC0EDDBA720A1195152D86DEA1DB75A8874ABC240BC`, fixture policy `1E473062B82F049478725CBCB9553E0687C9FEE50FC6581E0AE58383D638B571`. The unchanged full Batman graphics policy also passed its sixteen worker exchanges via the updated runner at `output/graphics-worker-runner-regression-a`, cleanup true.

This is successful worker-to-native graphics execution using the six-field fixture policy. It is not successful application through the normal DLL or the full Batman pack, and does not close menu/pack parity or legacy removal. Those remain required. No Steam installation, game launch or commit occurred.

## Immediate read-only graphics snapshot

`X86GraphicsTransaction::ReadState` and its owned-graph forwarding method now return current normalized menu fields plus auxiliary state while idle. This is a fresh native capture, not the last successful publication. Owner/phase checks precede observation; a prepared, partially mutated or failed transaction cannot expose a new apparently valid baseline. Missing or inconsistent native observations throw rather than returning defaults.

The read-only path uses `X86SessionConfig::ReadNativeFilename` and `EngineConfigFileBinding::RequireLogicalName`: it checks the exact approved native cache key but does not reopen the original INI or authorize staging. The existing mutating preflight retains its full physical file/root/overlay validation. No worker exchange, rendering flush, reload, application, filesystem lookup or file write was added to the snapshot path.

Test-first compilation failed for the missing `ReadState` method. The Win32 D3D fixture now verifies initial values before any application, a fresh externally changed scalar while the original INI is exclusively open, wrong logical source and foreign-thread refusal, updated values after successful application, and refusal after a post-Apply integrity failure. Trace/call assertions verify no rendering flush or native Apply was introduced by reads. Existing graphics execution and mutation-lock tests continue to pass.

Native root `output/graphics-transaction-33432-37938406` passed. Restricted-worker regression `output/graphics-immediate-read-worker-a` passed with cleanup true and supervisor SHA-256 `BD9063C9A602D49679D7D9E69368A2E09D3B892BE58D7CB94814BC821F867748`; the current built executable hash matches the staged copy. The snapshot API is not yet exposed by an approved menu read operation. Per-row read availability and resolution catalogs also remain unfinished; this full coherent snapshot is a foundation, not a claim that those menu requirements are complete.

The live/startup-enabled Win32 Release DLL also rebuilt successfully: SHA-256 `79F1518C1E6786BBC3EF4D444914E41BC32B8CF14033388524A5F3CFDB19A61A`. Rebuild the bootstrap host to copy this newer DLL before subsequent actual-DLL integration runs; earlier fixture reports identify the older runtime explicitly.

The next checkpoint implements explicit approved owner-field menu reads; see [native owner menu reads](../../native-owner-menu-reads.md) for the API, rejection tests and newer DLL evidence. This supersedes the earlier statement that no menu read operation exists, without implying completed Batman frontend integration.
