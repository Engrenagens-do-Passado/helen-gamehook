# Migrated menu Apply investigation

User testing confirmed startup videos are skipped and Graphics Options opens,
but changing resolution and selecting Apply makes every value unavailable.

The first installed log omitted operation diagnostics. A diagnostic-only DLL
(`95DA3A629F72F277FB9E8D1F25920E18FF50BE88B60D58088F4FBCA36691B606`)
now records admitted submit arguments, terminal status and retained native/worker
failure causes. Its normal combined fixture passes 55 exchanges and contains the
expected diagnostic records. No setting execution semantics were changed.

On the user's repeat attempt, the installed log contains **no script-menu
operation entry**, while the runtime and all three packs initialize. This points
to failure before native Apply admission, not evidence of a Direct3D reset or
post-mutation integrity lock. Neither latter explanation is established.

The menu used `ExternalInterface.call.apply(...)`, relying on a Function method
on Scaleform's native callable. The patch uses the direct `ExternalInterface.call`
form with the fixed callback name plus all thirty numeric arguments. Request
construction, policy, native authorization and failure handling are unchanged.

Regression evidence: configure the fixture native callable without an `apply`
member. Both the source draft test and the old recovered compiled controller fail
at the indirect invocation; the patched source draft test passes and independently
checks the complete request values. Reads, rows, resolution and screen source
tests also pass. This proves removal of that dependency, not yet the user's
in-game resolution behavior.

Fresh combined frontend build: `output/batman-direct-apply-gfx-a`.
Fresh delta/package build: `output/batman-direct-apply-package-a`.
Do not install either until their verification reports pass and Batman is closed.
Workers, approvals, native recipes, saves and physical game packages need no
changes for this frontend-only experiment. Retain the diagnostic DLL for the
next real Apply result.

## Installed experiment

After the user closed Batman, the verified frontend manifest and delta were
installed. All other 50 candidate payload files were hash-checked unchanged.
Prior files and the diagnostic test log are retained in
`output/batman-before-direct-apply-a`. No game was launched by the agent.

- `files.json`: `E761DCE1C34AD5A4930CF74BE104435B30B2CE79BB1CE1796CA86E0CBDECE905`
- `Frontend.umap.hgdelta`: `C5CAD21933BCD2026D18FD15BFEBE9389B5492118D93F432B261403295B8D4C4`

The recovered compiled-controller test and exact delta reconstruction pass.
Actual Batman Apply behavior is still awaiting the user's repeat test. The
installed state now intentionally differs from the original combined candidate
by these two files and the diagnostic DLL; do not describe the original candidate
report as a complete inventory of this newer installed experiment.

## Windowed shrink validation failure

The direct call now reaches native Apply. The user's repeat resized the viewport
to 1680x1050 while the swap chain retained 1920x1080, with matching HWND and
windowed mode. Native status 7 is the resulting integrity lock, not worker loss.

Offline retail disassembly at VA EA6576..EA65A8 establishes the distinction:
fullscreen compares both dimensions for equality; windowed mode requests rebuild
only when existing renderer dimensions are smaller (JB at EA6591, JAE at EA659A).
The startup bridge preserves the original TEST/JE when no refresh is active.
The September 6 windowed-resolution experiment README independently records
working 1920x1080 -> 1600x900 with a retained 1920x1080 backbuffer. The legacy
session observer also contains the over-strict equality assumption.

Correction: accept covering backbuffer capacity only in windowed mode. Keep
exact fullscreen dimensions, HWND, mode, owner, device health and target viewport
checks. No retry, timer, extra Reset, or failure-lock bypass is introduced.

Real-D3D regression RED: a 48x64 windowed viewport within a 64x64 backbuffer
throws the same presentation disagreement in X86RendererBindingTests. Added
coverage shrinks each axis and both; existing undersized-axis, wrong-HWND and
mode mismatch refusals remain.

GREEN: X86RendererBindingTests passes with real D3D (26 fullscreen modes
enumerated). The rebuilt normal DLL passes twelve settings apply/restore in
`output/normal-windowed-capacity-a/report.json`, with temporary profile cleanup
confirmed. DLL SHA-256:
`73919A62336592C6955B3781E16A3A4ADFA136B230896F1749CF3AFA7DB22039`.
Installed after Batman closed, replacing only HelenGameHook.dll. Source and
installed SHA-256 both match the tested DLL above. Previous DLL is preserved and
hash-verified at `output/batman-before-windowed-capacity-a/HelenGameHook.dll`.
Packs, workers, configuration and saves were not changed. In-game confirmation
of windowed shrinking and continued menu availability remains pending.

## Second Apply rejected before rendering barrier — 2026-09-21

The user confirmed partial success but could not resize a second time. The new
log records the first Apply completing with status 2; three subsequent requests
from 1680x1050 to 1920x1080 are admitted, then fail with status 6 and
`Renderer is busy or its device is absent`. Worker state remains 2. This is a
preflight rejection, not the earlier post-mutation status-7 integrity lock.

Retail disassembly identifies the renderer's offset 0x24 as a retained drawing
viewport: EA0614..EA061C assigns and retains it before the D3D BeginScene call;
EAA178..EAA18E clears and releases it in the matching draw completion path.
Preflight wrongly called full Capture (requiring this field to be zero) before
its existing rendering barrier. The barrier itself independently checks the
native engine-thread binding before calling the approved engine entry point.

Removed only the premature Capture. Preflight now performs the existing barrier
before capturing the required idle renderer, D3D state and complete baseline.
Idle/device checks, proposal validation, staged writes and sticky uncertainty
handling remain unchanged; no polling, retry, extra Reset or new barrier added.

Regression: normal-runtime fixture now queues a drawing-viewport marker before
submissions and clears it only in its native rendering-barrier implementation.
`output/draw-barrier-red/report.json` fails against DLL 73919A... with the exact
status-6 busy/device error. `output/draw-barrier-green/report.json` passes all
24 transactions against the corrected DLL, including resolution apply/restore.
Both runs clean up temporary approvals. This fixture simulates pending drawing;
it uses real D3D and the normal DLL/worker but does not execute Batman rendering.
Its graphics-only resources were freshly built; handler and hash-pinned worker
were copied from the verified installed pack, not claimed as fresh native builds.
Fresh core extraction also passes. Full repository/native isolation suites have
not been re-certified by this targeted regression run.

Installed only the tested DLL after confirming Batman closed. SHA-256:
`291EB948648580BF1433E64A29F3659D4F0236E8175266A53B694933EF0812DC`.
Previous DLL and pre-fix log are preserved at
`output/batman-before-draw-barrier-20260921`; backup and installed DLL hashes were
verified. Packs, profiles, worker, saves and INIs were not changed. Awaiting
in-game repeated resolution changes with this new build.
