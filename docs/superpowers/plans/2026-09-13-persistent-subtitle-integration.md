# Persistent subtitle integration

Execute inline on main under the approved migration spec. Do not install or commit.

## Ownership design

A persistent INI setting is not a session route. Declare its bounded candidate paths, root, section and key in the owning pack. A separate host approval authorizes that setting's numeric range and the owning pack's scalar slot. This permits subtitle persistence to share a file with a graphics-owned session route without granting the subtitle worker authority over graphics keys or duplicating route ownership. When a route exists, persistence must use the verified selective synchronization mechanism.

Paths, key selection and native file operations remain host-owned. TypeScript owns the font/state/scale mapping. Capture the persistent baseline before asynchronous evaluation; reject stale/cancelled results. Persist with checked readback before publishing dependent native state, and preserve recovery information/lock further mutation on uncertainty. Initialization evaluates the selected saved value before dependent hooks become visible. No worker waits from menu/render callbacks.

## Required steps

- [x] Add bounded persistent-setting pack declarations and actual-loader tests. Reject duplicate identities, unsafe candidates and competing cross-pack claims on the same candidate/key. Do not make declarations themselves authorize writes.
- [ ] Implement a generic native selected-INI read/persist owner, captured baseline and fail-closed transaction/recovery tests; preserve session-only graphics through selective synchronization.
  - [x] Capture ordered candidates with explicit missing-key state, bounded pinned reads, physical file identity and foreign/stale snapshot refusal.
  - [ ] Implement retained write transaction, verified recovery artifacts, selected session synchronization and coordinated scalar publication.
    - [x] Implement/test two-phase native file save and selective session synchronization, with exact baseline backup retained through explicit completion.
    - [x] Verify the new owner under active file hooks, including original/session separation and failure cleanup under the retained route lock.
    - [x] Persist bounded recovery records with exact path/hash association and fresh-process refusal, including forced-exit coverage.
    - [x] Connect a serial native scalar proposal owner with pre-evaluation file/slot baselines, persist-before-CAS ordering and retained recovery.
    - [ ] Surface recovery diagnostics through the host failure path and complete independently approved pack binding.
- [ ] Add independently approved persistent-setting/scalar grants, own-pack binding and real worker proposal tests covering all six Batman sizes and invalid/stale/cancelled results.
  - [x] Parse an exact independently installed persistent-setting/scalar grant and require its two-output event shape.
  - [ ] Resolve approved setting/slot ownership and validate physical cross-pack file/key claims before activation.
- [x] Add explicit saved-state initialization input and completion before native hook publication; test actual DLL startup and failure gating.
- [ ] Wire stable Batman menu callbacks and TypeScript handlers for saved/live state, with no duplicated legacy writer. Preserve texture replacement and six-size menu parity.
- [ ] Stage fresh subtitle candidate and run automated parity/provenance checks. Manual game parity and installation remain separate handoff gates.

The graphics recipe extraction, skip-video package staging and full migration acceptance gates remain part of the overall goal.

## Declaration checkpoint evidence

- Actual loader tests first failed for missing `BuildDefinition::PersistentIniSettings`, then exposed incorrect filesystem normalization of INI names and acceptance of persistent candidates overlapping hidden files. The implemented checks pass on Win32 and x64.
- Coverage includes exact optional schema, retained candidate ordering, unknown fields, root/traversal/stream/device/wildcard/trailing-alias refusals, duplicate candidates, 8/9 candidate and 32/33 setting limits, cross-pack same-key refusal, distinct same-file keys, slash-sensitive INI names, unambiguous section/key boundaries and active missing-file overlap.
- Win32 loader-test SHA-256: `113C1A19D5A50C7EBB8EBE9B2EC48C495DA9F0C0C855E7027EB6F06E95441F6D`.
- x64 loader-test SHA-256: `6B9B47F3C93A3E437988E18B338D6D522FC611FF7021EE0C1693247D1EC69471`.
- Full rebuilt Win32 native suite: PASS; build log `output/persistent-pack-native-build.log` has no warning/error records. DLL SHA-256: `407E0B40A5AFB9505735B86D4F1FE5D3C92FC27C64D24F1B25CDC56DAE78C7B2`.
- These checks are textual resource admission, not physical alias authorization or persistent script execution. The native owner, independent grant, initialization and menu steps above remain open. No installation or commit.

