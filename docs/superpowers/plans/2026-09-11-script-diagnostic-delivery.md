# Script diagnostic delivery implementation plan

> **For agentic workers:** Execute inline with superpowers:executing-plans and test-driven-development. Preserve the user-requested main checkout and leave Batman installed files unchanged.

**Goal:** Demonstrate a TypeScript handler's actual failure reaching the trusted supervisor from the console-less LPAC worker.

**Architecture:** Extend only the source-mode fixture session with one terminal completion header and an optional fixed-size diagnostic payload. Preserve the authenticated pipe, the existing snapshot capability, and independent process-exit/cleanup checks. Treat worker text only as bounded untrusted data, escaping it inside a host-generated JSON record.

**Tech stack:** Existing C++20, pinned QuickJS-NG, TypeScript fixture compiler, PowerShell test runners.

**Spec:** `docs/script-diagnostic-capture.md` (remaining delivery contract), within `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md`.

## Global constraints

- No inherited console handles, filesystem grants, additional game authority, retries or worker restart.
- Keep ordinary native proof sessions and their snapshot codec unchanged.
- Keep per-I/O bounded cancellation/ownership and the outer process deadline. A terminal diagnostic send has its own fixed transport budget, but closes capability access first; it never renews an expired capability deadline.
- Worker-reported success is not authoritative: require the observed snapshot exchange, an empty success report, and independent zero process exit. Failure before the snapshot must be reportable.
- Header is 40 bytes: ASCII `HHDC`, version byte 1, reserved bytes 5..7 zero, session bytes 8..23, payload byte length as little-endian uint32 at 24..27, reserved bytes 28..39 zero. Zero length means success; failure length is 1..3500. Failure payload is exactly 4096 bytes, printable ASCII text followed by zero padding. No arbitrary JSON is parsed by the native supervisor.
- Supervisor logs the payload as an escaped string under fixed host-owned `kind`/`trust` fields. Newlines, non-ASCII bytes and nonzero padding are protocol errors, not diagnostic strings.

## Task 1: Terminal framing

Files: new `tools/HelenSandboxProof/ScriptCompletionCodec.h/.cpp`; new `tools/HelenScriptEngineEvaluation/ScriptCompletionTests.cpp`; engine `CMakeLists.txt` and supervisor projects.

Interfaces: `Header(session, length)` returns `array<byte,40>`; `IsHeader(bytes)` classifies exact-size magic only; `ReadHeader(bytes,session)` validates all fields and returns payload length; `Payload(text)` returns `array<byte,4096>`; `ReadPayload(bytes,length)` returns validated ASCII text; `LogRecord(text)` wraps and escapes text as untrusted worker data.

- [x] Write/run a failing actual codec test, starting with an exact hand-authored expected header prefix and session bytes.
- [x] Implement header/payload validation, bounded encoding and log escaping.
- [x] Mutate header magic/version/reserved/session/length fields, test all truncated header/payload lengths, oversize payloads, control bytes, nonzero padding and maximum length. Verify log output with a separate JSON parser.

## Task 2: Source-session lifecycle

Files: `LocalCapabilityPipe.h/.cpp`, `ScriptCapabilityClient.h/.cpp`, `EngineEvaluation.cpp`, `RestrictedEvaluation.cpp`, `Test-EngineEvaluation.ps1`.

- [x] Add a failing restricted diagnostic scenario through supplied source and assert the supervisor's structured stderr record and nonzero script exit (`delivery-init-red-a`, then `delivery-init-green-a`).
- [x] Change source serving to return a failure string encoded by the terminal protocol, empty only for declared success; ordinary sessions remain unchanged. Source sessions accept a terminal frame first or after exactly one snapshot. Reject snapshot repeats and success without the observed read.
- [x] Add `ScriptCapabilityClient::Complete(string_view diagnostic)` with one-shot terminal state set before I/O; prohibit further reads. Empty string means validated fixture success, not missing diagnostic data.
- [x] Evaluate supplied source, validate the exact numeric fixture result, and send completion before raising the existing fixture failure. Script exceptions use captured diagnostics; wrong return values use a fixed host-created failure record.
- [x] Supervisor wraps terminal text as untrusted JSON data and separately checks nonzero versus zero worker exit. Source rejection, death and transport timeout remain explicit native failures; do not manufacture a worker diagnostic.
- [x] Verify failure before/after read, ready callback failure, wrong return value, valid pack, malformed source and cleanup. Check hostile diagnostic text cannot forge another host record.

## Task 3: Reproducible visible demo and regression

Files: new `tools/HelenScriptAuthoringProof/Show-Diagnostics.ps1`, documentation/status updates.

- [x] Provide one command that builds generated TypeScript fixtures, runs a successful handler and deliberately failing handlers under LPAC, and prints the observed phase/message/source stack from the supervisor's untrusted record.
- [x] Keep all generated files under a new repository `output` directory and reuse verified native artifacts between demo cases; do not rebuild them because script source changed.
- [x] Run codec, capture, engine, ready/source, native protocol and LPAC regressions; retain known Winsock Blocked separately. Verify receipts/cleanup and document exact scope for the implementation commit.

Completion evidence must include the observed supervisor error record from LPAC, not merely unit tests of the capture class. Production publisher approval, game binding authorization and source maps remain outside this diagnostic demo.

## Execution evidence

The six-case visible demo passed under x64 and Win32 supervisors in `output/delivery-demo-a` and `output/delivery-demo-win32-a`. The expected TypeScript exceptions reached supervisor stderr with `handler.js` locations and independent exit 1. Native hashes stayed identical across all six script packs within each demo. `Test-TerminalRefusals.ps1` separately verified host rejection of success without a snapshot and timeout of a worker that never reports, with no fabricated worker diagnostic.

`delivery-unit-final-a`, `delivery-engine-final-a`, `delivery-invalid-final-a`, `delivery-legacy-final-a` and `delivery-authoring-final-a` contain passing focused evidence. `delivery-native-final-a/summary.json` preserves aggregate Blocked for WSAStartup 10107; all other implemented native cases pass. See `docs/script-diagnostic-capture.md` for scope and reproduction. This work does not assert full sandbox certification or completion of the Batman TypeScript migration.
