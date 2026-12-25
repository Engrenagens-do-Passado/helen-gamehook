# Declared native integer payload layouts

> Execute inline on main with TDD under the approved Batman migration; no installation or commit.

**Goal:** Replace hard-coded payload field offsets with bounded, pack-owned layout data and a generic copy/patch service that preserves unrelated bytes.

`Int32PayloadLayout` parses exactly `{byteSize, fields}`; every field is exactly `{id, offset, writable}`. Byte size is 4..65536; field count is 1..64; IDs are unique integers 0..63; four-byte extents must be in bounds and nonoverlapping. Writable is a required JSON Boolean. No addresses, process access, game names, field encodings or engine calls exist in this service.

`Read(bytes, id)` requires an exact-size native snapshot and a declared ID. `Build(bytes, edits)` returns a copied complete payload, changing only unique declared writable int32 fields. It validates the complete edit list before producing modified bytes; original storage is never mutated. Numeric edits require finite integral signed-32-bit values before narrowing. Native execution still owns snapshot acquisition, pointer/lifetime checks, preflight and readback.

- [x] Write generic tests for exact-size reads, sparse/unaligned field locations, signed boundaries, copy preservation and simultaneous edits; reject unknown/readonly/duplicate edits, overlapping/out-of-bounds/duplicate fields, malformed JSON and nonintegral/out-of-range values.
- [x] Implement `Int32PayloadField`, `Int32PayloadEdit`, `Int32PayloadLayout` and strict parsing with the existing native JSON reader. Build/test Win32 and x64.
- [x] Add `live-graphics/settings-payload.json` using the current verified 0xAB-dword FSystemSettings layout. Preserve IDs 0..13, omit PhysX (10, owned separately by the engine object), and declare Stereo (11) read-only. Verify actual JSON through the generic parser against literal independent offsets and byte preservation.

Verification: `HelenInt32PayloadLayoutTests` and `BatmanSettingsPayloadTests` pass in Release in both `output/native-mailbox-win32-a` and `output/script-source-green-a/build`. The Batman test initially failed with the descriptor absent, then passed with the actual pack-owned JSON. It checks reads against literal retail offsets, simultaneous writes across every writable field, preservation of the full 684-byte payload, rejection of all undeclared IDs and Stereo writes, and absence of a PhysX read binding. No installed files or live game memory were touched.

This component constructs input buffers only. It does not write live memory or prove graphics application; recipe execution, engine ownership, session staging, Direct3D reset and verified publication remain required.
