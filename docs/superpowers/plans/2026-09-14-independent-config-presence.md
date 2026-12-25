# Independent config presence

Continue the approved independent-menu-read requirement inline using the existing fixed-ABI reader. `ReadAvailableField` returns an explicit absent optional only when the native getter reports no entry. It must not catch or hide malformed Boolean values, code/receiver failures, or foreign-thread calls. Existing required reads keep throwing on absence. No default values, polling, or retries are introduced.

- [x] Add fixture assertions for missing Boolean/integer entries followed by present values, present zero, invalid Boolean, replaced receiver and foreign-thread refusal; observe missing API compile failure.
- [x] Refactor the private getter result to optional, keep a required-value wrapper for existing callers, and expose declared optional reads.
- [x] Run reader and reload fixtures on Win32/x64 and document exact coverage. This is native presence handling, not completed menu publication or game integration.

Files: `tools/HelenScriptRuntime/X86ConfigCacheReader.h/.cpp`, `X86ConfigCacheReaderTests.cpp`.

Evidence: initial Win32 compile failed on the absent `ReadAvailableField` member. Final Win32/x64 Release reader and reload tests passed. Win32 tests exercise actual fixture getters; x64 tests retain explicit architecture refusal. Added cases prove that missing-plus-replaced-cache throws rather than becoming ordinary absence, and invalid code bindings never enter a getter through the optional API. An x64 unreachable-code diagnostic exposed the required wrapper's always-throwing callee; explicit platform refusal fixed it with `/W4 /WX` retained. `git diff --check` passed.
