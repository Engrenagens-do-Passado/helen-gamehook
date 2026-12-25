# Shared numeric menu entry implementation plan

> Use executing-plans inline on main. No install or commit.

**Goal:** Connect the verified record dispatcher to a generic x86 game callback ABI and preserve stock forwarding.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

Build immutable callback-name ownership while constructing LiveScriptRuntime, before starting any worker. Reject duplicate names across profiles. Retain the merged validated layout. Expose `HelenMenuDispatch` with the existing x86 fastcall diversion ABI; the original handler's thiscall method index and movie result displacement come only from pack data. Unowned names forward with all original arguments, even when their record shape does not match an owned callback. Owned calls use bounded spans and PreparedLivePack validation, preserve invalid result storage and report exceptions in native logs. No worker-selected pointers, default offsets or legacy Batman fallback.

- [x] Extend the real DLL fixture to require the export, read the initialized scalar through it, forward stock calls through a real C++ vtable fixture, and submit all six persistent subtitle values through the export. Observe missing-export failure against current DLL.
- [x] Expose immutable menu approval from PreparedLivePack; construct exact-name ownership in LiveScriptRuntime before activation; add generic export implementation with no game constants.
- [x] Run actual DLL fixture and persistent-only variant, including stock forwarding, wrong-thread refusal and managed-result preservation. Separately test duplicate callback claims before worker start.
- [x] Rebuild native suite, record provenance/cleanup and remaining shared hook-installation/UI lifecycle gates.

Publication invariant: the export is usable only after successful live runtime publication with an interface descriptor; installing its hook without that admission is invalid configuration, not a reason to guess a stock handler. The DLL fixture calls the real export after entry bootstrap. Actual inline hook recipe ownership across subtitle/graphics remains required before building a Batman candidate.

## Verification checkpoint

The real DLL fixture first failed for the missing export (`output/dll-menu-entry-red-a/stderr.txt`). The implemented export passes single-owner and persistent-only runs, exercises the correct original C++ vtable slot with all original arguments unchanged, reads initialized native state and sends all six font states through the actual restricted worker. Invalid managed results and wrong-thread owned calls leave storage unchanged and emit explicit native rejection logs; unowned count 1000 is forwarded without applying numeric argument limits.

Multi-pack negative testing initially selected only one pack because the fixture omitted `config/packs.json`; no runtime fallback was added. With both packs explicitly selected, `output/dll-menu-entry-duplicate-final-a/report.json` passes and its log rejects `Helen_ReadScale` ownership before worker startup. A positive two-owner fixture, `output/dll-menu-entry-separate-a/report.json`, dispatches two distinct callbacks to two actual sessions: the second slot changes from 1 to 6 while the first remains 4. `output/dll-menu-entry-persistent-final-a/report.json` verifies standalone persistence without a fabricated session route. All reports show cleanup true.

Verified native DLL SHA-256: `1414617819EC5579BC9EE3B1AA2508B6412615CF0F47FD5876E43CD96CC3DFF5`. Final real host SHA-256: `5EF1E7BC02368CD7A4E07A1FDB4E19E506D310C2E2854598F303A3EEC3312CD3`. Worker SHA-256 remains `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`. Full Win32 native regression suite passes, including the file-hook child; `git diff --check` passes.

Remaining: enforce shared inline hook installation/ownership and refuse hooks lacking required publication, bind UI status and context cancellation, generate Batman frontend assets and all packs, extract graphics execution/Direct3D mechanisms and remove legacy Batman core ownership. The fixture calls the real export directly; it does not yet prove Batman's patched call site or a shared inline recipe. No installed Batman change or commit.
