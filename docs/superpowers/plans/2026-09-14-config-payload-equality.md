# Config/payload equality guard

Implements the cache-versus-incoming-payload guard required by the approved Batman migration design. The existing backend checks DirectionalLightmaps and the complete display tuple before stock Apply, independently of which menu fields changed. The new native guard is generic: names/domains and payload field identities come from trusted declarations, not worker output or hardcoded game values.

- [x] Extend the real cache reload composition fixture with required equality links for an integer field and a read-only Boolean field. Observe missing `ConfigPayloadField.h` compilation failure before implementation.
- [x] Add immutable `ConfigPayloadField` and `X86ConfigCacheReader::RequirePayload(fields, layout, payload, filename)`. Require 1..31 unique bounded field identities; resolve and validate every expected payload value before any getter call. Reuse `ReadFields` for required native reads under a single observed cache identity. Compare every value, without reload, write, retry or publication.
- [x] Prove equality before reload, stale-payload refusal after actual reload, and equality against the updated payload. Independently test a mismatch in the second read-only field, so checking only the first field cannot pass.
- [x] Verify empty, oversized, duplicate and unknown links, invalid Boolean data and a truncated buffer refuse before any native getter. Verify missing required cache values and cache replacement propagate failures.
- [x] Build/run reader and reload suites on Win32 and x64. Both pass; x64 preserves explicit fixed-ABI refusal. The actual Batman `config-access.json` parses through the Win32 fixture. `git diff --check` passes.

Files: `tools/HelenScriptRuntime/ConfigPayloadField.h/.cpp`, `X86ConfigCacheReader.h/.cpp`, `X86ConfigCacheReloadTests.cpp`, and `tools/HelenScriptEngineEvaluation/CMakeLists.txt`.

## Pack-owned declarations verified

`cache-payload-guards.json` now declares DirectionalLightmaps and the complete display tuple. `settings-payload.json` adds field 63 at offset 36, strictly read-only. The missing parser first failed compilation; the missing retail guard field first failed the layout test. The bounded `ConfigPayloadField::Parse` rejects missing/unknown members, empty/oversized documents, duplicate IDs, case-insensitive duplicate keys, invalid numeric IDs and unsupported formats.

Both architectures pass `HelenX86ConfigCacheReloadTests`, `BatmanSettingsPayloadTests` and `BatmanConfigFieldsTests`. The actual pack guard document is checked against independent key/format/offset literals. Full compiled proposals still produce the same edits and all 684 expected payload bytes. Win32 exercises real owned getter/reload calls; x64 preserves ABI refusal. No write mask or worker contract changed.

Current SHA-256: settings-payload.json `A5A9D8295EFC3CB1383B1E21C04B5B4C513DC5EBFF3C57CC17A5FE0C118B8836`; cache-payload-guards.json `470D5CC21E69D934CDB58E37EF7FACFC8EDE7A892CC9C5E65FAAB11B86914675`. Older payload-layout hash evidence does not describe this revision. Factory/transaction activation remains pending.

This is a native validation building block, not an activated graphics recipe. The factory must construct the correct complete links from independently approved pack data, include DirectionalLightmaps and display guards, and invoke this validation after reload but before stock Apply. The enclosing owner transaction retains lifecycle exclusion, file integrity, display reset, readback and uncertainty-lock responsibilities. No game calls or installed-file changes occurred.
