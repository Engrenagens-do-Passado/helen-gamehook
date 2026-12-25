# Declared config reads

Continue the approved graphics migration inline. Connect `IniNumericBinding` declarations to `X86ConfigCacheReader`; do not introduce another parser, script capability, default, or Batman-specific branch.

The reader will expose `ReadField(field, filename)` and `ReadFields(fields, filename)`. Format selects the fixed Boolean/integer ABI. Reads preserve raw signed integers even when they are outside the write domain: MSAA zero is a legitimate observed Off encoding but not a canonical write choice. The enclosing graphics policy/recipe still owns normalization and baseline validation. Required bulk capture returns all values or throws; it is not the partial-availability menu API. Capture retains one cache identity across the bounded sequence, with existing thread/code/receiver checks for every getter.

- [x] Add native fixture assertions for declared Boolean/integer dispatch, raw values outside write bounds, ordered bulk capture, missing values, empty/oversized batches, and foreign-thread refusal. Observe missing API compilation failure.
- [x] Expose the immutable numeric format through an accessor. Add the two reader methods with one-to-31-field bulk bounds and receiver checks. Extend CMake reader linkage to the existing INI binding library.
- [x] Build/run Win32 and x64 reader tests; rerun config-access composition and field/proposal regressions. Record evidence and limitations.

Files: `tools/HelenScriptRuntime/IniNumericBinding.h/.cpp`, `X86ConfigCacheReader.h/.cpp`, `X86ConfigCacheReaderTests.cpp`, `tools/HelenScriptEngineEvaluation/CMakeLists.txt`. No installed game files, worker authority, or Apply wiring changes in this step.

Verification: the first Win32 build failed specifically because `ReadField` and `ReadFields` were absent. After implementation, both Release architectures passed `HelenX86ConfigCacheReaderTests`, `HelenX86ConfigCacheReloadTests`, `HelenDiscreteIniChoicesTests`, and `BatmanConfigFieldsTests` (including the fresh compiled-proposal fixture). Reader tests additionally cover the 31-field boundary, raw zero remaining unwritable under a canonical discrete declaration, and cache replacement during a batch. The reload composition now parses an actual neutral grant and captures `{3,0}` before reload and `{9,1}` afterward through its declarations. Win32 executes owned ABI fixtures; x64 proves explicit ABI refusal, not x86 invocation.

These are sequential required-value captures, not an atomic engine snapshot or a menu availability policy. The caller must own the engine thread/lifetime and exclude concurrent cache mutation. The production graphics recipe remains unconnected.
