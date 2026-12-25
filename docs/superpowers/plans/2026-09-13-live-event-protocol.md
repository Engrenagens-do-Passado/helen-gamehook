# Live Event Protocol Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans. Execute inline on main; preserve all existing startup behavior.

**Goal:** Encode bounded live events and admit only matching proposals under host-owned numeric contracts.

**Architecture:** A canonical fixed-size codec is independent of interpreter and transport. Immutable contracts validate numbers. An owner-thread session permits one outstanding request and consumes replies once, failing terminally on protocol/contract violations.

**Tech Stack:** C++20, CMake, Windows console tests; no new dependencies.

**Spec:** `docs/superpowers/specs/2026-09-13-live-event-protocol-design.md`.

## Global Constraints

- Exactly 552 bytes per numeric frame; at most 64 finite double values.
- No arbitrary native addresses, file paths or authorities in protocol requests.
- Contracts are immutable host-owned data, never supplied by scripts.
- One in-flight operation; no sequence wraparound or mutation retry.
- Work inline on main; no installed-game writes.

## Files and interfaces

Create under `tools/HelenScriptRuntime/`:

- `LiveEventCodec.h/.cpp`: `Encode(const std::array<std::byte,16>& session, std::uint64_t sequence, std::uint32_t eventId, std::span<const double> values, bool result) -> std::array<std::byte,552>`; `Decode(std::span<const std::byte> wire, const std::array<std::byte,16>& session, std::uint64_t sequence, std::uint32_t eventId, bool result) -> std::vector<double>`.
- `LiveNumberConstraint.h/.cpp`: constructor `(double minimum,double maximum,bool integerOnly)`; `Validate(double value) const` throws on invalid values.
- `LiveEventContract.h/.cpp`: constructor `(std::uint32_t id, std::vector<LiveNumberConstraint> inputs, std::vector<LiveNumberConstraint> outputs)`; `Id() const noexcept -> std::uint32_t`; `ValidateInputs(std::span<const double>) const`; `ValidateOutputs(std::span<const double>) const`.
- `LiveEventSession.h/.cpp`: constructor `(std::array<std::byte,16> session,std::vector<LiveEventContract> contracts)`; `Begin(std::uint32_t id,std::span<const double> values) -> std::array<std::byte,552>`; `Complete(std::span<const std::byte> wire) -> std::vector<double>`; `Close()`. Deleted copy/move keeps ownership unambiguous.
- `LiveEventProtocolTests.cpp`: actual codec and admission tests, console-only diagnostics.

Modify `tools/HelenScriptEngineEvaluation/CMakeLists.txt` with standalone library `HelenLiveEventProtocol` and test target `HelenLiveEventProtocolTests`, C++20 `/W4 /WX`.

## Task 1: Canonical frames

- [x] Write literal fixture with session first byte 7, sequence 1, event 9, count 1, double 1.5 encoded with bytes 46=0xf8 and 47=0x3f. Require decode output `{1.5}` and exact encode equality.
- [x] Add malformed-header/padding/identity, count/length, nonfinite and boundary tests.
- [x] Build and observe missing implementation failure.
- [x] Implement field serialization with checked size/count and canonical re-encoding comparison. No reinterpret-cast struct deserialization.
- [x] Build and run codec tests.

## Task 2: Host contracts and consumed lifecycle

- [x] Add tests before implementation: input integer range 0..5, output scale range 1..8; begin event 9 then complete value 4; repeat with sequence 2. Reject wrong-session/sequence/event, second completion, overlapping Begin, out-of-range/fractional inputs, wrong output arity, and close with pending work.
- [x] Observe missing contract/session implementation failure.
- [x] Implement validated immutable contracts, required owner thread and a ready/Pending/Closed lifecycle. Validate the full input before encoding; set closed on owner-thread exception. Copy output only after all output constraints pass.
- [x] Add malformed contract, nonfinite/integer-only bounds, foreign-thread, unknown-event and stale previous-reply tests; run actual production types.
- [x] Build/run protocol, live interpreter and startup codec regressions; record evidence and outstanding transport/game integration gates.

Build with the existing VS CMake executable: `--build output/script-source-green-a/build --config Release --target HelenLiveEventProtocolTests`; normalize PATH/Path as in previous component plans. Run `output/script-source-green-a/build/Release/HelenLiveEventProtocolTests.exe`.

## Execution evidence and remaining work

2026-09-13: both test-first stages failed at their missing production header, then passed after implementation. Final `/W4 /WX` builds and executions of `HelenLiveEventProtocolTests`, `HelenScalarSessionCodecTests` and `HelenLiveScriptEngineTests` all returned Pass. The interpreter run included the compiled Batman policy bundle at `output/batman-policy-7d44e232206e40c4b60e1512e2d95244/Policies.js`.

Additional coverage: maximum 32 host contracts and 64-value wire vectors, oversized input/output contracts, a second event with a two-value mixed numeric contract, zero-argument events, signed zero and finite double/uint32/uint64 wire boundaries. Host sequence wraparound is explicitly refused before increment; tests cover the codec's maximum sequence representation, not 2^64 session iterations.

Next required transport implementation must retain the existing LPAC/token/job/image/peer checks; support bounded source delivery up to the interpreter's 64 KiB limit without weakening the existing 4096-byte PipeIo operation cap; distinguish initialization, numeric events and close/failure messages; use event-driven worker idle waits with lifetime cancellation rather than an idle timeout or polling; keep all waits off game callbacks; and verify repeated actual worker exchanges plus failure teardown. Current code admits proposals only and is not yet connected to a worker pipe or native mutation authority. Full pack migration remains active.
