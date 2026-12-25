# Native graphics capture composition

`X86GraphicsCapture` connects the approved full settings payload, typed viewport/window, renderer/device, actual VSync reader, owner scalar, required auxiliary cache field and pack-owned numeric source projection. Construction borrows bindings without touching native state. `Capture` must run on the established engine thread after the enclosing transaction's required rendering flush, with native lifetimes/concurrent mutation excluded and the logical filename already authorized.

The six observation roles are fullscreen, actual VSync, owner scalar, viewport width, viewport height and auxiliary cached value. Batman declares their output locations in `state-sources.json`; neither its offsets nor its field numbering are compiled into this composition. The auxiliary field is a native-approved `IniNumericBinding`, not a script-selected key. Captured numeric values remain raw; the codec/proposal validation checks their menu and write domains separately.

`GraphicsNativeSnapshot` retains the complete payload bytes, copied actual display state, original viewport/renderer/scalar identities, original cache identity and owned projected values. It retains no COM references across a later reset. Capture requires matching viewport/presentation, validates the auxiliary field, rechecks cache value, scalar owner/value, viewport, renderer/device, actual VSync, complete payload bytes and cache identity before returning. It does not flush, reload, stage, apply, reset, publish UI values or retry failures.

`ConfigCacheIdentity` and the cache reader's `CaptureIdentity` / `RequireIdentity` allow the enclosing transaction to retain cache identity across reload/readback phases instead of accepting a new cache with equal values. Identity snapshots expose no raw pointers to worker transport. The native caller still excludes destruction and must retain the originating reader. Equal metadata from another reader does not authorize a snapshot.

## Verification

- `GraphicsCaptureFixture` first failed for missing `X86GraphicsCapture.h`, then built against the production capture composition.
- The Win32 fixture uses real hidden-window HAL D3D9 presentation and fixture-owned main-image payload/scalar/cache storage. It invokes real fixed-ABI getter code through production readers. Independent literal expected state verifies source precedence; returned snapshots retain the complete original bytes and can be checked against their originating viewport/renderer bindings.
- Injected payload mutation, lost scalar owner, changing auxiliary readback, missing cache value and out-of-domain auxiliary value all refuse capture. A clean capture succeeds after fixture-owned state is restored.
- Cache identity tests first failed for missing methods. Win32 tests verify successful capture/identity checks, replacement-cache refusal despite equal contents, and rejection by a different reader, without invoking getters. Existing reader coverage remains passing. x64 builds and existing unsupported-ABI refusal tests pass; this is not x64 engine invocation coverage.
- Fresh escalated `HelenX86RendererVsyncTests.exe games/HelenBatmanAA/scripts/live-graphics` reports `X86_GRAPHICS_CAPTURE_PASS`, `FULLSCREEN_MODES_CHECKED=24`, `X86_RENDERER_VSYNC_PASS` and `X86_RENDERER_BINDING_PASS`. Only the owned fixture's windowed device is created/reset; no game process or installed game files are touched. Test binary SHA-256: `49A3C8C8B70826E13FF0AE23CC7457C5C297654C711174CBD4CFBA666FD7E88E`.

## Remaining integration

Connect capture to transaction preflight and request generation; compare the event's baseline/actual-detail field to fresh captured state, authorize filename/route, validate cache/payload guards and target capabilities, then run staging/reload/scalar/no-save Apply/flush/display/readback under the existing sticky transaction boundary. Later phases must explicitly revalidate retained identities. Normal DLL factory/pump activation, nonfatal operation-failure handling, frontend parity and legacy retirement remain incomplete. This fixture is not evidence of full migration or in-game parity. Nothing installed or committed.
