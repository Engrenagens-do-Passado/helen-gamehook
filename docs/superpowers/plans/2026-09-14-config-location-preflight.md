# Config location preflight composition

Continue migration inline, no installation or commit.

Add `X86ConfigCacheAccess::RequireFile(userRoot, mapping, original)` as a native-only preflight: capture the approved filename buffer and checked engine-owned root string, require the exact logical-to-physical file identity, recapture both strings to reject changes during validation, then return the captured logical filename for the transaction. No reload, file edit or worker input occurs. The routing transaction must still establish and protect its session route; this is point-in-time validation, not a filesystem lock.

- [x] Real owned native buffers/object/table plus fresh fixture files test correct mapping and invalid location without engine calls; observe behavioral RED.
- [x] Implement composition and verify Win32 behavior/x64 refusal with existing component regressions.

The Win32 fixture built and failed with `Config location preflight is not implemented`. After implementation it passes with an actual native filename buffer, counted user-root object, immutable vtable and existing fixture file. Wrong logical key, wrong original and wrong object type are rejected. Deliberately unusable code-entry descriptors demonstrate this preflight performs no getter/reload invocation. x64 refuses construction of the x86 bindings. The combined reload/readback regression and actual Batman config-access descriptor parse also pass.

All fixture file creation is confined to fresh repository output roots. This proves component composition, not live Batman location or session-route safety. The graphics recipe still must admit the descriptors/executable, bind the protected original, validate the session route and use verified mutation phases.
