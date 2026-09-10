# Offline executable discovery implementation plan

> **For agentic workers:** Use superpowers:executing-plans inline. No process attachment, game launch, or installation.

**Goal:** Give developers and agents a read-only CLI for executable fingerprinting, section inspection and bounded RVA observations.

**Architecture:** A .NET 8 console tool captures a size-bounded file snapshot with write/delete sharing denied, parses it with the framework PEReader, and hashes the same captured bytes. A separate snapshot service validates section ranges and maps requested RVAs. JSON output is versioned and labels observations as unapproved candidates, never trusted runtime bindings.

**Tech stack:** C#, .NET 8 standard libraries only; no NuGet package dependencies, injection or OS memory APIs.

**Execution status:** Both tasks implemented and verified. See
`../reviews/2026-09-10-offline-discovery.md` for red/green and real-artifact evidence.

This implements the offline part of the approved discovery design. Prefer framework PE parsing over a custom binary parser. Live memory inspection, string/disassembly search and binding publication remain separate. All tool/build children inherit the process-local no-crash-dialog policy; errors print to the caller.

## Task 1: Snapshot service and tests

Files: `tools/HelenHook.Discovery/{HelenHook.Discovery.csproj,PeImageSnapshot.cs,SectionInfo.cs,ImageInspection.cs,RvaObservation.cs}` and `tools/HelenHook.Discovery.Tests/{HelenHook.Discovery.Tests.csproj,Program.cs,FixtureImageBuilder.cs}`.

- [ ] Add synthetic PE32/PE32+ fixtures and initially failing tests for SHA-256, architecture/base, section information, RVA 0x1000 -> file offset 0x200, header mapping, zero-fill, crossing/unmapped ranges, malformed/truncated headers, truncated raw data, and overlapping sections.
- [ ] Implement immutable captured data with a 256 MiB file limit and 1..256 byte observation limit. Refuse unsupported machine/magic combinations and invalid/overlapping section ranges. Preserve 64-bit preferred bases as hexadecimal strings in JSON.
- [ ] Map only a wholly contained range: headers or one section. A wholly zero-filled range has no file offset or disk bytes. Reject mixed file/zero-fill ranges and gaps. Do not claim actual loaded memory contents or current ASLR base.
- [ ] Run console tests through the existing no-dialog process wrapper; expected output is one Pass record and exit zero.

## Task 2: CLI and practical verification

Files: `tools/HelenHook.Discovery/{Program.cs,README.md,Invoke-Discovery.ps1}`.

- [ ] Add `inspect <file>` and `read-rva <file> <hex-rva> <decimal-length>`, strict argument parsing, camel-case JSON schema 1 with tool version, snapshot SHA-256, sections and candidate status. Failures print structured errors and exit nonzero.
- [ ] The PowerShell entry point builds into repository output and applies no-dialog inheritance before launching dotnet. No file execution or native module loading.
- [ ] Verify on the previously generated Win32 supervisor and x64 worker files, compare hashes with Get-FileHash and architecture with their independent PE evidence. Check invalid requests produce no success output.
- [ ] Document limitations, test results and commit this slice without touching Batman or shipping builds.

Reference: [Microsoft PE format](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format) and [PEReader](https://learn.microsoft.com/en-us/dotnet/api/system.reflection.portableexecutable.pereader?view=net-8.0).
