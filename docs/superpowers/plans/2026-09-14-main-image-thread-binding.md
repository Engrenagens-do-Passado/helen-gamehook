# Main-image engine thread binding

Preserve the legacy initialized-flag plus DWORD thread-ID checks as a bounded native descriptor: exactly `initializedRva` and `threadIdRva`, distinct aligned nonzero 32-bit RVAs. Require reads two ordinary readable main-image DWORD slots, nonzero initialization and current Windows thread ID; recapture both before success. No engine predicate that treats uninitialized state as true, no scripts selecting addresses, and no thread fallback.

`MainImageThreadBinding` is architecture-neutral because the data slots are fixed DWORDs. Bind it as required authority in `X86RenderingFlush`, checking during x86 construction and immediately before invocation; retain the construction-thread restriction. Other engine state and lifetime validation remains the enclosing recipe's responsibility.

- [x] Extend owned flush fixtures for required engine-thread binding, uninitialized/foreign recorded thread refusal, changed initialization after construction and malformed descriptors. Observe missing binding fail compilation.
- [x] Implement strict native parsing and bounded main-image reads; connect flush checks.
- [x] Run Win32/x64 fixtures and add Batman's two legacy RVAs as pack data, with no activation or installed-game changes.

Verification: initial compilation failed on missing `MainImageThreadBinding.h`. Final Release fixtures on both architectures print `ENGINE_THREAD_CANDIDATE_PARSE_PASS` and `X86_RENDERING_FLUSH_PASS`. Tests include malformed/unaligned/aliased slots, wrong recorded ID, a real foreign caller, out-of-image/code storage refusal, plus Win32 flush refusal after initialization is cleared. `owner-thread.json` retains legacy VAs 0x26760E8/0x26760E4 as RVAs 36135144/36135140 at base 0x400000. SHA-256: `B9064EFC133480DAC9ABAC895D54484719B8F9F6D3A0FAC0F589BAD246FF1F7F`.

Candidate parsing does not read its game addresses in the fixture process. The real graphics recipe, fingerprint admission and viewport/rendering ownership checks remain pending. `git diff --check` passed.