## Native capture checkpoint evidence

- `PersistentIniSetting` reads native-approved ordered candidates without granting scripts file access. It distinguishes missing files from malformed/unreadable files and exposes missing keys explicitly for later authorized upsert.
- `ScriptAssetReader` retains its 64 KiB nonempty script/profile limit. Its separate native configuration read permits empty files and at most 16 MiB, keeping pinned ordinary-ancestor, single-link and sharing checks.
- An actual regression first failed with `Same-byte replacement file was accepted as the captured original`. Capture now records volume/file identity through the same handle as the bytes, and preflight rejects replaced objects as well as changed bytes or selection. This is preflight, not a lock across asynchronous work or a complete write transaction.
- Fresh Win32 and x64 builds and runs report `PERSISTENT_INI_SETTING_CAPTURE_PASS` and `SCRIPT_ASSET_READER_PASS`. Cases include first-key selection, foreign issuer, changed higher-priority selection, unrelated-byte changes, same-byte replacement, empty sole candidate, UTF-16 exact-byte capture, malformed encoding, all candidates missing, exact configuration byte limit and one-byte-over-limit refusal.
- Capture test executable hashes: Win32 `89816B9A71840CA3AF451B6B1AF49D0C414C837E23D2EDFE21EA2371417A88DE`; x64 `FFF16ABBAB1D344D419709A83BDC0671B64FECE104DA98E2284B80106B90FAE4`. The rebuilt live-enabled DLL and full Win32 native suite also passed; compiler/linker log: `output/persistent-capture-native-build.log` (no warning/error records). The initial PowerShell wrapper could not load its error-mode helper under execution policy; native test mains independently set console-only error mode and the full suite exited zero.
- Persistent writes, independent grant binding and saved/live initialization are still unimplemented. No installed Batman files were changed and no commit was made.

## Two-phase write checkpoint

`PersistentIniWriter::Begin` binds the existing native selector and routing service, validates an encoded key value and stale snapshot, retains a verified sibling backup, and writes through an exclusive original handle after comparing physical identity and bytes. It flushes/readbacks that handle and selectively synchronizes the one committed key. Writes are in-place under exclusive handle ownership, **not a crash-atomic file replacement**. An interrupted/partial write requires explicit recovery; no automatic rollback is claimed.

The returned `PersistentIniWrite` must be explicitly completed after dependent native state publication. Completion rechecks the committed original before deleting its backup. Abandonment after mutation, synchronization failure, or failed completion latches the writer and retains recovery. Preflight refusal does not latch clean state. `StagedFileCopy::PreserveForRecovery` prevents destruction from deleting an uncertain transaction's baseline.

Actual-file tests cover persistent/session key separation, verified baseline retention and cleanup, stale/invalid-value refusal, abandonment, immediate sticky completion failure, UTF-16 preservation, empty-file upsert, and real selective synchronization failure caused by an invalid hardlinked overlay. That failure proves the original mutation occurred, the route becomes unusable, and the exact pre-write backup survives.

Fresh Win32/x64 write, capture and reader runs all pass. Write-test hashes: Win32 `958D8FF2442C49A5BDB6C289A01A89F2D7044B504ED77859B569B7CD55C76FA8`; x64 `FC5A1DF926209B152C97507E7084DAE54628A7C2A0059049223102004F30A75D`. Tests first demonstrated missing transaction support, then caught changed-file completion discarding recovery and completion remaining retryable until destruction; both regressions are now green. The full rebuilt Win32 native suite also passes after the shared staging change, including the existing actual IAT fixture; that existing fixture does not yet invoke this new writer.

This primitive is not compiled/bound as a persistent script capability in the DLL yet. Durable recovery association/diagnostics, actual scalar completion wiring, independent host approval and startup/menu integration remain open. No game installation or commit.

## Active-hook persistence checkpoint

The production IAT fixture initially failed with `Persistent capture read the redirected session instead of the approved original.` The native selector's attribute call and shared reader's open/read/close calls were still going through the executable imports. The writer also used imported handle operations after its native-export open, which was unsafe inside the retained routing transaction.

