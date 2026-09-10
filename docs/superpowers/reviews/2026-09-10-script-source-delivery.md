# Script-source delivery evidence

Date: 2026-09-10. Continues engine checkpoint `5581287`. This is implementation evidence, not an independent security review or release approval.

## Implemented boundary

The restricted worker no longer contains the coordination script. The supervisor supplies its fixed fixture source over the authenticated pipe, after the existing client-process and LPAC token checks. The original native command protocol is unchanged; `ServeSource` is a separate explicit handshake mode with one 4096-byte message before the single read-only request.

`ScriptSourceEnvelope` validates magic, version, length, zero padding, UTF-8, and absence of embedded NUL before engine entry. The message carries at most 4088 source bytes, not a filename, bytecode blob, memory address, or native recipe. The worker owns an immutable decoded source copy and its private pipe/session identity. No source-file or directory ACL is granted.

`ScriptCapabilityClient` consumes its one-request budget before I/O and checks response operation, request ID, and session identity. The JavaScript callback accepts no arguments and converts native errors to exceptions. No new native capability or mutation was added.

The client also validates its own LPAC token before opening the pipe. An ordinary-process negative test first failed because it reached the missing endpoint, then passed when the self-gate rejected it before endpoint access. The supervisor still independently checks the expected container, live worker identity, and job before resume.

The first full self-check exposed a Windows privilege-name lookup failure inside LPAC: diagnostic exit 2006 isolated `LookupPrivilegeValueW` returning error 6. Token inspection itself succeeded. The fix retains the complete token checks but removes the worker's dependency on that name-lookup service: both sides use NT's traversal privilege identifier 23, while the supervisor first resolves the Windows name and refuses startup if it disagrees. This is an explicit supported-ABI check, not a fallback that ignores lookup failure or permits another privilege. Sources: [phnt's native privilege definitions](https://github.com/winsiderss/phnt/blob/master/ntseapi.h) and Microsoft's [system-defined privilege-to-LUID conversion](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ntddk/nf-ntddk-rtlconvertlongtoluid).

## Verification

- Codec red: the test executable failed to link before Encode/Decode existed.
- Codec green: `HelenSourceEnvelopeTests` passed exact ASCII/UTF-8/max-size round trips, all 4096 truncation lengths, extra length, all 1530 magic/version byte mutations, every padding position, invalid source lengths, NUL, overlong UTF-8, surrogate UTF-8, out-of-range Unicode, and truncated UTF-8. Rebuilt and rerun after introducing the typed source-validation error.
- Missing handshake red: `output/script-source-red-a` failed with a pipe deadline, rather than proceeding without source; cleanup recovered true.
- Source delivery green: `output/script-source-green-a` passed the six fixed engine cases plus evaluation of the received coordination source and its one-shot read-only bridge interaction. Cleanup recovered true.
- Malformed source: `output/script-source-invalid-a` passed the negative fixture. The worker returned the distinct source-validation status 45; the supervisor observed a closed pipe before receiving a capability request. Timeout, a crash exit, or a successful request cannot count as this rejection. Cleanup recovered true.
- Existing native protocol: `output/script-source-native-bridge-a/run.json` reports Bridge Pass, verified true, with cleanup recovered true.
- Cross-bitness and final self-gate: `output/script-source-self-gate-green-a` passed the received-script/read-only capability path with a Win32 supervisor and x64 LPAC worker. Worker SHA-256 `5C8ADFCAB757569547973ECF57DA56950171E1B4C52300D11F7D7C32C782A694`; supervisor SHA-256 `83EF3997D9F9EEB723E54A68B081860A5431BF462541A47E3D5697EED0D86C3C`. Cleanup recovered true.
- Final malformed-source repeat: `output/script-source-invalid-final-a` passed with the same worker hash and a Win32 supervisor after the self-gate correction; cleanup recovered true.
- Full native repeat: `output/script-source-native-final-a` has Protocol/Launch/Bridge Pass and twelve hostile OS-denial cases Pass. The network fixture remains Blocked at WSAStartup 10107, making the overall result Blocked rather than Pass. Every suite has verified true, empty stderr, and cleanup recovered true.
- PE headers independently confirm machine 0x014c for the final supervisor and 0x8664 for its worker; these architecture claims do not rely only on build flags or report labels.

The runner supports an existing build cache with `-BuildRoot`, but always invokes configure/build against the current checkout and pinned engine before copying only the selected generated executables into a fresh run directory. Win32 supervisor builds occur in that fresh directory, so they cannot poison the cached x64 supervisor. Ownership journals, image grants, and reports are per-run. Earlier cache-root reports are historical if their binaries have subsequently been rebuilt; final fresh-run hashes remain the evidence to compare.

## Not yet implemented

The source is still a supervisor-owned test literal. Pack manifest parsing, integrity/approval checks, TypeScript compilation, module imports, production diagnostics, and real game bindings are not provided by this slice. The fixed 4096-byte format is an evaluation contract, not a promised SDK limit or final public wire ABI.

The separate native Winsock connection probe remains Blocked, and no new standalone security review has been run. Nothing is installed into Batman or linked into the shipping game DLL.
