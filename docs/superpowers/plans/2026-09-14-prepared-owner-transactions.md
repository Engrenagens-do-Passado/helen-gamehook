# Prepared owner transaction integration

> Execute inline on main using executing-plans and TDD; no installed-game changes or commit.

**Spec:** `../specs/2026-09-13-batman-pack-migration-design.md`.

**Goal:** Establish one prepared-session mailbox lifetime shared by registered owner transactions and the restricted-worker supervisor.

`OwnerTransactionFactory` is a native-only abstract construction boundary. `Create(pack, grant, mailbox)` returns an owned `ApprovedOwnerTransaction`, or throws. It may validate bindings but must not execute mutation phases or start workers. No factory implementation is selected by a worker message. PreparedLivePack takes an optional factory pointer for construction only; an owner grant without a factory is refused. Existing profiles require no factory.

PreparedLivePack validates pack/profile lifecycle ownership before invoking a factory. It allocates its mailbox first, builds registrations using that exact mailbox, then uses existing BoundLivePack one-to-one admission. The prepared object owns the mailbox before Bound, so destruction joins Supervisor first, releases targets second and destroys the mailbox last. Source JavaScript and image pinning remain bounded and complete before Start.

`PumpOwnerTransactions()` requires the prepared owner thread and Ready state, then executes only admitted transactions. It does not wait for JavaScript. Runtime hook placement remains explicit; this step does not auto-pump arbitrary menu or renderer callbacks. Stop closes the source and joins pending cancellation without requiring another Pump.

- [x] Add the native fixture factory and actual LPAC OwnerTransaction, OwnerMissingFactory and OwnerForeignPack cases. Initial native build failed on the absent factory interface.
- [x] Implement shared ownership validation, first-owned mailbox and explicit prepared pump while retaining existing Create calls.
- [x] Build and run restricted-worker cases with verified cleanup, including unchanged scalar/session-INI/subtitle/menu checks in the owner case. Shipping recipes, hook placement and graphics parity remain incomplete.

## Evidence

The first worker run exposed a hard-coded ticket in the subtitle fixture: expected 3, actual 4 after the added owner request. The expected first subtitle ticket now comes from the last explicitly accepted native request, retaining correlation checks.

OwnerTransaction passes with actual LPAC execution and cleanup true in `output/prepared-owner-transaction-e/report.json` (Win32) and `output/prepared-owner-transaction-x64-b/report.json` (x64). These cases exercise compiled TypeScript, verified 10-to-20 native publication, the existing scalar/session-INI/six-size subtitle/menu tests, rejection of foreign/pre-Ready/post-Stop pumps, and Stop with a second unpumped owner request.

Missing factory, foreign profile and unchanged Valid cases pass with cleanup true in `output/prepared-owner-ownermissingfactory-a`, `output/prepared-owner-ownerforeignpack-a` and `output/prepared-owner-valid-a`.

The wrong-source factory case initially failed (`prepared-owner-foreignsource-red-a`: expected admission refusal missing). PreparedLivePack now requires each returned registration to borrow its exact source mailbox. `output/prepared-owner-foreignsource-green-a/report.json` passes with cleanup true.

Latest owner-case host hashes: Win32 `01B72C5F7E56ED990322CA6F0E0D269AE7C69EA94D5595B12958F1BBDDF600B4`; x64 `227EADAF8FE55D17AA76216415C0056ADB76A49E9CA172C9FBE52DD54A526F0F`. The live-enabled Win32 DLL builds after integration. These tests do not prove real game graphics or introduce a per-game native-extension authoring model.