`NativeFileApi` now resolves a fixed immutable set of Windows file exports once. `NativeFileHandle` owns cleanup through that resolved close function. Native configuration capture and persistent writing use that table for attributes, opening, physical inspection, size/seek/read/write/truncate/flush and checked close. There is no worker-selected export or global routing bypass.

The actual production-hook child now checks native original capture against a deliberately different session file, completes a persistent save while preserving session graphics, refuses a native sharing conflict without mutation/locking, and exercises a post-write synchronization failure while retaining the exact original backup. It reports `FILE_ROUTING_HOOK_CHILD_PASS`, and the full Win32 native suite passes. Fresh Win32/x64 writer, capture and shared-reader builds/runs also pass. This proves the new file owner under hooks, not persistent script binding or final Batman menu integration.

## Durable recovery checkpoint

An actual regression first demonstrated `A new writer ignored unresolved on-disk recovery`. The native writer now checks every candidate for a reserved recovery marker before proceeding. Before mutation, `PersistentRecoveryRecord` verifies/flushes the backup and publishes a bounded, checked, flushed `prepared` JSON record with native original/backup paths and SHA-256 of both baseline/proposed bytes. The marker is created exclusively and retained by handle. No record-provided path is used to authorize IO.

Completion first flushes `committed` evidence, then cleans the backup and its own marker. Failed cleanup remains explicit and blocks later writes. Prepared/committed interpretation, partial-cleanup limits and the absence of automatic restoration are documented in [persistent INI recovery](../../persistent-ini-recovery.md).

Win32 and x64 tests pass for ordinary writes, phase/provenance retention, fresh-process refusal, blocked backup cleanup and foreign/malformed evidence. Both architectures also terminate their own fixture process with an outstanding operation, bypassing all local C++ destructors; a separate invocation refuses another write. Independent PowerShell JSON/SHA-256 checks pass for both retained backup and current original:

- Win32: `output/persistent-record-crash-eaf879eb5f084a45a3fd9b93668c919a`.
- x64: `output/persistent-record-crash-31003b91bc9f40c0a3f9144cd3f0ea43`.

These are actual forced-process-exit tests, not a power-loss or crash-atomic guarantee. The host error/reporting path, explicit recovery tooling, scalar coordinator, independent grant and saved/menu integration remain separate work. No installed game change or commit.

## Persistent/scalar proposal checkpoint

`LivePersistentScalarTarget` now accepts only a two-number proposal for its native-approved integer setting and float32 slot. `PersistentScalarOperation` captures exact request identity, original selection/bytes and scalar baseline before evaluation. Apply consumes pending authority on every outcome, checks bounds/shape/correlation and both stale baselines, saves and verifies the persistent/session key first, performs one scalar compare/exchange, verifies the scalar, then completes recovery cleanup. A failure after persistent mutation leaves the writer locked with recovery; it does not retry or invent rollback. This is ordered publication, not atomic multi-resource storage.

Win32/x64 native tests pass for all six literal subtitle value pairs, foreign event/ticket/generation, malformed/nonfinite/fractional/out-of-range values, replay, cancellation, stale file/scale, signed-zero stale state, float32 bound rounding, unchanged unrelated slots/session graphics and a real synchronization failure that occurs before scalar publication.

The compiled `SubtitlePolicy.ts` also runs through the actual LPAC worker, mailbox and supervisor into this target. Both Win32-host/x64-worker and x64-host/x64-worker fixtures pass `Persistent`, `PersistentCancel`, `PersistentSlotStale` and `PersistentFileStale`. Test-only gates make pre-dispatch revocation/staleness deterministic; production menu callbacks gain no waits or timers. Each report verifies temporary profile/ACL cleanup and unchanged copied-worker bytes.

- x64 reports: `output/live-persistent-worker-valid-a/report.json` and `output/live-persistent-worker-{PersistentCancel,PersistentSlotStale,PersistentFileStale}-a/report.json`.
- Win32 reports: `output/live-persistent-win32-{Persistent,PersistentCancel,PersistentSlotStale,PersistentFileStale}-a/report.json`.
- Worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
- Compiled subtitle-policy SHA-256: `42FB82370F2D24C906534B7D8BF3475A8A8A7B2BC6DAB57D0D51DB1FAD666DDE`.
- x64 supervisor SHA-256: `03027602367C1B1D377958AB217AB12013BE989F78CB0E9E3017AB6C2637BB55`.
- Win32 supervisor SHA-256: `149B215FF276FE430D7F483C914E4D57F0328DD910D8CEA3A5A8634A5FA3CDDC`.

