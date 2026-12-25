# Pack-declared config filename identity

Continue the approved migration inline. Preserve installed files and existing work.

Extract the legacy logical-name/root/original preflight into a game-neutral descriptor `{logicalName, relativePath}`. LogicalName is a bounded exact cache key, never interpreted as a filesystem path. RelativePath is a strict normalized relative file path. Require compares the captured engine key exactly, requires absolute native root/original paths, and checks that root/relativePath and the protected original identify the same existing regular file. It grants no file-write authority and must be combined with the session-route preflight. Reparse/lifetime exclusion remains owned by the routing transaction.

- [x] Test real fresh fixture files, correct mapping, wrong logical names/roots/originals and invalid descriptors; observe behavioral RED.
- [x] Implement generic mapping, run Win32/x64 fixtures and record Batman's data outside the DLL.

Evidence: the fixture built and failed with `Config file identity check is not implemented`, then passed after implementation in Win32 and x64 Release. It uses distinct real files with identical contents to prove identity, not byte equality, determines acceptance. Wrong keys/roots/originals, missing files, directories, relative native paths and malformed/traversing/device descriptors are refused.

`config-file.json` preserves the legacy exact logical key and translated relative path. Both architectures parse that actual artifact and require it to match a fixed Batman-shaped fixture path, reporting `ENGINE_CONFIG_FILE_CANDIDATE_PASS`. Invocation: `HelenEngineConfigFileBindingTests.exe <fresh-repo-output-root> games/HelenBatmanAA/scripts/live-graphics/config-file.json`. All created files are under fresh repository output directories; no installed game or user INI was accessed.

This preflight remains to be composed with the native engine-user-root capture and session route validation in the graphics recipe. It does not replace routing synchronization or independently authorize writes. The old backend stays intact until replacement integration is verified.
