# Main-image settings payload capture

Bind an approved main-image RVA to the existing immutable `Int32PayloadLayout` and required `MainImageThreadBinding`. Capture exactly the layout's bounded byte size from ordinary readable main-image data, checking engine-thread authority before and after. Return owned bytes, not a pointer. Keep edits in copied payloads through the existing layout; no process writes or engine calls in this component.

- [x] Add an owned native buffer fixture proving exact capture, independent copied edits and unchanged source bytes; reject bad ranges/code storage and uninitialized/foreign threads. Observe missing component compilation failure.
- [x] Implement `MainImagePayloadBinding` with exact `{rva}` parsing, main-image/region/read bounds and required thread checks.
- [x] Build/run Win32/x64 tests with existing payload layout regression coverage; add Batman's payload RVA as pack data without activating it.

Evidence: initial compilation failed on the missing binding header. Final Release tests on Win32/x64 printed `PAYLOAD_SOURCE_CANDIDATE_PARSE_PASS`, `MAIN_IMAGE_PAYLOAD_PASS`, and `INT32_PAYLOAD_LAYOUT_PASS`. Candidate parsing combines the actual source and 684-byte layout but never captures game addresses in the fixture process. Source RVA 36440892 preserves legacy VA 0x26C0B3C at preferred base 0x400000. Artifact SHA-256: `2CABF8A423FA7FC206633570F846A5FB2C3946E2926B8BA33B643BC543A2D9BB`. `git diff --check` passed.

This does not yet provide a no-save Apply invocation or prove engine-object lifetime, executable admission, rendering synchronization, or live graphics parity. Capture requires the caller to exclude concurrent payload mutation.

Files: `tools/HelenScriptRuntime/MainImagePayloadBinding.h/.cpp`, `MainImagePayloadBindingTests.cpp`, `tools/HelenScriptEngineEvaluation/CMakeLists.txt`, `games/HelenBatmanAA/scripts/live-graphics/payload-source.json`.
