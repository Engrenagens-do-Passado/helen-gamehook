# Native display application

`X86DisplayApplication` composes the typed viewport, renderer capabilities, VSync policy service, ordinary resize, startup-bound same-size refresh, synchronous rendering flush and readonly engine-format capture. `D3d9DisplayRequest` carries positive dimensions, canonical fullscreen mode, desired VSync, bounded encoded samples and the change flags from the separately validated full proposal. No Batman offsets or field indices are compiled into either class.

Readiness requires unchanged viewport/window and renderer/device identity, supported display target, exact appropriate call path, registered policy authority when selected, and driver sample support for every declared engine format when samples change. Format roles are bounded, unique and readonly. A missing same-size hook refuses readiness before policy publication. Selected VSync may already match after stock settings Apply; the explicit override must still be published. Unselected VSync must remain at the requested value.

Apply revalidates, publishes selected VSync policy, invokes either resize or same-size refresh (never both), flushes after a display operation, and verifies actual dimensions/mode/VSync with retained ownership. A genuine display no-op makes no native resize/refresh or rendering flush. MSAA render-target readback still belongs to the settings/payload phase; this component does not infer it from swap-chain presentation.

## Verification

The composed fixture first failed for the missing header. Fresh Win32 builds and escalated runs of `HelenX86RendererVsyncTests.exe games/HelenBatmanAA/scripts/live-graphics` pass with `X86_DISPLAY_APPLICATION_PASS`, `X86_GRAPHICS_CAPTURE_PASS`, and existing renderer/VSync markers.

The real hidden-window HAL device is resized through an actual compiled fixture ABI from 64x64 to 73x59 with VSync on, then back to 64x64 with VSync off. The callee verifies the existing viewport receiver and x/y=-1. Call counts enforce one resize and one following flush per request. A no-op makes neither call. A same-size policy change without the startup hook is refused before changing policy. A deliberately successful Reset to the wrong backbuffer width fails post-flush readback. Sample capability readiness is compared with direct driver checks for all three independently named formats, without selecting fallback samples.

A regression test for selected VSync already matching after the preceding settings phase initially failed with the overly strict change-declaration check. The check now preserves unselected VSync but permits selected policy publication even if the actual value already matches; the fresh fixture passes. This is fixture coverage of the ordering condition, not evidence that a particular Batman Apply always resets VSync.

The successful same-size branch is not yet exercised through this top-level component; earlier startup/refresh fixtures separately prove the installed refresh and real Reset path. Fullscreen capability queries run, but this fixture deliberately never switches the user's desktop into fullscreen. Those coverage limits remain explicit. Original game/installed files are untouched; no commit was made.

## Remaining integration

Connect capture, request/policy validation, session staging, settings Apply, unchanged post-effects display checks, this display phase and complete final verification/publication into the production owner transaction. Factory/engine-pump activation, failure reporting, pack/frontend integration and legacy retirement remain unfinished.
