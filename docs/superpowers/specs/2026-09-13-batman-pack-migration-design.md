# Batman pack migration

Approved direction: migrate all Batman packs to the isolated TypeScript architecture described in `2026-09-10-typescript-handlers-design.md`. This is a behavioral migration, not a manifest rename. Baseline: `693a0e0` plus the previously verified session-live graphics implementation. Work inline on main; do not modify the installed game during development.

## Ownership and compatibility

- Batman TypeScript owns subtitle state/font-size/scale mappings, graphics encodings, detail presets, changed-field selection, and coordination of authorized operations.
- Batman pack data owns executable fingerprints, GFx layouts, native recipes, addresses, INI section/key declarations and resource bindings.
- Generic native services own bounded IPC, authorization, native snapshot publication, file transactions, thread-affine execution, Direct3D presentation and hook lifetimes. Renaming Batman classes does not constitute extraction.
- Skip-videos remains declarative and retains all five missing paths. Scripts are optional, not mandatory overhead for file-only mods.
- Subtitles retain all six sizes, texture replacement, saved-state loading and live menu changes. Their persistent ConsoleFontSize write is independent of session-only graphics.
- Graphics retain all current controls, supported resolution catalogs, immediate independent reads, label-only Apply row, directional arrows, verified live reset/effects and experimental PhysX. Stereo stays unsupported.
- A partial read must not invalidate unrelated fields. No timer-based discovery, synchronous worker waits from menu/render callbacks, or silent fallback to the old backend.
- Graphics writes stay in the session overlay, readable by Batman but writable only by HelenHook. Persistent user INIs remain unchanged.
- Apply validates baseline and all operations before mutation; publication requires verified readback. Uncertainty after mutation permanently locks further Apply for that runtime lifetime. No automatic mutation retries.

## Staged integration

1. **Pack policy library:** pure, strict TypeScript functions for subtitle mappings, all graphics encodings, detail presets and changed-field plans. Test independently from a game or worker. These functions are not new runtime capabilities and cannot write files/memory.
2. **Live bridge:** versioned bounded events/commands, per-worker session identity and monotonic operation identity, named host-approved capabilities, cancellation/replay/queue limits, nonblocking native-owned read state. Extend the existing LPAC launcher; do not replace it with Node or an unrestricted process. A neutral fixture must exercise the same services.
3. **Subtitle integration:** initialize saved state before exposing dependent hooks; deliver menu changes through a stable binding, publish validated scale and persist through a separately authorized file operation. Preserve the existing startup-only package until parity is verified.
4. **Graphics extraction/integration:** declarative field/layout/recipe bindings, generic native execution and transaction services, TypeScript policy and coordination. Move existing regression coverage with its owning component. Retire old Batman core initialization only after replacement integration coverage passes.
5. **Packaging:** fresh compiler/native outputs and exact payload inventory for each pack and their supported combination. Reject dual backend ownership, stale generated assets, unsupported executables and unsupported capability declarations. Install only after a separate verified candidate handoff.

Each stage gets a bounded implementation plan once its dependencies and actual interfaces are established. Stage 1 is specified below; stages 2–5 remain required and are not implied complete by passing policy tests.

## Policy library contract (stage 1)

Location: `games/HelenBatmanAA/scripts/policies`. Compiles without DOM, Node types, external packages or runtime OS imports. Node is only the development test runner. ES2022 standalone bundle, namespace `BatmanPolicy`; no new shipped JS host API in this stage.

`SubtitlePolicy.Scale(state)` maps 0..5 to 1, 1.5, 2, 4, 6, 8; `FontSize(state)` maps to 5..10; `State(fontSize)` is the inverse. Reject noninteger and out-of-range values.

`GraphicsPolicy.Encode(field,value)` and `Decode(field,value)` preserve the 14-field direct ABI. Field 2 accepts normalized 0,1,2,3,5 and encodes 1,2,4,8,16. Raw MSAA 0 and 1 both decode to Off. Field 8 inverts the spherical-harmonic disable flag. PhysX is 0..2. Dimensions are positive signed 32-bit integers. Remaining fields are Boolean 0/1. Unknown fields, nonfinite/fractional numbers and out-of-range values fail explicitly.

`GraphicsPolicy.Preset(draft,level)` returns a new 14-field draft with the seven effect toggles set to Low/Medium/High/Very High. `DetailLevel(draft)` returns 0..3 or 4 (Custom); `DetailMode(draft)` derives 0..2 including custom combinations. Inputs are not mutated.

`GraphicsPolicy.Plan(baseline,draft,supportedMask)` validates both complete drafts and rejects unsupported changes before returning immutable named edits (`Field`, `Section`, `Key`, `Value`). Preserves field order. No changed fields yields an empty plan. Stereo changes are always rejected. This result describes intentions only; native authorization must independently validate every request.

## Verification gates

- Hand-derived exhaustive small-domain policy tests; invalid values; independent effect changes; unsupported Stereo; no mutation/aliasing; no-op; numeric bounds.
- Existing startup subtitle interpreter tests retain all six states and invalid state rejection.
- Before runtime migration acceptance: real restricted-worker tests, malformed/replayed/cross-pack protocol tests, readback/uncertainty tests, neutral fixture and all existing session/routing/frontend suites.
- Before claiming full completion: core builds without Batman symbols/data, all three packs stage from fresh verified inputs, and manual Batman parity is reported separately from automated checks.
