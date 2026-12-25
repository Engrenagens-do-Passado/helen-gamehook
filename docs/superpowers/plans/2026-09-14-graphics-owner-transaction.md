# Complete graphics owner transaction: composition checkpoint

## Implemented contract

`X86GraphicsTransaction` composes the existing capture, session overlay, settings application and display services behind `VerifiedOwnerOperation`. Pack-owned `transaction-policy.json` supplies the event and numeric field roles; the reusable implementation contains no Batman offsets or fixed Batman field indices.

Preflight captures the authorized session, establishes valid native state, flushes rendering, then captures the complete baseline. It validates the captured baseline against the request and the worker proposal, builds a selected payload copy, and checks settings and display readiness. Stage rechecks readiness before editing the session copy. Apply performs settings reload, scalar update, no-save settings application and readback, followed by the selected display operation. Verify rechecks complete payload, independent mirrors, cache values, actual display state, scalar and retained owners after the display phase. Only then does Publish expose normalized actual values under the original request identity.

Preflight rejection leaves the operation eligible for a subsequent request. Failure after the staging boundary retains failed state and locks further mutations through `VerifiedOwnerOperation`; it never publishes the failed proposal as success. No automatic rollback or fallback is claimed. A no-op bypasses settings Apply and display calls but still validates the baseline and final state.

## Fresh verification

Win32 Release targets `HelenX86RendererVsyncTests`, `BatmanConfigFieldsTests` and `HelenX86SessionConfigTests` built successfully on 2026-09-14.

The repository-owned real hidden-window Direct3D fixture returned:

```
X86_GRAPHICS_CAPTURE_PASS
X86_DISPLAY_APPLICATION_PASS
FULL_GRAPHICS_TRANSACTION_PASS C:\dev\helenhook\output\graphics-transaction-27452-31164875
FULLSCREEN_MODES_CHECKED=26
X86_RENDERER_VSYNC_PASS
X86_RENDERER_BINDING_PASS
```

It checks publication absence before success, stale-baseline rejection without session mutation, combined width/VSync/scalar change, a subsequent no-op without another settings call, and an injected mirror failure before display application. Failure retains the last successful publication, locks retry and preserves original INI bytes. The fixture restores only its own hidden-window device for subsequent tests.

`HelenX86SessionConfigTests.exe output/session-payload-composition-g` returned `X86_SESSION_CONFIG_PASS`. All 17 existing compiled TypeScript proposals passed native field and payload checks. Added policy-boundary coverage rejects duplicate, readonly and auxiliary role indices; missing display authority; payload overlap with scalar/auxiliary/readonly fields; unauthorized derived triggers; malformed event IDs; short proposals; and non-integral, non-finite or unauthorized masks. These test existing validation and required no production behavior change.

## Remaining work; not migration completion

The transaction is composed and fixture-tested, but not activated by the normal game DLL factory. Its verified publication must still be transported through the owner handoff and supervisor rather than publishing the worker proposal. Operation failure reporting must distinguish a failed/locked graphics operation from a fatal worker or protocol failure. Factory ownership, exact pack admission, stable engine-owner pumping, menu integration, all-pack packaging and legacy retirement remain outstanding.

Successful same-size refresh is covered in a separate startup fixture, not yet through this whole transaction. Fullscreen capability enumeration does not prove desktop fullscreen transitions. These tests do not establish Batman in-game parity. No installed game files were changed, no game was launched, and no commit was made.
