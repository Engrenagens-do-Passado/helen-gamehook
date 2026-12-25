# Fixed x86 config reload

Continue migration inline. No installation or commit.

Implement `X86ConfigCacheReload` using the existing approved code/pointer bindings. The native recipe supplies a bounded filename; the operation resolves both fixed ABI entries before any engine call, captures cache identity, calls Find(filename, create=0), requires a nonnull readable file receiver and unchanged cache, then calls ReadFile(filename). Require unchanged cache after reload. Never create a missing file or treat a void reload return as verified Apply. The enclosing transaction owns staging, readback and post-mutation lockout. Native object type/lifetime and approved filenames remain recipe responsibilities.

- [x] Add real ABI-compatible owned fixtures and observe a behavioral failure against an unimplemented operation.
- [x] Implement fixed calls and validate successful reload, missing file, changed cache, invalid bindings, invalid input, thread and architecture refusal.
- [x] Run reader/pointer/resolver regressions on Win32 and x64; record exact scope.

Evidence: the compiled Win32 fixture initially exited 1 with `Config reload is not implemented`. After implementation, `HelenX86ConfigCacheReloadTests` passes in Release on Win32, validating receiver/filename/create arguments and actual owned fixture mutation. Missing and inaccessible file receivers, cache replacement during either call, foreign-thread execution, malformed filenames and either invalid entry descriptor are refused. The fixture separately proves that cache replacement after Read reports failure even though the owned file value already changed; no rollback or success claim is manufactured. x64 rejects at the required pointer-binding construction boundary, before any native call. Reader, pointer and code-binding regressions also pass on both architectures.

No engine/file-I/O side effects are exercised by these fixture callees. Real session-overlay routing, cache readback and integration into the owner transaction remain necessary. The new generic component has no Batman constants and is not yet linked into an activated graphics recipe or installed DLL.
