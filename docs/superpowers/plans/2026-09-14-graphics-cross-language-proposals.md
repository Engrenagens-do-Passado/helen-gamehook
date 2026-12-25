# Compiled graphics policy to native field validation

Compile the actual TypeScript entry into a fresh output directory. Extend its existing development tests to optionally write actual callback proposals alongside independent literal expected INI edits. Feed those fixtures into the actual native field-artifact test, using `config-fields.json` and `FullStateIniProposal`. Cover no-op plus each supported menu field, including derived DetailMode and inverted spherical-harmonic encoding. No worker/LPAC or game execution claim: Node is a development test runner only.

- [x] Generate real callback fixtures from a fresh compiler output and observe native fixture-format support missing.
- [x] Consume the fixtures natively and require exact edits on Win32/x64; preserve all previous handler/field tests.

Fresh verification: `output/graphics-cross-language-efaf383eabe342568359557254c4eeba/`. The compiled callback passed its existing tests and emitted 14 cases. Both Release native architectures printed `BATMAN_COMPILED_PROPOSALS_NATIVE_PASS` and `BATMAN_CONFIG_FIELDS_PASS`, with exit code zero. Before fixture-format support, the native executable rejected the additional fixture argument.

- Compiled handler SHA-256: `B8A46C8AA3A3583810BD4D2812BCB7EE3D13FD6F697CB96B0A9DA9B434F0B9C4`.
- Proposal fixture SHA-256: `0F187A7CEBCC0BDF51AEE0262385A25BB3AAE5FADDF56258E71D47632A5CF402`.

This proves callback-to-native INI edit agreement for these cases, not LPAC transport, game-thread execution, file staging, or graphics application. No installed files were changed.

The Win32 Release `HelenGameHook.vcxproj` build also completed with both `HelenStartupScripts=true` and `HelenLiveScripts=true`, rebuilding the affected shared INI/profile sources and linking the repository DLL. This is a compile/link regression check, not activation of the graphics recipe. `git -c core.safecrlf=false diff --check` passed.
