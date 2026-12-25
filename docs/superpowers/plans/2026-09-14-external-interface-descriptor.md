# External interface descriptor implementation plan

> Use executing-plans inline on main, under the approved migration design. No installation or commit.

**Goal:** Admit pack-owned numeric callback layouts without embedding game offsets in a generic service.

**Architecture:** An immutable `X86ExternalInterfaceDefinition` describes the existing x86 vtable callback ABI, its numeric argument/result records, result offset and original method index. Build and merged pack views share immutable ownership. This is data admission only, not callback authorization or hook installation.

**Tech stack:** C++20, existing JSON parser and native pack tests.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

- [x] Add and run a real loader test rejecting an unsupported descriptor. Observed failure: unsupported descriptor silently accepted.
- [ ] Add `X86ExternalInterfaceDefinition.h/.cpp` with strict JSON parsing, validated `PrimitiveRecordLayout` records and field-by-field equivalence. Exact six-field descriptor: id, kind, arguments, result, resultOffset, originalMethodIndex. Kind is only `x86-vtable`; safe lowercase ID up to 128; offset 0..65535; method 0..63. Numeric fields must be actual integral JSON numbers, not strings or coercions. Each record has exactly six required fields.
- [ ] Wire `BuildDefinition::ExternalInterface` and `ActivePackSet::ExternalInterface` as shared immutable descriptions. Merge equal declarations; reject different identity/layout/offset/index before publishing a merged result. Do not merge or install hooks implicitly.
- [ ] Extend real pack-loader tests with literal byte layouts, invalid schema/numeric/layout cases, identical merge, each conflicting field and unchanged previously published output on failure. Build and run Win32/x64 manifest targets and full native regression suite.
- [ ] Document that independently approved bindings, shared hook ownership, dispatcher and real game parity are still required. This descriptor grants no worker access and does not activate a bridge.

No new exports, worker-selected pointers, polling or fallback backend. Existing packs with no descriptor preserve their current behavior. This bounded component implements only the pack-data admission part of the menu bridge, not the entire migration.

## Verified checkpoint

All component steps above are implemented. Win32 and x64 manifest tests pass, including each argument/result layout field conflict, exact bounds, unknown schema and failed-merge preservation. The full Win32 live-enabled native suite passes, including `FILE_ROUTING_HOOK_CHILD_PASS`. Final boundary runs used `output/external-interface-boundaries-win32-a` and `output/external-interface-boundaries-x64-a`. `git diff --check` passes. Dispatcher activation and installed Batman parity remain unimplemented/unverified.
