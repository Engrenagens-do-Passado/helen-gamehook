# Captured Session INI Baseline

> Execute inline on main, tests first. No installation or commit.

**Goal:** Let a native operation capture its session file state before worker evaluation and reject stale or cross-owner publication afterward.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, asynchronous native preconditions and resource ownership.

**Architecture:** `SessionIniSnapshot` is immutable, issued only by a `SessionIniOverlay`, and retains the owner plus original/session bytes. `Capture()` reads a valid route before evaluation; `Stage(edits,snapshot)` verifies owner and both captured files before staging, then retains the existing compare-and-publish/readback protections. Existing synchronous Stage captures immediately and delegates. Snapshots must not outlive their owner. Raw bytes are native-only; workers receive only separately approved parsed values.

## Work

Create `include/HelenHook/SessionIniSnapshot.h`. Add `SessionIniOverlay::Capture() const -> SessionIniSnapshot` and `Stage(span<const IniValueEdit>,const SessionIniSnapshot&) const`. Add a fixed 16 MiB per-file capture/read bound to avoid unbounded native allocation while awaiting an untrusted worker. Preserve normal retail INI behavior; oversized files fail explicitly.

- [x] Extend real-file neutral tests: unchanged captured state publishes; a second native update makes the old snapshot fail without overwriting it; a different publisher cannot use the snapshot even for the same route; an external original-file change makes publication fail; failed checks leave no staging artifacts.
- [x] Observe absent capture API, implement private snapshot issuance and pre-staging owner/baseline validation. Preserve existing synchronous entry points and all post-staging guards.
- [x] Exercise exact byte bound and overflow refusal against real files, not missing keys. Run neutral Ini and existing Overlay regressions, then native runtime regressions.

This does not grant script filesystem authority or provide full live INI integration. The next target must hold its snapshot across Begin/Apply, admit only declared numeric edits, consume results once, and cancel through the supervisor before invoking this overload.

## Evidence

Missing API red: `output/session-ini-db72f104b7ef47c28466f8ea6c6f704a`. Oversize red: `output/session-ini-e95efac576684661b7ac8c12e7a950f2`. Final neutral green: `output/session-ini-0fcf412a54924d9189fb9feb31ab623f`. Existing overlay green: `output/session-overlay-d70bf4ffca4843f6811919257ad6f516`. Full `bin/Win32/Release/tests/HelenRuntimeTests.exe` rerun returned exit zero and PASS, including partial/recovered/failed-save sync, generated protocol, and file-routing child tests. No installation or commit.
