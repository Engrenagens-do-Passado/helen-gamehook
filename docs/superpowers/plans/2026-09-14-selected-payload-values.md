# Selected numeric values to payload copies

Extend `Int32PayloadLayout` with `BuildSelected(bytes, values, selectedMask)`: field IDs index a bounded one-to-64 numeric value span. Selected bits must have values and declared writable fields. Convert selected numbers using `Int32PayloadEdit` and reuse complete-copy `Build` validation. Do not infer selection, silently drop absent fields, mutate source bytes, or validate unselected contextual values as write requests. Full graphics state/domain validation remains the preceding `FullStateIniProposal` step; the native recipe must explicitly choose which approved changes belong to payload versus other operations.

- [x] Add tests for exact selected bytes/no-op, absent/read-only fields, truncated value arrays, invalid selected numbers and bit 63. Observe missing API compilation failure.
- [x] Implement bounded selected-value projection through existing edit/build validation.
- [x] Run Win32/x64 layout tests and validate this path against the actual Batman layout with independent retail offsets.

Evidence: initial compilation failed on missing `BuildSelected`. Final Win32/x64 Release layout and actual Batman payload tests pass. Retail projection uses explicit mask 13311 (direct payload fields excluding PhysX and Stereo) and compares all 684 bytes against independent offsets. The owned no-save Apply fixture also passes using selected-value projection. Full graphics state validation and orchestration remain separate pending work.

Cross-language integration: a fresh bundle and actual callback cases in `output/graphics-dual-projection-0cc72c79f0d94a6d97baaa46a66ad8a7` pass the native field, payload and session staging checks on both architectures. Staging directories: `output/graphics-dual-stage-7790794cd12447d0a9b8812db69a9bed` and `output/graphics-dual-stage-d834da3f6c5448c6b1a5c6695f24f261`. `ConfigFieldsTests` now loads the sibling actual `settings-payload.json`, constructs independent expected bytes from literal retail offsets and expected INI edits, and compares all 684 bytes for all 14 cases. This remains Node development callback validation, not LPAC/game execution.
