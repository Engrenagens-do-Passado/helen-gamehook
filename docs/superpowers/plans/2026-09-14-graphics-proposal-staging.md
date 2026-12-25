# Graphics proposal staging integration

Exercise the actual TypeScript-generated proposal cases through `FullStateIniProposal` and `SessionIniOverlay`, using the real Batman field artifact. Extend `ConfigFieldsTests.cpp` with an optional fresh output directory argument. Keep all writes inside that fixture directory, never the installed game.

- [x] Observe the existing test refuse the unsupported fourth argument.
- [x] For each of the 14 cases, create a fresh route from literal baseline INI bytes, capture the native snapshot, validate the proposal, and stage its edits. Build expected complete bytes from the independent fixture expectations; require original bytes unchanged, session bytes exact, and original snapshot verification successful.
- [x] Rebuild and run Win32/x64 with fresh output directories; retain existing field/proposal tests and record limitations.

Verification outputs: `output/graphics-staging-7217eabd750e4267a1afc1c2839b9ad4` (Win32), `output/graphics-staging-b9a3e0baa61d41f299320f0841da905a` (x64). Both printed native-proposal, session-staging and config-field PASS markers and exited zero. Complete output bytes retain comments and unrelated settings. An initial fixture root calculation omitted one parent traversal; corrected before any fixture files were created.

This covers proposal-to-session-file composition only. It does not establish engine reload, renderer effects, menu publication, or isolated-worker execution. Those remain requirements of the full migration.