The fixture constructs trusted native resource bindings directly. Installed-profile persistent grants, physical/cross-pack ownership binding, saved-state initialization and Batman menu callbacks are not implemented by this checkpoint. A late concurrent slot change during the disk commit is guarded by the final CAS, but that exact race has not yet been deterministically injected. Do not present these results as final pack migration or complete concurrency/security validation. No installed game changes or commit.

## Persistent approval schema checkpoint

`LivePersistentScalarGrant` now parses exactly `kind`, `setting`, `slot`, `minimum`, `maximum`, `scalarMinimum`, `scalarMaximum`. IDs name own-pack declarations; the approval has no paths/INI keys. Integer bounds are checked before int32 narrowing, scalar bounds are finite and float32-representable, and `LiveEventProfile` requires exactly two outputs. Unknown kinds/fields, injected paths, missing IDs, string coercion, fractional/overflow/reversed bounds and wrong output shape are rejected.

Fresh Win32/x64 profile tests pass through both the event parser and complete installed-profile parser. Existing bound scalar/session fixtures and the full rebuilt Win32 native suite pass. `BoundLivePack` currently refuses persistent activation explicitly, rather than treating the new variant as a session grant or silently falling back.

Next binding work must resolve logical roots without manufacturing a session route policy, retain setting owners longer than their targets, revalidate native candidate syntax/physical aliases and recovery state, and reject cross-pack claims on the same resolved original/key even when logical roots differ. Only then connect this approval to `LivePersistentScalarTarget` and test actual prepared pack/DLL activation. No installation or commit.

## Path-only native resolution checkpoint

`FileWriteRouteResolver::ResolvePath` now resolves a declared game/Documents candidate without manufacturing a write/read policy or granting IO. Only the selected root must exist; the candidate itself may be missing for ordered persistent selection. It independently rejects traversal, rooted paths, streams, control characters, wildcards, trailing dots/spaces and reserved device spellings. Existing route resolution behavior is unchanged.

The bound-pack fixture first failed to compile because the path-only operation was absent. Fresh Win32/x64 runs now pass, including 21 invalid candidate spellings, missing/unknown roots, independent Documents resolution and the valid non-device name `COM10.ini`. The rebuilt live-enabled DLL and complete Win32 native suite also pass, including the actual file-hook child. `git diff --check` passes (Git reports the existing LF/CRLF conversion notices).

This is lexical resolution only. Physical/short-name alias admission, recovery-marker checks at activation, cross-pack claims and persistent target ownership binding are still pending; persistent activation continues to refuse explicitly. No installed Batman changes or commit.

## Native persistent binding checkpoint

`BoundLivePack` now binds the approved setting and float32 slot from exactly one own-pack declaration and retains native setting owners longer than proposal targets. It constructs the existing persistent/scalar coordinator instead of unconditionally refusing the grant. Binding reads/validates the selected original without writing. A native routing owner remains required for selective synchronization even when no session route is present.

`PersistentSettingAdmission` resolves every candidate and checks ordinary pinned ancestors, single-link files, normalized native long-path identity and unresolved recovery markers. Missing candidate suffixes remain explicit absence. `LiveScriptRuntime::Create` checks all active resolved file/section/key claims before preparing any worker, catching conflicts across differing logical roots. Different keys in one file remain allowed.

Fresh Win32/x64 `HelenBoundLivePackTests` and `HelenLivePersistentScalarTargetTests` pass. Bound tests cover actual approved persistence/scalar publication and cleanup, missing/duplicate setting declarations, missing own-pack slots, unsafe candidates, absent routing, selected/unselected recovery markers, hardlinks, an unselected directory candidate, same-file/key cross-root conflicts and distinct-key acceptance. Both architectures report `PERSISTENT_SHORT_ALIAS_REJECTED` using actual Windows short names. The rebuilt live-enabled DLL and complete Win32 native suite pass, including `FILE_ROUTING_HOOK_CHILD_PASS`.

