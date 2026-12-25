# Full-state numeric INI proposal validation

The graphics worker returns a mask followed by every encoded setting, unlike the existing sparse INI target (which requires zero for unselected values). Keep the sparse protocol unchanged. Add `FullStateIniProposal` over an existing validated `LiveIniGrant`: validate both complete numeric states through each declared binding, require the returned mask to equal the exact changed-field set and remain within native authority, then return named edits only for changes. Pure validation/building, no files or engine calls. Native engine/hardware-specific constraints remain required before mutation.

- [x] Test full-state edits, no-op, missing/extra mask bits, read-only transitions, invalid untouched fields and numeric/shape failures; observe behavioral RED.
- [x] Implement and verify both architectures without changing sparse-target behavior.

The compiled fixture first failed with `Full-state INI proposal validation is not implemented`. Release Win32/x64 now pass literal edit/no-op assertions and refusal cases for missing/extra/unauthorized masks, read-only transitions, invalid unchanged fields/baselines, fractional/nonfinite values and shape mismatch. Existing `HelenLiveIniTargetTests` still pass on both architectures; their sparse zero-for-unselected contract was not modified.

The native graphics recipe must supply an authoritative canonical encoded baseline (not another worker assertion). For example, legacy raw MSAA 0 and 1 both represent Off, so baseline/proposal comparison must use the same canonical encoding. Hardware-supported/discrete value restrictions and complete live readback remain separate required preflight/verification gates. This helper has no file or engine effects and is not yet an activated graphics transaction.
