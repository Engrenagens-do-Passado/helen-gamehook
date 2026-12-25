# Owner transaction admission implementation plan

> Execute inline on main with executing-plans and TDD. No installation, commit or new native escape hatch.

**Spec:** `../specs/2026-09-13-batman-pack-migration-design.md`.

**Goal:** Bind independently approved live events to exact own-pack native transactions, with the existing handoff and verified mutation boundary.

**Architecture:** The strict `owner-transaction` target schema contains only `kind` and `recipe`. A trusted native caller supplies `ApprovedOwnerTransaction` objects, each retaining its immutable pack/build/recipe identities, an owned `OwnerThreadTransaction`, a `VerifiedOwnerOperation`, an `OwnerThreadHandoff`, and its supervisor adapter. These objects cannot be created by worker messages. The object borrows the source mailbox, which must outlive joined shutdown.

`BoundLivePack::Create` accepts an optional owned vector of these registrations. Before consuming any, it rejects foreign pack/build identities, repeated recipe registrations, missing requested recipes, repeated recipe requests and unused registrations. Accepted registrations become ordinary router targets. `PumpOwnerTransactions()` invokes only these retained operations with their source mailbox's current generation and closes the handoff if its source is closed. This is an explicit native callback operation, not a timer or a worker wait.

Existing scalar/session-INI/persistent behavior remains unchanged. Initialization-only events remain scalar-only. Empty owner event input/output vectors are rejected. Profiles carry bounded numeric contracts; transactions still must validate semantic constraints and native ownership independently.

This step does not add a graphics recipe implementation or an unrestricted native-call API. PreparedLivePack still supplies no registrations until its startup-owned mailbox/recipe construction is integrated; owner profiles therefore fail closed there.

- [x] Add an executable admission test using parsed profiles, actual BoundLivePack, router, handoff, owned-state transaction and real owner/supervisor threads. Require matching admission and verified publication; reject missing, foreign, duplicate, reused and unused registrations and unknown schema members. Observe RED with missing support.
- [x] Implement `LiveOwnerGrant`, `ApprovedOwnerTransaction` and BoundLivePack admission/pump integration. Keep existing alternatives explicit to avoid variant fallthrough.
- [x] Build/run the admission test on Win32 and x64, plus existing profile/owner transaction regression tests. Record exact scope; leave full graphics/PreparedLivePack activation incomplete.

Evidence: `HelenOwnerTransactionAdmissionTests`, `HelenLiveScriptProfileTests` and `HelenVerifiedOwnerOperationTests` pass on Win32 and x64. Admission additionally checks null ownership, empty contracts, forbidden initialization and two distinct events requesting one recipe. Execution covers success, actual-state readback mismatch, generation cancellation and source close; cancelled work drains without another owner frame. The existing Win32 `HelenBoundLivePackTests` passes in a fresh output directory. The Win32 live-enabled DLL builds with all new dependencies listed explicitly in its project.

Actual restricted-worker regression: `output/batman-owner-admission-regression-a/report.json` reports Pass and cleanup true for the unchanged staged subtitle pack plus declarative skip-video pack. Host SHA-256 is `83B5FEBC7861D17BB206DE67786FC531D7BBE6082F1895BF6C9176FD94BDF535`. This covers native pack loading and all subtitle changes, not real game/machine-code execution or graphics recipe activation.

Next integration requirements remain: construct recipes from approved pack bindings, establish game-thread ownership before callback publication, integrate PreparedLivePack's source lifetime and pump, and retain explicit apply failure/lock status without claiming applied values. None is replaced by a native per-game plugin.
