# Numeric menu record extraction

Execute inline on main under the approved Batman migration spec. No installation or commit.

The stable existing hook at Batman RVA `015FD9D0` diverts the ExternalInterface handler. Its native argument records use a 32-bit tag at offset 0 and double at offset 8 in a 16-byte record. Its pre-cleared result uses a byte tag at offset 0 and double at offset 4. These are game data, not general runtime constants.

- [x] Implement checked `PrimitiveRecordLayout` and bounded `PrimitiveRecordCodec` in HelenRuntime. Layout describes record size, tag offset/width, double offset, numeric tag and undefined tag. Allow 1/2/4-byte tags, reject overlap, invalid extents, ambiguous tags and out-of-width tag values. Reject managed/non-numeric reads and nonfinite numbers. Writes must target undefined/numeric records only and preserve every other byte.
- [x] Test actual bytes for distinct layouts, unaligned records, complete unsigned range, signed/fractional finite doubles, wrong tags, short buffers, NaN/infinity and invalid layout arithmetic. No round-trip-only assertions.
- [x] Make the existing Batman codec use the generic codec, retaining only its temporary layout constants and unsigned-integer frontend contract. Run its existing standalone tests and full native suite. Update its standalone compiler inputs, not only the main build.
- [x] Document extraction limits: pack/profile layout admission and the generic dispatcher are still required; this step alone does not retire Batman's runtime bridge or wire script menu events.

This is the first bounded piece of the menu bridge, not a replacement for the remaining callback, immediate-state and pending/completion design. Both packs will need one shared dispatch hook rather than competing hooks at the same address. No legacy polling/state scanner is carried into the script pack.

## Verification checkpoint

Win32 and x64 `HelenPrimitiveRecordCodecTests` report `PRIMITIVE_RECORD_CODEC_PASS`. The real legacy adapter's standalone compiler script includes the extracted sources and reports `BATMAN_GRAPHICS_PRIMITIVE_CODEC_PASS`, including exact unsigned conversion and managed-tag write refusal. The full rebuilt Win32 native suite passes, including the production file-hook child. `git diff --check` passes.

The adapter now delegates byte conversion to the generic component and reports numeric publication refusal rather than silently overwriting unknown storage. It still temporarily owns Batman layout constants and its uint32 frontend semantics. No claim is made that the generic dispatcher or pack/profile layout admission exists yet; those remain required to remove the adapter and bind subtitle script callbacks. No installed game changes or commit.
