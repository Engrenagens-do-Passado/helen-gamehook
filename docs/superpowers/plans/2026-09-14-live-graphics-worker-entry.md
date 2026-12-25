# Live graphics worker entry implementation plan

> Execute inline on main using executing-plans and TDD, under the approved Batman migration spec. No installation or commit.

**Goal:** Compile the real graphics worker entry that converts validated baseline/draft values into a bounded native proposal using the existing TypeScript graphics policy.

**Architecture:** Event 31 accepts exactly 29 numbers: native supported-field mask, fourteen normalized baseline values, fourteen normalized draft values. It returns exactly 16 numbers: changed-field mask followed by fourteen encoded draft values and derived DetailMode. Bits 0..13 describe direct fields; bit 14 describes DetailMode and is set only when its derived value changes. The proposal is data, never an acknowledgement that anything was applied. No new script API or OS access is introduced.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

## Implementation and verification

- [x] Add `scripts/live-graphics/Test-Handler.js` that executes the compiled registration in an isolated Node test context. Hand-derived cases cover no-op, each field encoding, effect-derived DetailMode, unsupported changes, malformed masks/arity/values, foreign event IDs, immutable inputs and independent outputs. Demonstrate failure against the subtitle-only entry.
- [x] Add `GraphicsEvents.ts` using `GraphicsPolicy.Plan`, `Encode` and `DetailMode`, plus `handler.ts` registering its exact callback. Reject every event except 31 and every input count except 29 before producing output. Build the mask from validated edits and compare derived baseline/draft DetailMode for bit 14.
- [x] Compile with the same strict ES2022/no-DOM/no-Node TypeScript setup as subtitles and execute the test against the actual emitted bundle. Rerun existing policy tests to guard encodings/presets.

Verified `output/batman-live-graphics-handler-a/handler.js` with `BATMAN_LIVE_GRAPHICS_HANDLER_PASS`; the existing policy suite also passed. The preceding subtitle-only entry rejected event 31, establishing the missing handler path. No runtime target or installed profile consumes this proposal yet.

## Integration constraints and remaining work

`LiveWorkerSupervisor::Run` currently invokes native targets on its supervisor thread. `SessionGraphicsNative::Preflight/Apply/Verify` require the game thread (including engine flush, cache reload, stock Apply(save=false) and display reset). Do not connect this proposal directly to the existing supervisor-side session-INI target and call that live application. A generic game-thread handoff, independently approved field/recipe declarations, full preflight/readback and uncertainty locking are required before graphics installation. Capture initialization on the owning thread before worker startup; never queue a game-thread request while startup blocks that same thread waiting for worker readiness.

Native execution must validate the whole proposal, baseline, supported transition set and lifetime before mutation. Session-only INI ownership, a single verified display refresh, unrelated-payload preservation and experimental PhysX semantics stay mandatory. Stereo remains unsupported even if its bit appears in the supplied mask. Core Batman code removal, frontend wiring and all-pack resource composition are not completed by this worker entry.
