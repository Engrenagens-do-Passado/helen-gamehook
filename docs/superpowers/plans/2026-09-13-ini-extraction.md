# Shared INI Text Extraction Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans inline on main and tests first. Do not install or commit.

**Goal:** Remove text encoding and INI editing mechanisms from the Batman config service and make its existing production paths use a game-neutral implementation.

**Architecture:** `IniTextDocument` owns decoded lines, explicit encoding and original bytes. `IniTextCodec` provides pure decoding/encoding and line lookup/update/upsert operations. Filesystem publication, routing, resource approval and game-specific section/key/state policy stay with their current owners until their separate extraction. No generic filesystem broker is introduced.

**Tech Stack:** C++20, existing strict Windows UTF conversion, native tests and MSBuild/CMake.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, stages 3 and 4 shared INI handling.

## Compatibility constraints

- Preserve existing exact case-sensitive section/key lookup, semicolon comments, first-key update and missing-key insertion behavior.
- Preserve raw single-byte text and BOM-prefixed UTF-16LE; reject malformed UTF-16 and invalid UTF-8 when encoding UTF-16.
- Preserve original bytes separately for reconciliation. Encoding normalizes to CRLF without adding a trailing newline, as existing code does.
- Do not add default encodings for required documents; constructing a new document requires an explicit encoding.
- Pure text routines provide no file permissions or native mutation authority. Native callers retain section/key/value validation at their capability boundary.
- Existing Batman persistence/session routing and error behavior must continue through the extracted implementation. No installed files change.

## Task 1: Shared text implementation

Create `include/HelenHook/IniTextEncoding.h`, `IniTextDocument.h`, `IniTextCodec.h`, `HelenRuntime/IniTextCodec.cpp`, and `tests/HelenRuntime.Tests/IniTextCodecTests.cpp`.

Interfaces: document constructor `(vector<string> lines, IniTextEncoding encoding, string rawBytes)`; public Lines/Encoding/RawBytes. Codec static `Decode(string)->optional<IniTextDocument>`, `Encode(const IniTextDocument&)->optional<string>`, `SplitLines(const string&)->vector<string>`, `ReadValue(const vector<string>&,string_view,string_view)->optional<string>`, `UpdateValue(vector<string>&,string_view,string_view,string_view)->bool`, and `UpsertValue` with the same arguments. Encoding enum is SingleByte or Utf16LittleEndian.

- [x] Add neutral literal fixtures for exact case, comments, duplicate keys, missing keys/sections, byte preservation, CRLF normalization, UTF-16LE, malformed surrogate/odd-length input and invalid UTF-8 output.
- [x] Observe missing implementation; extract the existing algorithms into these generic types, without adding game names, file paths or setting tables.
- [x] Run the new standalone suite on Win32 and x64.

## Task 2: Replace production helpers

Modify `HelenRuntime/BatmanGraphicsConfigService.cpp`, `HelenRuntime/HelenRuntime.vcxproj`, and evaluation CMake. Replace local document/encoding definitions and local codec/lookup/update/upsert algorithms with shared calls. Keep file readers/writers and Batman mapping/transaction logic unchanged. The file-reading wrapper calls `IniTextCodec::Decode` after its existing read, rather than owning a second parser.

- [x] Remove the extracted local implementations, wire every prior use to the shared codec, and construct generated single-byte documents explicitly.
- [x] Build and run the existing native runtime suite, including Batman settings, subtitle persistence, file routing and transaction failure regressions. Record exact results and any unrelated failure separately.
- [x] Record extraction and remaining migration gates in scripting status; no claim of full pack migration or installation.

## Verification, 2026-09-13

- Missing-header test build failed before implementation as expected.
- `HelenIniTextCodecTests` built with `/W4 /WX` and passed on Win32 and x64 using
  `output/native-mailbox-win32-a` and `output/script-source-green-a/build`.
  No game or user INI files are opened by that suite.
- Rebuilt `tests/HelenRuntime.Tests/HelenRuntime.Tests.vcxproj` with Release/Win32,
  `HelenStartupScripts=true`, and the explicit repository SolutionDir. Ran
  `bin/Win32/Release/tests/HelenRuntimeTests.exe` from the repository root:
  exit 0, final `PASS`, including partial/recovered/failed-save synchronization
  child passes, generated Batman protocol pass and file-routing child exit 0.
- The existing runtime suite covers real Batman graphics/subtitle persistence,
  transaction recovery and routing using the shared codec through production
  calls. This is more than a standalone codec test, but not TypeScript menu parity.
- Local `bin/Win32/Release` runtime/test binaries were rebuilt with the startup
  script opt-in retained. The installed Steam game was not changed.

Remaining work includes approved live profile/resource ownership, saved-INI script
capabilities, actual menu bindings, generic native graphics execution and final pack
staging/parity. This extraction does not remove the remaining Batman policy tables
or initialize a new script pack in the DLL.
