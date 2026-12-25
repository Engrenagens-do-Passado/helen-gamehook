# Refresh startup installation

Continue the approved Batman migration inline. Use the existing executable-entry handoff, not a new timer or a late installation permission flag.

The generic installer accepts an independently admitted native refresh definition and exact build match. It requires `EntryPointBootstrap::IsInitializingOnCurrentThread`, verifies the actual executable filename/size/SHA-256, resolves exact original bytes, pins its module and the bridge's module, prepares immutable destinations, and commits one eight-byte E9/NOP splice through `MemoryPatch`. Failed patching restores bytes or terminates if restoration cannot be proven. No destructor restores a permanent splice. A successful state is published only after commit. No retry after an installation attempt claims the startup operation.

The caller must independently admit the recipe and ensure no conflicting hook owns the site. This API is native-only and cannot be invoked or supplied addresses by a worker. Matching a fingerprint is compatibility evidence, not pack trust.

Verification: a statically imported owned DLL arms the real entry bootstrap and installs into a ten-byte read/execute section exported by an owned host. Check the original site before install, permanent E9/NOP bytes and executable protection afterward, matching installed metadata, duplicate refusal during initialization, and late refusal from host main. Separate process modes reject a wrong executable hash and ensure original bytes remain. The existing bridge/activation tests retain branch and machine-state coverage. Never launch or patch Batman.

Remaining after this slice: actual pack factory invocation/admission, anchored same-size operation composed with viewport/renderer snapshots, complete graphics transaction, worker/pump and frontend integration, retirement of the old backend, fresh pack inventories and parity verification.

## Implemented and verified

Added `X86RefreshStartupHook.h/.cpp` and the owned `RefreshStartupFixture.cpp` / `RefreshStartupHost.cpp`. The first build failed for the absent installer header. Implementation uses the existing entry gate, executable fingerprint service, module pin service and transactional memory patch. It permanently commits only after all native preparation and exact-site revalidation; installed state is distinct from bridge preparation.

Fresh Win32 `/W4 /WX` builds and executions pass all three separate-process cases: valid installation, wrong executable SHA-256, and wrong exact instruction bytes. The valid case checks pre-CRT installation, permanent eight-byte JMP/NOP shape, read/execute page protection, native destination in the DLL, installed-state admission, duplicate refusal, and late refusal. Rejection cases check original bytes unchanged, installed state absent, no retry, and late refusal. The host site is owned fixture code; it is not executed by these installation tests. Real decision execution remains covered by the separate bridge suite.

This installer is not yet called by the normal DLL's pack factory. It deliberately does not invent recipe trust or conflict admission: those must come from the enclosing approved factory before installation. No game files or game processes were touched.

## Connected native invocation

`X86RefreshInvocation` connects installed-state checking, exact resize entry resolution, declared return-chain resolution, scoped activation and the real anchored wrapper. Required native identities, positive signed-int-sized dimensions and exact mode are checked before calling. Return without decision consumption is an error. This low-level native operation does not establish engine-thread authority, typed viewport/renderer ownership, unchanged display state, successful D3D Reset, persistence or settings publication; those remain the enclosing transaction's obligations.

The host now has an owned resize/probe call chain and a 17-byte executable decision section. Unlike the earlier installation-only fixture, it executes the actual installed jump after host startup. Tests first failed linking the absent invocation implementation. Fresh Win32 builds and executions pass: invalid dimensions/null identity prevent calls; a wrong device permits the surrogate call but reports unconsumed failure and takes the ordinary skip branch; the correct identity forces rebuild; literal ECX/stack arguments match; an ordinary probe afterward confirms activation cleanup. Both rejected startup variants reject invocation without calling the surrogate. The valid host reports `REFRESH_INVOCATION_PASS`; all three report `REFRESH_STARTUP_PASS`.

Next: compose this native operation with validated viewport/renderer snapshots and required owner-thread/flush/readback ordering, then activate through the approved graphics factory. No actual D3D reset or Batman execution occurs in this CPU-only fixture.

## Viewport/renderer composition

`X86ViewportRefresh` now owns refresh/resize/thread declarations and borrows required viewport/renderer bindings. Construction rejects differing device-field offsets. Readiness checks engine-thread authority, original typed object/device identities, actual presentation against the unchanged viewport, installed hook and exact resize code. Invocation passes private validated identities and captured dimensions/mode to the anchored operation, then rechecks thread authority. Separate `VerifyDisplay` is intended after the outer rendering flush; it checks ownership/window/dimensions/mode, not VSync/MSAA/effects or settings publication.

A new two-window regression proved `CaptureForViewport` previously accepted a same-sized viewport using another HWND. It now requires exact `hDeviceWindow` equality. The regression failed before the fix and passes against the actual HAL hidden-window fixture.

The composition fixture first failed for its absent header. Fresh Win32 build/run passes device-layout mismatch and uninstalled invocation refusal, valid display verification and refusal after a real backbuffer change. Existing capabilities still pass (`FULLSCREEN_MODES_CHECKED=24`). Fresh x64 build/run preserves x86-binding refusal. Startup fixtures now link the same reusable native startup library and all three pass, including connected native invocation.

The successful installed native call and composed D3D checks remain separate fixtures. A successful combined composed refresh/reset test, whole graphics transaction and normal DLL activation remain required. No game process or Steam file was touched.

## Combined installed refresh and real D3D reset

The valid startup host now supports `--display`. It constructs an owned hidden 64x48 window, actual HAL device, typed renderer/viewport storage and main-image owner/thread slots. The fixture DLL constructs the production bindings and `X86ViewportRefresh`, captures both observations, requires readiness, invokes through the already installed bridge, and verifies display afterward. The native surrogate's consumed rebuild branch calls actual `IDirect3DDevice9::Reset` synchronously. No fixture render worker exists; real engine integration still requires its explicit rendering flush.

The first combined build failed for the absent fixture composition export. Fresh Win32 builds and CPU executions pass all three startup variants. Driver-enabled execution of the valid host reports `REFRESH_INVOCATION_PASS`, `COMPOSED_REFRESH_RESET_PASS`, `COMPOSED_REFRESH_READBACK_REFUSAL_PASS`, and `REFRESH_STARTUP_PASS`. Independent host counters require one resize/Reset for the successful operation, correct ECX and all five stack arguments, and D3D_OK. A subsequent deliberate surrogate fault resets to width 96 despite the captured/requested width 64: the actual Reset succeeds, but the production display verification rejects it. This tests readback failure after mutation; it is not the whole transaction's sticky-lock test.

This closes the separate-fixture success-path gap described above. Required work remains: VSync policy publication/readback, full graphics transaction with overlay/cache/effects/PhysX/flush sequencing, factory and owner-pump activation, frontend integration, old-backend retirement and fresh pack validation. The fixture-only descriptor export is not a shipped worker capability. No Batman or system fullscreen state was changed.
