# VSync transaction integration

Use the existing `D3d9TextureReplacementHookSet` registry and presentation override. Do not install a second device hook owner or publish the requested policy as though it were actual presentation state.

## Read-only preflight

Added `CanSetVsyncOverride(IDirect3DDevice9&)`. It holds the existing registry lock and requires an active owner, registered device and no reset in progress, without COM calls or policy mutation. It is point-in-time availability, not a reservation; `TrySetVsyncOverride` keeps its own locked recheck. The graphics transaction must retain native device ownership and treat a failed publication after staging as uncertain mutation, never retry automatically.

The real pack-free presentation fixture first failed compilation for the missing method. After implementation, the runtime library was rebuilt from the current tree. An initial MSBuild failure was the duplicate PATH/Path environment issue; normalizing the process environment resolved it without code changes.

Fresh fixture root: `output/d3d9-reset-fixture-4a0c871380e24b31b5f00e4a03b42cfc`. Runtime library SHA-256: `5EFD9ADA0C3D51413D82CC969D928537BC8C711DD109DF785997856F42D20032`. Driver-enabled execution reports `D3D9_PRESENTATION_WITHOUT_TEXTURES_PASS`. It checks registered-idle preflight and unchanged ForceOff policy, existing ForceOn/ForceOff publication and actual presentation after windowed resets (including identical-size reset), invalid policy refusal, and preflight/publication refusal after hook removal. Busy-reset refusal is implemented but not independently exercised by this fixture.

## Native device-bound service

Added `D3d9VsyncBinding` in the generic runtime. It borrows one required device without retaining COM resources across reset, delegates read-only readiness and publication to the existing hook owner, reads actual operational primary-swap-chain state and verifies the requested Boolean after reset. Immediate is off; default/one are on; other intervals are refused by this Boolean contract. Caller retains device lifetime/thread authority. Policy publication alone is never reported as actual presentation state.

The fixture first failed for the absent header. The current runtime was rebuilt successfully; library SHA-256 `5746AC8F12B86FD755DD46D05BED0CF6084C77726C5806F388174B261101B3A8`. Real pack-free presentation tests pass using the service to publish both on and off, require verification failure before each reset, and verify actual matching state afterward. Readiness/publication after hook retirement fail explicitly. These tests use actual driver calls and the existing hook registry, not a replacement device owner. Non-Boolean interval refusal and device-loss branches are implemented but not independently covered here.

## Renderer snapshot binding

`X86RendererVsync` now connects the generic VSync service to private `RendererSnapshot` device identity. It requires the original binding's engine-thread/type/owner/device validation before and after readiness, actual interval reads, publication and verification. No native pointer is exposed to the worker. A failure after publication remains the enclosing transaction's uncertainty responsibility.

`StaticRuntimeFixture.props` supplies an explicit opt-in static CRT/non-LTCG build for linking the real runtime into the CMake fixtures. The isolated library is `output/native-runtime-static-a/HelenRuntime.lib`, SHA-256 `C1D736EE62513FBB68294B4D2934F8DE8C74CB52536272C3E100599DBE2496E9`; normal runtime build output was not replaced by this variant. Configure the Win32 fixture with `HELEN_NATIVE_RUNTIME_LIBRARY` set to that explicit existing path. This adds the optional `HelenX86RendererVsyncTests` target; it does not silently substitute a stub when no library is supplied.

The new target first failed for the missing renderer/VSync adapter header. Fresh build and driver-enabled execution pass against the actual D3D hook: desired on/off policy is verified against real reset presentation; pre-reset verification fails; stale owner, foreign thread and foreign binding snapshots refuse publication without changing the prior policy; retired hook authority fails readiness. Existing renderer/viewport and driver-capability checks run in the same fixture, reporting `FULLSCREEN_MODES_CHECKED=24`, `X86_RENDERER_VSYNC_PASS`, and `X86_RENDERER_BINDING_PASS`.

## Remaining full transaction work

Bind preflight/publication to private validated renderer snapshots in the generic graphics transaction; compare actual presentation readback with the requested VSync state after required flush/reset; preserve session-only INIs and sticky post-mutation failure behavior. The native factory, owner pump, full menu integration, old-backend retirement and complete fresh packaging remain unfinished. No game installation changed.
