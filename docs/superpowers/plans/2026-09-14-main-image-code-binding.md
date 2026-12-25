# Main-image code binding implementation plan

> Execute inline on main with executing-plans and TDD; no installation or commit.

**Spec:** `../specs/2026-09-13-batman-pack-migration-design.md`, pack-owned native bindings and bounded trusted recipes.

**Goal:** Resolve an approved entry-point descriptor against the actual loaded main image, without executing or modifying it.

`MainImageCodeBinding::Parse(json)` accepts exactly `{rva, expectedBytes}`: integer RVA 1..UINT32_MAX and 1..64 exact bytes encoded as even-length hexadecimal, with no wildcards or whitespace. `Resolve()` queries the loaded main executable, checks the complete range against its actual image extent, requires committed read/execute MEM_IMAGE storage belonging to that same image, copies the bounded bytes using ReadProcessMemory and rejects any mismatch. It returns an address to trusted native code only. No DLL loading, memory protection change, memory write or function invocation occurs.

Main executable storage lasts for the process lifetime; this service does not resolve arbitrary unloadable modules. It does not approve a fingerprint, prove an ABI or establish engine object/thread ownership. Those remain requirements of the enclosing approved recipe. Exact bytes containing relocated operands reject if they differ; no automatic relocation correction or pattern discovery occurs.

- [x] Add native tests with a literal read/execute PE section fixture, non-executable matching bytes, wrong expected bytes, out-of-image RVA and malformed descriptors. Run to observe missing implementation.
- [x] Implement the bounded descriptor/resolver and build/run Win32 and x64 tests. Keep all executable names and game constants out of the service.
- [x] Use existing offline discovery on the explicitly selected Batman executable to record current entry bytes and add pack-owned entry-point data. Compare observations with the legacy binding roles; do not claim that bytes alone establish safe calls or graphics parity.

Evidence: `HelenMainImageCodeBindingTests` passes in Release on Win32 and x64. The fixture additionally makes its own dedicated code section writable temporarily, verifies refusal, restores protection and verifies resolution again; no game process or game protection is changed. Resolution is a point-in-time check: native callers must exclude concurrent code patching when invoking a returned address.

`engine-entrypoints.json` records eight roles using the current session backend's addresses, relative to the verified preferred image base. `Test-EngineEntrypoints.ps1` checks role inventory, executable fingerprint/architecture/base, all 32-byte observations through the existing offline discovery CLI, and every nested descriptor through the actual native parser. Reports `output/batman-engine-entrypoints-a/report.json` and `output/batman-engine-entrypoints-x64-a/report.json` pass. Descriptor SHA-256: `42B83E6475C3F5FECEE6E776C674B88B7CC5FD1D21E4475BB9BE28C21776B595`.

The selected Steam executable was read only, never launched, loaded as a library, patched or replaced. Fixed ABI adapters, object/lifetime validation and recipe factory integration remain required; the generic resolver is not yet linked into an activated graphics recipe.
