# Fixed x86 config getter adapter

Continue the approved Batman pack migration inline; no installation or commit.

The native-only reader accepts two approved main-image code bindings plus an approved pointer-slot binding and captures its construction thread. Each read receives bounded section/key/filename strings; the cache pointer stays inside native code and is checked before and after the getter. The enclosing recipe must establish executable identity, object type/lifetime and game-thread identity; this adapter cannot infer them from a readable pointer. Resolve both entry points before entering either getter, use only the fixed x86 thiscall ABI, reject absent values and noncanonical Booleans. x64 refuses explicitly. No writes, worker-provided addresses, generic call dispatcher or fallback.

- [x] Test ABI argument/result routing, missing and invalid values, bad input, wrong thread and x64 refusal; observe missing implementation.
- [x] Implement and verify Win32/x64 fixtures plus code-binding regression.

Fixtures use an ABI-compatible fastcall native function (unused EDX, same stack arguments), not the game. Captured fixture bytes only locate that compiled fixture; independent byte-validation coverage belongs to MainImageCodeBindingTests. This does not establish Batman integration or object lifetime safety.

Evidence: initial Win32 build failed because the new reader header did not yet exist (compilation-level RED, not a behavioral failure). Release builds and `HelenX86ConfigCacheReaderTests` now pass on Win32 and x64. Separate Boolean/integer fixture entry points detect swapped routing; tests cover signed minimum, canonical false/true, missing Boolean/integer, invalid Boolean, required receiver, bounded strings and owner-thread refusal. Corrupting either descriptor prevents native entry even when reading through the other getter. The x64 fixture proves explicit architecture refusal, not x64 ABI support. `HelenMainImageCodeBindingTests` also passes on both architectures.

The adapter contains no Batman constants and is not yet connected to the shipping DLL. The next integration requirement is a pack-declared cache-object binding with validated ownership/lifetime, then the graphics recipe's snapshot/apply flow. No installed files were changed.
