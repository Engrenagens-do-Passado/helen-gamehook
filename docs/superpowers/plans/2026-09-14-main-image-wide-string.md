# Pack-declared engine filename buffer

Continue the migration inline; do not touch the installed game.

`MainImageWideStringBinding` parses exactly `{rva, capacity}` with nonzero uint32 RVA and capacity 2..32768 UTF-16 code units. Capture is owner-thread-only, validates the full declared extent in readable non-executable main-image memory, copies it with ReadProcessMemory and requires a nonempty terminated string. No pointer chasing, filename fallback, string normalization or memory writes. The enclosing recipe remains responsible for executable identity, buffer lifetime/synchronization and file authority. Add this binding as a required filename role to the composed config access descriptor.

- [x] Test actual owned image buffers, empty/unterminated strings, invalid ranges/schema and owner-thread refusal; observe behavioral RED.
- [x] Implement, integrate the filename into config-access composition and run Win32/x64 fixtures.
- [x] Record Batman's existing filename RVA/capacity and parse the actual pack descriptor without reading game memory.

The fixture first failed with `Wide string capture is not implemented`; the composition then rejected the new sixth role until its parser was updated. Release tests pass on Win32 and x64 for wide-string capture; config composition passes on Win32 and refuses x64. Tests cover Unicode, fresh capture after buffer changes, boundary termination, empty/unterminated buffers, executable-storage refusal, invalid ranges/schema and foreign-thread access.

The config descriptor now requires `filename: {rva:36106368, capacity:1024}`, preserving legacy VA 0x266F080 minus image base 0x400000 and its 1024-code-unit bound. The Win32 native parser accepts the actual artifact without resolving game addresses. The composed fixture captures its declared filename before read/reload/readback. Reader/pointer/code/reload regressions pass.

The graphics recipe still needs to authorize the captured filename against the session overlay and exclude concurrent buffer writes. No installed file or live game memory was touched.
