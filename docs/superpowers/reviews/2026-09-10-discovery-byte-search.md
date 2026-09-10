# Byte-search verification

Date: 2026-09-10. Inline evidence, not independent review.

`find-bytes` extends the offline CLI with exact section-backed pattern search.
Patterns are 1..64 bytes and candidate budgets are 1..128. Results are complete
or the command fails; there is no truncated list that can appear unique.

- Red build: new tests failed on missing `FindBytes` and `PatternSearchReport`.
- Green service tests: unique, absent, duplicate-section, overlapping matches,
  malformed budgets/pattern sizes and candidate overflow all passed for PE32
  and PE32+ snapshots.
- Red CLI test: real artifact test failed at `CLI byte search` before dispatch
  was added. It passed after strict command/hex/budget parsing was implemented.
- Additional checks confirm headers, overlays and cross-section patterns are
  excluded. Existing parser, truncation, identity and RVA tests remain passing.
- Final `output/discovery-build` build reports zero warnings/errors; the test
  executable passes with the real Win32 supervisor and x64 worker as inputs.
- Actual CLI search for `cccccccccce92bb20800e9bc8b0400e9` in the generated
  supervisor returned one candidate: RVA 4096, file offset 1024, the expected
  bytes and the previously verified SHA-256. Status remains `unique-candidate`
  and trust remains `unapproved-observation`.

There are no wildcards, inferred encodings, runtime addresses, native execution,
automatic binding publication or game changes.
