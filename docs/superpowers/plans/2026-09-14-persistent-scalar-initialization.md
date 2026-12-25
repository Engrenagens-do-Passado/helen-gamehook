# Persistent scalar initialization implementation plan

> Execute inline using executing-plans and test-driven-development. Existing user directions require main, no commit and no actual game installation.

**Goal:** Derive initial native scalar state from the saved INI through the same isolated TypeScript worker before dependent hooks are published, without saving the INI during startup.

**Architecture:** A scalar event can explicitly declare initialization-only persistent input. Native binding resolves its own-pack setting; a native owner captures the original and sends only `[present, int32 value]`. The supervisor performs these exchanges after script load and before Ready, validating the file baseline and existing scalar target before publication. Menu lookup excludes initialization events.

**Tech stack:** C++20, existing LPAC worker and bounded numeric event protocol, TypeScript 6.0.3.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, persistent initialization requirement in `docs/superpowers/plans/2026-09-13-persistent-subtitle-integration.md`.

## Contract

An event remains an ordinary approved scalar target but gains this optional exact member:

```json
"initialize": { "kind": "persistent-ini", "setting": "hud.font" }
```

The event must have two inputs and one output; only a scalar target is allowed. The native input is `[1, parsedInt32]` for a present key or `[0, 0]` for absence. The second zero is an inactive payload, not a manufactured saved value. Malformed present values reject startup. TypeScript explicitly chooses its policy for missing values; any default is game policy, never a native fallback. Initialization does not upsert or save. Initialization-only events cannot be submitted through `PreparedLivePack::TrySubmit` or DLL menu exports.

## Tasks

- [x] Add exact optional initialization input schema (`LivePersistentInput.h/.cpp`, `LiveEventProfile.h/.cpp`) and profile tests. Reject wrong kind/setting, unknown fields, non-scalar target and wrong arity. Keep existing event schemas unchanged when the field is absent.
- [x] Add `PersistentScalarInitialization.h/.cpp` with `Begin() -> array<double, 2>`, `Apply(span<const double>)`, `Cancel()`. It retains a captured setting baseline and borrows the existing scalar target/contract. Tests cover present/absent/invalid int32 values, stale originals, stale scalar, wrong results and one-shot lifecycle. Apply rechecks the original before scalar publication and never calls the persistent writer.
- [x] Add a native `LiveWorkerInitialization` interface consumed optionally by `LiveWorkerSupervisor`. Invoke after `host.Initialize(source)` and before publishing Ready. `BoundLivePack` implements initialization by capturing, dispatching and applying each bound initializer, retaining all dependencies until worker join. `PreparedLivePack` passes that owner and hides startup-only event names from menu submission.
- [x] Extend installed-profile and actual DLL fixtures. Add a policy handler that maps saved font via `SubtitlePolicy.State` and `Scale`, and explicitly selects state 3 for an absent key. Assert native scale immediately after Start/during host CRT using the real patched probe. Check startup left exact original bytes unchanged. Then verify existing live edits still pass. Invalid saved values, bad replies and pending recovery must leave hooks/callbacks unpublished.
- [x] Run profile/native tests on Win32 and x64, actual Win32 DLL/x64-worker fixture, and full native suite. Verify temporary profile/ACL cleanup and update migration status without claiming Batman menu parity.

## Concrete lifecycle

```cpp
host.Initialize(source);
if (Initialization) { Initialization->Initialize(host); }
Status.store(LiveSupervisorState::Ready, std::memory_order_release);
```

For each initializer:

```cpp
const auto input = initializer.Begin();
const auto result = host.Dispatch(initializer.EventId(), input);
initializer.Apply(result);
```

Any exception cancels pending scalar authority and rejects startup. Already staged scalar writes are not rollback transactions; no native consumer/hook is published until all workers and initialization operations succeed. No game callback gains a wait, timer or synchronous IPC path.

The broader migration still requires actual Batman menu wiring, generic graphics recipe extraction, fresh package verification and manual parity; this plan does not redefine those gates.

## Verification evidence

Profile tests first failed for the missing initialization descriptor, and the real prepared-worker test first failed with `Prepared startup did not initialize saved scalar without rewriting the original`. After binding/supervisor integration, Win32/x64 profile and native bound tests pass. Native tests additionally cover cancellation and invalid result bounds; actual fixture inputs remain native-captured rather than script-selected.

- Prepared worker reports: `output/prepared-initialization-green-a/report.json`, `output/prepared-initialization-x64-a/report.json`.
- Actual DLL reports: `output/dll-initialization-{Valid,PersistentOnly,MissingSaved,InvalidSaved,PendingRecovery,BadSource}-a/report.json` and `output/dll-initialization-invalid-reply-a/report.json`.
- Every report is Pass with verified temporary profile/ACL cleanup. An exact-prefix process inventory found no surviving fixture processes.
- Full rebuilt Win32 native suite: PASS, including actual production file-hook child.
- DLL SHA-256: `81B6A6D40B8BC19F92E38D1BC2A468B8C26D04FAF38B0C84939CD247FE7F3309`.
- Real host SHA-256: `5095E60E4952F447FF1272F139E13A785E98B1633451ADB76F1095A172B6E395`.
- Worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
- Compiled normal fixture policy SHA-256: `3CEEB2271882375D6A59808CA8C69944D94731EC77D49FA79C838832643C2292`.

The DLL fixture observes saved font 7 as scale 2 during host CRT initialization; absence explicitly chooses script state 3/scale 4. It reads exact unchanged original bytes before sending live edits, then exercises all six live scales through the patched probe. Initialization-only submission is refused. This is generic lifecycle coverage, not a test of Batman's actual menu thread or callbacks. No installed game changes or commit.
