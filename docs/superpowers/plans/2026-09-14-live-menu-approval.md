# Live menu approval implementation plan

> Use executing-plans inline on main. No installation or commit.

**Goal:** Bind independently installed approval to named menu reads and event submission, without worker-selected callbacks or addresses.

**Architecture:** Optional `menu` on a live profile contains an `interface` identity and 1..64 unique callback bindings. Each binding has exact `name`, `kind`, `target` fields. Only `read-scalar` and `submit` are supported in this component. A submit target must name a non-initialization event in that same profile; a read target must resolve exactly one own-pack float32 slot in the initialized runtime store. A menu profile requires an own-pack external-interface descriptor with the exact approved identity.

**Tech stack:** C++20, existing native profile parser and bound-pack tests.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

- [x] Add a valid menu approval to the real profile fixture and observe existing exact-nine-field parser rejection.
- [x] Add immutable `LiveMenuBinding` and `LiveMenuProfile` with exact object shapes, bounded safe identifiers, explicit kinds and duplicate callback rejection. Extend `LiveScriptProfile` with optional menu, preserving the exact previous schema when absent and rejecting unknown/null data.
- [x] Validate submit event identity and reject initialization-only event exposure during profile admission. Test missing, duplicate, foreign and unsupported capabilities plus 64/65 boundaries.
- [x] Validate own-pack descriptor and read-slot ownership in `BoundLivePack::Create` before operation creation. Use real native stores to test missing/foreign/incorrect slot declarations and unknown interface identity.
- [x] Run Win32/x64 profile and bound tests, build production DLL/native suite, document the boundary. This does not yet execute callbacks; dispatcher, completion/status, cancellation, shared hook ownership and live game parity are separate required integration work.

No default bindings, paths, native functions, script waits, game-specific scalar mappings, or cross-pack resource grants. Absence of menu means no menu authority. Existing callbacks/worker protocol remain unchanged.

## Verification

The real profile test first failed with the exact-schema rejection for the valid new menu object. Bound ownership then failed because a menu profile was accepted without any pack interface descriptor (`output/menu-ownership-red-b`, after correcting the fixture's scalar baseline). Both checks now pass. Win32 and x64 report `LIVE_SCRIPT_PROFILE_PASS` and `BOUND_LIVE_PACK_PASS`; bound fixtures are `output/menu-ownership-green-a` and `output/menu-ownership-x64-a`. The rebuilt production Win32 DLL and full native suite pass, including the file-routing hook child. No worker, game or hook was launched by the new admission tests. No install or commit.