The first binding run reached persistence but its assertion expected a final newline that the existing INI codec does not emit; inspection confirmed exact `[HUD]\r\nFont=10` bytes and cleanup, and the fixture expectation was corrected. No codec behavior was changed.

Installed-profile/LPAC and actual DLL persistent activation still need end-to-end fixtures. The new admission code's reparse-point branch and mapped-drive aliases have not received dedicated new adversarial fixtures yet. Recovery diagnostics, saved-state initialization and Batman callbacks remain open. No installation or commit.

## Installed-profile and real-DLL persistence checkpoint

The neutral split-pack fixture now declares a persistent setting and an independently installed event 23 approval. Its freshly compiled handler calls the actual `BatmanPolicy.SubtitlePolicy` implementation. The prepared-pack fixture first failed with `Prepared persistent event rejected` before that event was wired, then passed all six states through actual loading, LPAC execution, native persistence, scalar publication and recovery cleanup on both Win32-host/x64-worker and x64-host/x64-worker.

The real DLL fixture sends all six states and checks its genuinely patched native probe after each completion, then returns to scale 4/font 8. The runner independently checks final original bytes, session-only preferences and marker cleanup. Wrong worker hash, foreign pack, bad script source and unresolved recovery on an unselected candidate all reject activation without publishing callbacks/hooks or changing the persistent original. Foreign recovery evidence is preserved.

- Prepared reports: `output/prepared-persistent-green-a/report.json`, `output/prepared-persistent-x64-a/report.json`.
- DLL reports before the standalone dependency fix: `output/dll-persistent-valid-a/report.json` and `output/dll-persistent-{WrongHash,ForeignPack,BadSource,PendingRecovery}-a/report.json`.
- All reports show receipt-owned temporary container removal and exact copied-worker ACL/hash restoration. A native process inventory found no remaining processes beneath these fixture prefixes.

The standalone fixture then reproduced `Persistent grant requires an initialized native routing owner`: DLL dependency initialization still depended exclusively on session route declarations. `ActivePackSet::RequiresFileWriteService` and `RequiresDocumentsRoot` now include active live persistent declarations, while inert declarations request neither. Both initialization paths consume these requirements. This creates an empty native transaction service for persistent-only operation; it does not manufacture a session route.

Win32/x64 dependency/bound tests pass for empty, inert, persistent-only game/Documents and session-only selections. The complete rebuilt Win32 native suite passes. Fresh real-DLL `PersistentOnly`, combined `Valid`, and `PendingRecovery` fixtures pass with cleanup verified:

- `output/dll-persistent-dependencies-{PersistentOnly,Valid,PendingRecovery}-a/report.json`.
- DLL SHA-256: `11E6EE150F6D3C7CCAB96E5B9AD1BC052A160DEFEEDE7728EB81F6C1E301B7AB`.
- Host SHA-256: `0E90F8332EAD7A9A48C4A7A9AFA0415596435892B55838119B05AC58F1B311DE`.
- Compiled combined fixture source SHA-256: `9EE613532A9F8CA93DF166838D513335E5C43F523A8D6C05D0523A3BFED959BA`.
- Worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.

These prove live changes after initialization, not saved-value initialization before dependent hook publication. That startup protocol and actual Batman menu callbacks are next. No actual game installation or commit.

## Saved-state initialization checkpoint

The startup protocol is now implemented and verified as described in [persistent scalar initialization](2026-09-14-persistent-scalar-initialization.md). An explicitly approved initialization-only scalar event reads a native-captured `[present, int32 value]`, performs its worker exchange before supervisor Ready, and revalidates the file/scalar baselines before publishing. It never invokes the persistent writer and cannot be submitted by native menu callbacks.

Actual DLL fixtures observe the saved scalar through the patched probe during host CRT initialization, read unchanged original bytes before live edits, then retain all six live size changes. Missing keys select explicit script policy without being saved. Invalid saved text, invalid startup replies, script load failure and pending recovery prevent callback/hook publication. Win32/x64 native and prepared worker tests and the complete Win32 native suite pass; fixture reports verify temporary profile/ACL cleanup. See the linked plan for hashes and exact reports.

Actual Batman callback wiring, menu-state presentation, texture/pack staging and the broader graphics/skip-video migration gates remain open. No installation or commit.
