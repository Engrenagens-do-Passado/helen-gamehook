# Offline discovery evidence

Date: 2026-09-10. Inline implementation verification, not independent review.

Implemented a standalone .NET 8 developer CLI with no external packages:
`inspect <file>` and `read-rva <file> <hex-rva> <decimal-length>`.
All observations carry schema/tool version, exact captured SHA-256 and explicit
unapproved status. No target process is opened, launched, injected or modified.

## Tests

- First build failed because the snapshot service did not exist. After service
  implementation, both synthetic architectures passed identity, ownership,
  preferred-base precision, RVA mapping, header reads, zero-fill, range limits,
  truncation and overlapping-section tests.
- The CLI test failed to compile before `DiscoveryCommand` existed, then passed
  strict command refusal with empty stdout and structured stderr.
- An additional small-header fixture exposed an accepted inconsistent header
  extent. It failed before the explicit section-table containment check, then
  passed with that check. There is no fallback parsing or fabricated layout.
- Latest build: `output/discovery-build`, zero warnings/errors. Test executable
  reports `OfflineDiscovery: Pass`, including every truncation of both 1536-byte
  fixtures (3072 rejected snapshots), both real generated native artifacts, and
  invalid observation requests.
- `Invoke-Discovery.ps1` successfully builds/executes using inherited process-local
  no-dialog policy. Its captured pipeline output parses as a single JSON result.
- Real Win32 supervisor reports x86, preferred base `0x400000`, and SHA-256
  `7a82668dda35059bea3ed7b8b3077816551c74a1382cb981ac27f771ea2cb507`.
- Real x64 worker reports x64, preferred base `0x140000000`, and SHA-256
  `a5b7d7936453b0912e020eb9925bf51cacfe595759b94edac4b786adaa3db00b`.
  Both fingerprints were compared with PowerShell Get-FileHash.
- A real supervisor observation maps RVA `0x1000` to file offset `0x400`
  and returns the 16 captured bytes `cccccccccce92bb20800e9bc8b0400e9`.

## Limits

This is offline evidence only, not publisher trust, runtime approval, complete
Windows loader validation, or a guarantee about current process memory/ASLR.
Input is limited to 256 MiB; each observation is limited to 256 bytes. Only x86
PE32 and x64 PE32+ are supported. Gaps, overlaps and mixed-backing ranges fail.

String/pattern search, disassembly, process snapshots, binding generation and
runtime resolution remain separate. No changes were made to the game or its
working installation. This tool does not alter sandbox acceptance results.
