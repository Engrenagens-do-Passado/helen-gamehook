# Identity-bound session configuration

`X86SessionConfig` composes the existing native filename/root authorization, cache access and session overlay. It borrows these required dependencies and does no work in its constructor. `SessionConfigSnapshot` retains the issuing composition, authorized logical filename, selected overlay path, original/session byte snapshot and original cache identity. The immutable original anchor comes directly from `SessionIniOverlay::OriginalPath()`, avoiding a second independently supplied path that could disagree with the actual publisher.

Capture authorizes the engine filename/user-root mapping and rechecks location, route path, original bytes and cache identity around the captured baseline. Stage publishes only through the overlay's stale-byte-checked operation, with identity/location/original checks before and after. Reload invokes the existing fixed find-existing/read ABI exactly once for the captured logical filename. VerifySelected checks shape/mask/domains before getters, then requires exact selected cache values plus unchanged original/location/cache identity. Missing values, replaced caches and foreign snapshots are not accepted as fallback state. The enclosing owner transaction still owns mutation lockout, field approval and engine lifetime exclusion.

## Evidence

The fixture first failed to compile for the missing component header. After implementation and correction of a fixture array initializer, `HelenX86SessionConfigTests.exe output/session-config-composition-a` passed. Its native calls target actual compiled fixture ABI entries and owned PE cache/filename slots. Counted-string/root/type binding and physical filename authorization use the production readers. The fixture creates only a fresh direct child of repository `output`.

The expanded fixture in `output/session-config-composition-b` reports `X86_SESSION_CONFIG_PASS` and checks:

- A changed logical filename refuses Stage; a valid Stage changes the actual redirected copy while leaving the original integer at zero.
- Readback before Reload refuses the still-old cache; the fixed native Reload actually reads the redirected file and subsequent VerifySelected succeeds.
- Invalid masks fail before getter entry; an equal-valued replacement cache and a snapshot issued by another composition refuse Reload.
- Through the production `VerifiedOwnerOperation`, a complete Stage/Reload/Verify sequence publishes success once without locking.
- Corrupting owned cache state after a real reload causes verification failure, prevents publication, sets the sticky lock and refuses another Stage on retry. Original bytes remain unchanged even in that failed operation.

`git diff --check` passes. No game process, installation or user save/config file is involved. No commit was made.

## Remaining work

The complete graphics transaction still must connect this component to fresh graphics capture, request validation, cache/payload guards, target capabilities, scalar/no-save payload application, required rendering flushes, one display operation, complete readback and verified menu publication. Normal DLL factory/engine pump activation and nonfatal failure reporting remain outstanding. This fixture proves the session component and its sticky guard composition, not full graphics transaction execution or migration completion.
