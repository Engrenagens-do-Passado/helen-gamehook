# Batman Pack Policy Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Work inline on main as requested; no subagent or independent-review dispatch.

**Goal:** Extract independently testable Batman subtitle and graphics policies into TypeScript as the first stage of the full pack migration.

**Architecture:** Pure pack-owned policies describe validated values and edits; they have no file, engine or bridge access. A standalone ES2022 bundle is tested with Node's built-in test runner. Existing installed/runtime behavior is unchanged until live bridge integration passes its own gates.

**Tech Stack:** TypeScript compiler already installed in `tools/HelenScriptAuthoringProof/node_modules/typescript`, ES2022, Node built-in assertions/test runner, PowerShell.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, stage 1.

## Global Constraints

- Work inline on main; do not modify the installed game during development.
- Stereo stays unsupported.
- Graphics writes stay in the session overlay, readable by Batman but writable only by HelenHook.
- No new shipped JS host API in this stage.
- One class per file, substantive Doxygen comments, no silent invalid-value defaults.

## Files and interfaces

- Create `games/HelenBatmanAA/scripts/policies/SubtitlePolicy.ts`: namespace `BatmanPolicy`, class `SubtitlePolicy`, static `Scale(state:number):number`, `FontSize(state:number):number`, `State(fontSize:number):number`.
- Create `games/HelenBatmanAA/scripts/policies/GraphicsPolicy.ts`: class `GraphicsPolicy`, static `Encode(field:number,value:number):number`, `Decode(field:number,value:number):number`, `Preset(draft:readonly number[],level:number):readonly number[]`, `DetailLevel(draft:readonly number[]):number`, `DetailMode(draft:readonly number[]):number`, `Plan(baseline:readonly number[],draft:readonly number[],supportedMask:number):readonly GraphicsEdit[]`.
- Create `games/HelenBatmanAA/scripts/policies/GraphicsEdit.ts`: immutable interface with numeric `Field`, string `Section`, string `Key`, numeric `Value`.
- Create `games/HelenBatmanAA/scripts/policies/tsconfig.json`: strict, ES2022-only, no ambient packages, ES2022 with legacy module detection, namespace bundle, explicit files.
- Create `games/HelenBatmanAA/scripts/policies/PolicyTests.cjs`: VM-load actual compiled bundle, Node assertions on observable behavior; no production mocks.
- Create `games/HelenBatmanAA/scripts/policies/Test-Policies.ps1`: compile to a fresh workspace output directory, run tests against that exact path, propagate nonzero exits.
- Create `games/HelenBatmanAA/scripts/policies/README.md`: ownership, command, migration status and runtime limitations.

## Task 1: Subtitle state mapping

- [x] Write runner and test harness; missing compiled policy produces an explicit assertion failure.
- [x] Add literal tests: states `[0,1,2,3,4,5]` -> scales `[1,1.5,2,4,6,8]`, font sizes `[5,6,7,8,9,10]`, inverse values. Reject `-1,6,0.5,NaN,Infinity` states.
- [x] Run `node games/HelenBatmanAA/scripts/policies/PolicyTests.cjs output/batman-policy-red/Policies.js`; observe missing compiled SubtitlePolicy assertions.
- [x] Implement three static methods with explicit integer range checks and immutable scale table; strict tsconfig and runner.
- [x] Run `powershell -NoProfile -ExecutionPolicy Bypass -File games/HelenBatmanAA/scripts/policies/Test-Policies.ps1`; all subtitle tests pass.

## Task 2: Graphics encodings and presets

- [x] Add tests before implementation, including `Encode(2,5) === 16`, `Decode(2,16) === 5`, `Encode(8,1) === 0`, `Decode(8,0) === 1`, dimension overflow rejection, PhysX bounds and invalid fields. Test all normal encodings exhaustively against literal arrays.
- [x] Run runner; observe missing GraphicsPolicy failure while subtitle tests stay green.
- [x] Implement independent strict validation, encode/decode, preset copying and derived detail values. Do not use obsolete legacy MSAA aliases 4/6; current direct ABI rejects them.
- [x] Add literal Low/Medium/High/Very High effect fixtures; verify presets preserve display/VSync/MSAA/PhysX/Stereo fields and dimensions. Test custom AO -> DetailMode 2 and custom bloom-only -> DetailMode 1.
- [x] Run runner; all mapping/preset tests pass.

## Task 3: Changed-field plans

- [x] Add tests for empty unchanged plan, all non-Stereo field edits with exact section/key/encoded values, unsupported field mask rejection, missing draft fields and invalid masks. Verify Stereo rejected even with its bit set. Verify frozen output and unchanged inputs.
- [x] Run runner; observe missing Plan failure.
- [x] Implement whole-draft validation before constructing edits; field-order iteration; independently frozen records/array; reject unsupported changes without returning any plan.
- [x] Run runner and `git diff --check`; all tests pass and no whitespace errors.
- [x] Document the native-source parity references and explicitly mark live bridge/pack replacement incomplete. Self-review against stage-1 spec; no completion claim for stages 2–5.

Verification: seven behavior groups pass in fresh bundle `output/batman-policy-583e84c6be634d508bd0298487807116/Policies.js`. The same bundle also passed actual retained QuickJS evaluation with `HelenLiveScriptEngineTests`. No game installation or native Batman backend was changed. The initial compiler rejection of deprecated `outFile`/`module:none` was resolved using ES2022 legacy module detection and explicit generated-file concatenation, without suppressing diagnostics.

## Subsequent required milestones

The migration design tracks live bridge, subtitle integration, graphics extraction and fresh package verification separately. This plan does not authorize removing the working backend, installing policy-only packs, or claiming runtime parity. Do not commit unless requested; leave verified changes visible on main.
