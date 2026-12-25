# Prepared menu failure disposition

## Integration correction

`PreparedLivePack` previously consumed menu status with the success-only mailbox API. A native operation rejection therefore rethrew through the menu callback and left its pending ticket uncleared. The prepared neutral-pack fixture reproduced the issue at `output/menu-owner-failure-red-b`, with the explicit diagnostic `Native phase exception escaped menu status: 1`.

The prepared session now exposes `TakeOutcome` and uses it for menu-owned completion. It consumes only the matching ticket, retains the original cause for producer-side diagnostics, and maps rejection to status 6 and sticky mutation lock to status 7. Existing status values 0 through 5 are unchanged. Worker failure remains status 5. The strict `TakeCompletion` API still rethrows native failures for callers that request success-only semantics, but ownership and menu state are updated before it throws.

`MenuFailure` returns the retained original exception only on the producer thread. New menu admission and explicit generation cancellation clear that diagnostic; cancellation does not clear the native transaction's mutation lock. Unrelated scalar reads and subtitle operations remain available while an owner recipe is locked.

## Evidence

- x64 prepared neutral-pack OwnerTransaction fixture passed at `output/menu-owner-failure-green-a`.
- Win32 prepared host with x64 isolated worker passed at `output/menu-owner-failure-win32-a`, including original exception preservation, diagnostic clearing, cross-thread refusal, status 6/7, no locked reentry, and unrelated subtitle changes afterward.
- Ordinary Win32 prepared-pack regression passed at `output/menu-outcome-valid-win32-a`, covering saved subtitle initialization, scalar/INI changes, menu lifetime/cancellation and shutdown.
- Both Win32 runs reported cleanup true and host SHA-256 `429BE53C8B1E46DD98CD2098CDB2D2A4BEDE6112799A3305CC9AB905FE431B75`.

These are real split-pack/profile loading and LPAC-worker fixtures, but not normal Batman DLL activation. Temporary profile permissions were removed by their owning runner; installed Batman files were untouched. No commit was made.

## Next integration boundary

The production factory still needs an owning graphics recipe object. Existing `X86GraphicsTransaction` borrows its capture, session, settings, display, rendering, payload, codec and policy; a factory cannot construct those as locals. The owner must retain all lower-level bindings, the authorized session overlay and field declarations before constructing dependent services, and the final transaction must die before those dependencies.

`OwnerTransactionFactory::Create` is already passed the exact loaded pack and native recipe grant, and `ApprovedOwnerTransaction` retains a unique transaction with the guard/handoff. Normal `HelenGameHook/LiveScriptRuntime.cpp` still calls PreparedLivePack::Create without a factory. Pack/build admission, recipe asset ownership and startup refresh installation must be connected before changing that call. No game-specific offsets or Batman class should be introduced into the native runtime to shortcut that step.
