# Bounded byte-search implementation plan

> **For agentic workers:** Continue inline with superpowers:executing-plans; keep all operations offline and read-only.

**Goal:** Find reproducible address candidates in an executable without guessing addresses or publishing bindings.

**Architecture:** Extend the owned PE snapshot with exact byte-pattern search over file-backed section data only. Return versioned fingerprinted observations with explicit none/unique-candidate/ambiguous status. A result limit causes an explicit failure rather than a truncated list that might look unique.

**Tech stack:** Existing dependency-free .NET 8 discovery service and CLI.

**Execution status:** All steps passed; evidence is recorded in
`../reviews/2026-09-10-discovery-byte-search.md`.

- [ ] Add failing tests for a unique byte, repeated occurrences in different sections, overlapping matches, absent patterns, empty/oversized patterns and exceeded candidate budget.
- [ ] Add `PatternSearchReport.cs` and `PeImageSnapshot.FindBytes(ReadOnlySpan<byte>, int)`. Bound patterns to 1..64 bytes, candidates to 1..128, scan only captured raw section extents, and retain input SHA-256 and exact expected bytes.
- [ ] Add strict `find-bytes <file> <hex-pattern> <decimal-max-results>` parsing. No wildcards or implicit string encoding; invalid pattern/budget fails before file capture. CLI tests cover success and rejection.
- [ ] Verify synthetic candidates against known RVAs/offsets, plus a generated native executable. Document the API, limitations and evidence; commit.

No module loading, disassembly, live process attachment, arbitrary address APIs, mutation, binding approval, or search over overlays/certificates/header bytes. This is the first search command in the already approved discovery tooling, not a signature resolver for production packs.
