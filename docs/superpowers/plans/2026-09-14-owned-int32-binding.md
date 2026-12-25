# Owner-bound integer field

Verified follow-up: `Verify(snapshot, selected)` checks value plus original binding/object identity, including refusal when a replacement object holds the correct value. Its missing-method test failed first. Apply invokes this readback after its single compare/exchange. The test-only `OwnerInt32TransactionFixture` composes actual owned Win32 field writes with `VerifiedOwnerOperation`: success alone publishes; stale preflight never stages; staging-time changes and final readback corruption permanently lock the operation and refuse repeated execution. Win32/x64 suites pass (x64 retains ABI refusal). This is not full graphics activation.

Preserve the experimental PhysX operation without putting its engine address, offset or 0..2 domain in native code. Add a generic native-only owner-slot integer binding. Construction parses declarations without engine reads. Capture requires initialized engine-thread identity, exact layout-evidence code, a stable required owner, and an aligned complete ordinary readable 32-bit field. An immutable snapshot binds both owner identity and binding identity; only its integer value is public.

Apply requires the same snapshot owner and binding, validates selected/expected domains and writable field extent, then performs exactly one compare/exchange. It rechecks engine/owner identity after mutation; failure is propagated to the surrounding sticky-lock transaction, never retried or rolled back. Readability alone is not type/lifetime proof: pack executable approval and exclusive owner-thread lifetime remain enclosing recipe requirements.

- [x] Write owned-field tests and observe missing implementation fail compilation.
- [x] Implement bounded parser, capture and conditional write with no Batman literals or script-visible pointers.
- [x] Test successful mutation, stale-value/owner/foreign-binding refusal, invalid values, and x64 ABI refusal. Verify actual pack descriptor without resolving game addresses.

Initial build failed on the missing binding header. Owned Win32 tests pass real conditional mutation, preserved neighboring data, stale value/owner/binding refusal, nonfinite/fractional/domain refusal, early-initialization and foreign-thread refusal, read-only-storage refusal and malformed declarations. x64 refuses the pointer ABI. Actual physx-field.json parses on Win32 without resolving game addresses. The declaration preserves the legacy owner slot, accessor bytes, field offset and domain; it is not proof of physics reinitialization.

`RequireReady(snapshot, selected)` now supplies nonmutating writable-target preflight. The missing method first failed compilation; owned tests prove a valid check leaves the field/header unchanged and stale values, replaced owners and read-only storage refuse. Apply independently repeats validation and compare/exchange; preflight never grants a stale write.

Read-only offline verification matched accessor bytes `8b81c8030000c3` at RVA 9110560 in executable SHA-256 `4DAC1F5E2AC6710B7378FDCE74601F616F4753E3756CB5FDA63C7519CC2EB028`. PE machine 14C and preferred base 400000 were checked. PhysX declaration SHA-256: `6B3F598B7104A1DA33FEA3A9DBE8316239A7618BC343CADDF60030401E7F7076`. This does not establish live engine ownership or physics reinitialization.

Remaining integration: complete native transaction composition and final readback/uncertainty lock. Snapshot and binding lifetime alone do not prevent engine object destruction; enclosing owner-thread exclusion remains required.

Files: `tools/HelenScriptRuntime/X86OwnerInt32Binding.h/.cpp`, `OwnerInt32Snapshot.h`, `X86OwnerInt32BindingTests.cpp`, CMake target, and `games/HelenBatmanAA/scripts/live-graphics/physx-field.json`. No installed-game writes or activation.
