# Menu operation lifetime implementation plan

> Use executing-plans inline on main, per the user's continuing instruction. No installation, commit or independent review.

**Goal:** Let an approved menu observe completion and revoke its context without worker waits or ambiguous completion ownership.

**Architecture:** Extend the existing prepared session and bounded mailbox, not the worker protocol. One menu operation per session can be in flight; ordinary native submissions retain their existing queue capacity outside that exclusive interval. Status reads consume only the menu-owned completion. Closing cancels a generation, not previously completed mutations.

**Tech stack:** C++20, Win32 LPAC worker, existing numeric records and PowerShell fixtures.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, live bridge context lifetime and nonblocking native read requirements.

## Contract

- Existing `read-scalar` and `submit` bindings retain exact name/kind/target fields. New `status` and `cancel` bindings have exactly name/kind, with no invented target. Authority is session-local, installed separately from pack source.
- Numeric status: Idle=0, Pending=1, Applied=2, Cancelled=3, Unavailable=4, Failed=5. Applied means native target application completed, not merely a worker reply. Terminal session failure takes precedence over earlier operation status.
- Submit keeps existing NativeSubmitStatus return codes. It returns Busy if any mailbox work remains or a menu result has not been consumed. Native TrySubmit also returns Busy during a pending menu operation. Invalid inputs remain Invalid. No extra queued replies, allocations or replay cache.
- Status requires zero arguments, the bound producer thread and a valid primitive result. If a menu ticket is pending, it calls existing TakeCompletion once. Ordinary native completions cannot be consumed by status: menu admission requires an empty mailbox and blocks native submissions until completion consumption/cancellation.
- TakeCompletion remains usable by a native caller and records Applied when it consumes the menu ticket. Repeated status reads retain that result until another accepted submit or cancellation.
- Cancel requires zero arguments and a ready session. It advances the existing generation, discards already queued stale results, clears menu ownership and reports Cancelled. A mutation already admitted by the supervisor may finish; there is no rollback promise or retry. Old requests still occupy the existing capacity until the supervisor discards them.
- Status is available before Start and after Stop/failure, returning Unavailable/Failed. Other operations retain readiness checks. Result validation precedes every mutation, including cancellation.

## Tasks

- [ ] Add parser tests accepting targetless status/cancel and rejecting target-bearing variants and missing read/submit targets. Observe unsupported-operation rejection, then implement exact schemas in LiveMenuBinding and LiveMenuProfile/BoundLivePack consumers.
- [ ] Add actual PreparedLivePack fixture assertions for idle, completed status through both native and menu consumption, no native-completion theft, Busy overlap, zero-arity validation, cancellation and stopped status. Observe missing dispatch behavior before implementing.
- [ ] Implement NativeEventMailbox::HasOutstanding with producer ownership, plus PreparedLivePack menu ticket/status tracking, exclusive admission, completion correlation and generation cancellation. Keep existing mailbox capacity and supervisor application path unchanged.
- [ ] Run profile tests and real prepared-worker fixtures on Win32/x64, full native regression and actual shared inline DLL fixture. Record fixture hashes and cleanup. Document status values and cancellation limits in docs/live-native-callbacks.md.

Remaining migration work is actual Batman frontend integration, native graphics extraction and fresh all-pack packaging. This plan does not claim those complete.

## Verified implementation checkpoint

All four tasks above are implemented and verified. Parser red: unsupported operation; runtime red: `output/menu-lifetime-red-a` refused status before readiness. A further mailbox regression caught revoked completion capacity retaining Busy; exclusive admission now discards only stale unread results, preserving current native replies.

Win32/x64 profile and mailbox suites pass (including 1,600 ordered requests and the original 16-operation capacity). Actual LPAC fixtures `output/menu-lifetime-final-win32-a`, `output/menu-lifetime-final-x64-a`, and `output/menu-lifetime-failed-worker-a` pass with cleanup true. Full live-enabled Win32 native suite passes, including file-routing child. `output/menu-lifetime-inline-shared-a` passes through the actual shared inline DLL diversion, with status/cancellation and isolated second-pack state.

Runtime SHA-256 `CCEA6A9B87C045CD0A4AB95D93D3B1454C76D90DB6F968ABBD88EF42CB4E54F4`; host `CBBC7A5C7118733D7AB17579FF502C68309CD2C65E11A912137DBCC879BA3D7C`; worker `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`. No installed game changes or commit.
