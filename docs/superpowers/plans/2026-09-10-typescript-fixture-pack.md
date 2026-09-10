# TypeScript fixture-pack implementation plan

> **For agentic workers:** Continue inline with superpowers:executing-plans on main. No game installation or routine handoff pause.

**Goal:** Compile a typed, read-only fixture pack and run its emitted JavaScript inside the existing LPAC worker without rebuilding native binaries for script edits.

**Architecture:** A development-only TypeScript compiler emits one script and a strict hash-bearing proof manifest. A trusted runner validates that manifest and source, then supplies bounded Base64 source to the engine-free supervisor; the supervisor validates/encodes it and delivers the existing source envelope. The worker receives neither a filesystem path nor additional native authority.

**Tech stack:** TypeScript 6.0.3, development Node.js, existing C++20 source-delivery proof and QuickJS-NG pin.

**Spec:** `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md`, first authoring proof. This is not the complete SDK, event lifecycle, discovery CLI, or Batman migration.

**Execution status:** The typed compiler, strict manifest/source validation, bounded supplied-source mode, tamper-before-launch test, and script-only change with unchanged native binary hashes have passed. Evidence is in `docs/superpowers/reviews/2026-09-10-typescript-fixture-pack.md`; the checklist below is the original execution recipe.

## Constraints

- Node and TypeScript are development tools only, never game/worker runtime dependencies.
- Pin the compiler and lockfile, disable npm lifecycle scripts, and ignore local node_modules.
- Exactly one UTF-8 `handler.js`, at most 4088 bytes, no NUL; no filesystem module loader or native bytecode.
- Manifest schema 1, API `helen.proof.v1`, fixed entry `handler.js`, SHA-256 source digest, compiler `typescript@6.0.3`, and exactly `fixture.readSnapshot` capability. Reject extra/missing/incorrect fields or any digest mismatch before launching.
- Types expose only `helen.readSnapshot(): number`; no DOM or Node ambient declarations. Type checking is author feedback, not the security boundary.
- Native source-input parsing must happen before creating a profile or launching a worker. Existing built-in and malformed-source fixtures remain available.
- Runtime authority remains one authenticated read-only fixture request. No real process-memory binding or mutation.

## Task 1: Typed build proof

Files under `tools/HelenScriptAuthoringProof`: package.json/lockfile, local .gitignore, tsconfig.json, helen-proof.d.ts, handler.ts, Build-FixturePack.ps1, negative type fixture and tests.

```typescript
const snapshot: number = helen.readSnapshot();
if (snapshot !== 42) { throw new Error('Unexpected fixture snapshot'); }
snapshot;
```

- [ ] Run the valid fixture before declarations exist and observe missing-API type failure.
- [ ] Add narrow declarations and build with strict checking, ES2022-only libraries, no ambient types, and noEmitOnError.
- [ ] Emit the fixed manifest with the actual generated source digest; never execute emitted source in Node.
- [ ] Verify valid compilation, invalid host arguments/unknown ambient APIs, no output on type failure, and digest consistency.

## Task 2: Bounded supplied-source input

Files: add evaluation-owned `SuppliedScriptSource.h/.cpp` and native tests; extend RestrictedEvaluation.cpp and build projects.

- [ ] Test valid Base64 round trip and reject empty, oversized, invalid alphabet/padding, malformed UTF-8, and NUL inputs before launch.
- [ ] Accept only `--source-base64 <canonical-base64>` as the new explicit proof CLI mode. Native input returns a validated source envelope; no native file loader is introduced.
- [ ] Preserve existing no-argument and `--invalid-source` fixture modes; reject mixed/extra arguments.

## Task 3: Verified pack execution with unchanged native artifacts

Files: add trusted manifest validation/execution runner and tests under the authoring proof.

- [ ] Reject tampered source, unknown capability/API, entry traversal, malformed manifests, and source over budget before starting a process.
- [ ] Run the valid emitted script using fresh copied native artifacts with existing fixture recovery. Verify hashes, image ACL restoration, worker/profile cleanup, and expected result.
- [ ] Change/recompile the TypeScript fixture, run again, and verify native binary hashes did not change.
- [ ] Record scope/evidence and commit; leave production script approval, imports, async/event API, discovery, and game migration explicit as later work.
