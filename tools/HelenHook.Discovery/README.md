# Offline discovery CLI

Developer tooling for explicitly selected executable files. This tool never
executes the inspected file, attaches to a process, injects code, writes memory,
or approves a binding. It has no connection to the restricted script bridge.

Requirements: a .NET SDK capable of targeting .NET 8. No external NuGet packages.
The PowerShell wrapper builds into repository `output`, suppresses inherited
Windows crash dialogs and sends build messages to the host, leaving captured
pipeline output as JSON.

```powershell
$report = & tools/HelenHook.Discovery/Invoke-Discovery.ps1 -Arguments @('inspect', 'C:\path\Game.exe')
$image = $report | ConvertFrom-Json

& tools/HelenHook.Discovery/Invoke-Discovery.ps1 -Arguments @('read-rva', 'C:\path\Game.exe', '0x1000', '16')

& tools/HelenHook.Discovery/Invoke-Discovery.ps1 -Arguments @('find-bytes', 'C:\path\Game.exe', '558bec', '32')
```

For direct automation after building:

```text
dotnet output/discovery-cli/bin/HelenHook.Discovery/release/HelenHook.Discovery.dll inspect <file>
dotnet output/discovery-cli/bin/HelenHook.Discovery/release/HelenHook.Discovery.dll read-rva <file> <hex-rva> <decimal-length>
dotnet output/discovery-cli/bin/HelenHook.Discovery/release/HelenHook.Discovery.dll find-bytes <file> <hex-pattern> <decimal-max-results>
```

Success is one JSON record on stdout, exit 0. Invalid commands use exit 2;
inspection failures use exit 1, with a JSON error on stderr and no success
record. Schema 1 includes `toolVersion` and `trust: unapproved-observation`.
The PowerShell wrapper additionally throws on nonzero exit.

`inspect` reports SHA-256, file size, architecture, preferred image base and
section layout. `read-rva` reports 1..256 expected disk bytes or an explicit
`zero-fill` result with null file offset/bytes. Mixed disk/zero-fill ranges,
section boundaries, gaps and out-of-image ranges are refused.

`find-bytes` searches an exact 1..64-byte hex pattern within file-backed
sections, including overlapping matches. It excludes headers, overlays and
cross-section patterns. Set an explicit result limit from 1 through 128. If
there are more matches, the command fails instead of returning a misleading
partial list. Results say `none`, `unique-candidate` or `ambiguous`; even a
unique candidate is not a validated binding. No wildcards or text encodings
are inferred.

The file snapshot is limited to 256 MiB and opened with write/delete sharing
denied. Its hash and observations use the same owned bytes. This is evidence
about that captured file, not a claim about a running process or current ASLR
base. Preferred image bases are hexadecimal strings to retain 64-bit precision.

The parser supports x86 PE32 and x64 PE32+, uses the framework PEReader and
rejects truncated, out-of-bounds and overlapping section layouts. It performs
selected structural checks, not complete Windows-loader compatibility,
signature/authenticity validation, or a hostile native-code safety assessment.

## Tests

Build `tools/HelenHook.Discovery.Tests/HelenHook.Discovery.Tests.csproj` with
`--artifacts-path output/discovery-build`. Run its emitted DLL through a
no-dialog wrapper. Optional positional file paths extend the synthetic tests
with read-only CLI integration checks against those files.

The fixtures cover both architectures, ownership, identity, header/section RVA
mapping, zero-fill, invalid lengths/ranges, every truncation of the synthetic
images, malformed header sizes and overlapping virtual/raw extents.

String decoding, wildcard searches, disassembly, live process reads, binding generation,
approval and runtime resolution are separate work. Output is never automatically
published into a pack.
