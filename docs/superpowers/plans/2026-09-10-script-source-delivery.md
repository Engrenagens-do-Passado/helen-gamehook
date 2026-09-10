# Bounded script-source delivery implementation plan

> **For agentic workers:** Use superpowers:executing-plans inline on main, continuing the user's approved restricted TypeScript-worker implementation without routine handoff questions.

**Goal:** Move the proof script from a worker-compiled literal to a bounded source message supplied by the authenticated supervisor, without granting the worker filesystem access.

**Architecture:** Preserve the native proof's existing session and read-only command protocol. Add an explicit source-delivery mode: after authenticating the worker, the supervisor sends one fixed-size, versioned UTF-8 source envelope; the worker validates it before evaluation. This is a proof format, not the final pack manifest or SDK ABI.

**Tech stack:** Existing C++20 LPAC proof, QuickJS-NG pin from `5581287`, fixed 4096-byte transport buffer.

**Spec:** `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md`, Step 1 / pack lifecycle and trust.

## Constraints

- Keep the working Batman installation and shipping build untouched.
- No script-provided filenames, imports, bytecode, pointers, native recipes, or filesystem grants.
- Source delivery is supervisor-to-worker only, after existing peer verification. Worker source cannot change its native request capability.
- The first delivery fixture uses a supervisor-owned literal. Reading an external pack and validating its manifest/hash is a later bounded task; do not quietly accept arbitrary local files here.
- Source envelope: exactly 4096 bytes, ASCII magic `HHJS`, little-endian version 1 at bytes 4–5, source byte count at 6–7, source at byte 8, zero padding afterward. Source length is 1–4088 bytes, valid UTF-8 without NUL. Reject wrong size, magic, version, length, encoding, and nonzero padding before engine entry.
- Existing no-source bridge fixtures retain their original wire sequence and semantics.
- Source-capable clients self-check their LPAC token before opening a pipe, so direct ordinary-process invocation cannot accept delivered scripts. The supervisor still performs the authoritative expected-container/job checks before resume.

## Task 1: Source envelope with pure validation tests

Files: create `tools/HelenScriptEngineEvaluation/ScriptSourceEnvelope.h`, `ScriptSourceEnvelope.cpp`, `SourceEnvelopeTests.cpp`; update evaluation CMake.

Interfaces:

```cpp
static std::array<std::byte, 4096> ScriptSourceEnvelope::Encode(std::string_view source);
static std::string ScriptSourceEnvelope::Decode(std::span<const std::byte> wire);
```

- [x] Write a separate native test executable covering exact round trip, UTF-8 round trip, max length, empty/oversized source, all truncated lengths, extra byte, every magic/version byte mutation, zero/oversized length, nonzero padding, embedded NUL, and malformed UTF-8.
- [x] Compile/run before the codec implementation and confirm the missing codec fails.
- [x] Implement explicit little-endian fields, strict size/UTF-8 checks, and zero padding. Do not deserialize native structs or perform unbounded scans.
- [x] Run the entire codec suite through the no-dialog console wrapper and retain its result separately from sandbox acceptance.

## Task 2: Explicit source handshake and reusable client session

Files: extend native proof `LocalCapabilityPipe.h/.cpp` with a separate `ServeSource` entry sharing its peer/session logic; add an evaluation-owned client session class that owns its endpoint and session identity. Keep existing `WorkerBridgeClient` unchanged for regression coverage.

- [x] Test the source mode fails before source delivery exists.
- [x] Require exactly one envelope, authenticated peer, and one `ReadSnapshot` operation. Keep the source buffer private to the supervisor and the capability endpoint private to the worker runtime.
- [x] Replace the restricted fixture's worker-compiled coordination script with decoded supervisor source. Preserve fixed engine stress fixtures independently.
- [x] Verify source round trip, source rejection before evaluation, successful read-only script, native bridge regressions, hash/ACL integrity, and cleanup.
- [x] Add an ordinary-process rejection regression for the source client's self-isolation gate; observe failure without the guard and Pass with it.
- [x] Repeat the complete source/evaluation path using the engine-free Win32 supervisor and x64 worker.

## Task 3: Evidence and checkpoint

- [x] Record actual tests and remaining pack-manifest/TypeScript-toolchain work.
- [ ] Commit only scoped proof/evaluation changes after verification; do not install or enable scripted packs in Batman.
