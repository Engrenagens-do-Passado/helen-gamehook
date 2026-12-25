# Live INI Target Implementation Plan

> Execute using executing-plans, inline on main as requested. No installation or commit.

**Goal:** Connect bounded numeric worker proposals to the captured session-only publisher.

**Architecture:** A host-created `LiveIniTarget` implements `LiveProposalTarget`. It holds one immutable native request and `SessionIniSnapshot` across Begin/Apply. Host-owned `IniNumericBinding` entries specify section, key, signed integer range and Boolean/integer formatting. Workers never supply these names or a path.

**Tech Stack:** C++20, Windows profile APIs, existing LPAC live supervisor.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

## Contract

Request element zero is the requested field mask. Result is `[changedMask, value0, ..., valueN-1]`, N between 1 and 31. The mask must be an integral subset of the host AllowedMask and the pending request mask. Unselected result elements must be zero; selected elements must satisfy the binding's integer range. Only selected existing keys are staged, so a missing unrelated setting cannot poison an otherwise valid update. Empty changed masks are valid no-ops with baseline verification. Apply consumes pending authority before validation, including failures; Cancel discards it without writing. Required owner dependencies outlive the joined supervisor. No engine calls occur on this thread.

## Tasks

- [x] Add `tools/HelenScriptRuntime/LiveIniTargetTests.cpp` using actual routed temporary INIs. A request `{1}` and result `{1,1,0}` must change `Enabled=False` to `True`, preserving missing unselected `Quality` and original bytes. Reject mask expansion, fractions, nonfinite values, selected out-of-range values, nonzero unselected values, wrong identity, duplicate Apply, Cancel and stale captured files. Each rejection asserts exact unchanged files.
- [x] Observe missing target API at compile time, then create `IniNumericBinding.h/.cpp`, `IniNumberFormat.h`, `LiveIniOperation.h`, `LiveIniTarget.h/.cpp`. Constructor validates 1..31 distinct case-insensitive targets and nonzero bounded AllowedMask. Begin captures before evaluation; Apply checks native identity and complete numeric batch before calling `Stage(edits, snapshot)`.
- [x] Add a CMake `HelenLiveIniTarget` library with the generic file-routing/publication sources (no Batman adapters), and its real-file executable. Build and run x64 and Win32 tests.
- [x] Exercise target through the actual LPAC `LiveWorkerSupervisor` in integration tests: changed session copy, byte-identical original, canceled operation, and stale capture refusal. Preserve scalar regressions and verify temporary profile/ACL cleanup.

This is not pack loading, persistent subtitle writing, or graphics engine application. Those migration gates remain separate and required.

## Evidence

- Test-first build failed with missing `LiveIniTarget.h` after normalizing the process PATH/Path collision. Production implementation then built under `/W4 /WX` and `LIVE_INI_TARGET_PASS` on both x64 and Win32. Expanded descriptor, signed-boundary, overlapping Begin and changed-original cases also pass.
- Real x64 LPAC cases: `output/live-ini-Ini-cd717aad07cb468b976ba014fa76599f`, `output/live-ini-IniCancel-7f5703c99069499fad833146c08faae1`, `output/live-ini-IniStale-6629d32c1974444aa57417a8595c1ee7`. Subtitle slot regression: `output/live-ini-Slot-ab587056069e4b04bff24e2cf35a4642`. All report Pass, cleanup true.
- Real Win32 host/x64 worker: `output/live-ini-crossbit-Ini-a`, `output/live-ini-crossbit-IniCancel-a`, `output/live-ini-crossbit-IniStale-a`. All report Pass, cleanup true. Worker SHA-256 `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`; Win32 supervisor `2BDFE06D9B2C3F96607BF905E4B6CCEA3498D581692BCA4390FA1942D43E9530`.
- Pending operation uses exclusive native ownership: Apply transfers it without allocating/copying the captured strings, then rejection or success destroys it. The supervisor remains terminal on application failure; no mutation retry is introduced.
- No installed game files or committed history changed. No claim of full pack migration parity.
