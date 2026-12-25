# Native rendering flush adapter

Preserve the existing `void (__cdecl*)()` flush ABI with a native-only `X86RenderingFlush` using an approved `MainImageCodeBinding`. Construction captures the owner thread without calling code. Flush requires that thread and exact code validation, then invokes once. Reject non-x86 construction. The enclosing recipe must establish actual game-thread identity and safe engine state; this adapter does not infer them or publish success.

- [x] Add owned native tests and observe missing adapter compilation failure: no construction call, one call per request, invalid code and foreign-thread refusal, x64 refusal.
- [x] Implement the adapter without Batman addresses, retries, defaults or script access.
- [x] Run Win32/x64 adapter and code-binding tests; record limits and pending integration.

Evidence: initial fixture compilation failed on missing `X86RenderingFlush.h`. After implementation and adding the fixture's explicit `<string>` include, Release `HelenX86RenderingFlushTests` and `HelenMainImageCodeBindingTests` passed on both architectures. Win32 executes only an owned counter fixture, not the game; x64 refuses adapter construction. The existing Batman `flushRendering` descriptor is not yet wired to this adapter, and actual viewport/rendering ownership checks remain required before use.

Files: `tools/HelenScriptRuntime/X86RenderingFlush.h/.cpp`, `X86RenderingFlushTests.cpp`, `tools/HelenScriptEngineEvaluation/CMakeLists.txt`.

## Process-entry preparation correction

The later thread-binding integration incorrectly required initialized engine slots in the constructor. `OwnerTransactionFactory::Create` requires nonmutating preparation, and `LiveScriptRuntime::Create` runs at process entry before engine initialization. Unlike the other native adapters, the flush binding could therefore prevent preparation of a valid future transaction.

- [x] Change the owned Win32 test to construct with both initialization and recorded thread ID zero, reject an early Flush without invoking the fixture, then execute successfully after normal fixture initialization. The test failed with `Engine thread is uninitialized or belongs to another thread` before the production correction.
- [x] Remove only the constructor's live-engine read. Retain immutable declarations, construction-thread ownership, explicit x64 ABI refusal, exact entry validation and per-call initialized-engine-thread validation. No fallback thread identity or waiting is introduced.
- [x] Add a callee that clears the initialized flag after entering. Observe its missing post-call validation fail, then recheck authority immediately after the actual flush. This reports uncertainty without retrying or pretending to undo the entered operation.
- [x] Rebuild and run `HelenX86RenderingFlushTests` (including actual `owner-thread.json` parsing) and `HelenMainImageCodeBindingTests` on Win32 and x64: all pass. Win32 executes owned code only; x64 continues to refuse the ABI.

Construction-time refusal is intentionally replaced by call-time refusal; this does not permit a different thread to take ownership. The surrounding transaction must still establish renderer/viewport lifetime and readiness before a rendering barrier, and retain its uncertainty lock for failures after mutation.
