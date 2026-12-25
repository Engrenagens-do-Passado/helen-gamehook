# Batman full-state INI field declarations

Record the 14 direct graphics fields plus derived DetailMode in worker-result order using the existing native INI grant schema. The route identifier `graphics-session` is reserved for the migrated pack's session route; this standalone data does not activate it. Allow all defined changes except Stereo. MSAA choices are canonical 1/2/4/8/16; Boolean, PhysX, dimensions and DetailMode retain their domains. Test actual parsed data against independently listed keys/sections/values and read-only behavior. Hardware support, baseline canonicalization and engine effects remain separate requirements.

- [x] Add native field-artifact tests and observe missing candidate.
- [x] Add all 15 fields and verify every editable field, Stereo refusal, no-op and discrete/range boundaries on both architectures.

After fixing the library's exported include path, the compiled fixture failed with `Batman config field candidate is missing`. The actual `config-fields.json` then passed `BatmanConfigFieldsTests` on Win32 and x64 Release. Each of the 14 editable entries produces the independently expected section/key/value through `FullStateIniProposal`; Stereo changes are refused. No-op, every canonical MSAA choice, MSAA holes/zero, PhysX/DetailMode upper bounds and nonpositive dimensions are covered.

Command: `BatmanConfigFieldsTests.exe games/HelenBatmanAA/scripts/live-graphics/config-fields.json`. This is data/validation evidence only. The standalone grant is not an activated sparse-INI event; it is intended as field authority for the full-state graphics recipe. The future factory must bind `graphics-session`, canonicalize the captured baseline, enforce device support and perform the complete native transaction.
