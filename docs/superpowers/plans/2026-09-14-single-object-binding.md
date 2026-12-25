# Single-object native array binding

## Typed payload capture follow-up

`X86VtableBinding::Capture(object, byteSize)` now copies 4..65536 bytes only from one complete ordinary readable region, checking the source vtable before/after and the copied header. Owned tests first failed on the missing method, then passed full-byte capture, invalid lengths, wrong type, and a real reserved-page boundary case: a four-byte object at the end of a committed page is accepted, an eight-byte read into the inaccessible next page is refused. Win32/x64 suites pass; x64 retains ABI refusal. No methods are invoked and caller-owned thread/lifetime exclusion remains required.

Batman `viewport-primary-vtable.json` declares table RVA 30589960 and slot +4 method RVA 11243984 (VA EB91D0). `viewport-secondary-vtable.json` declares table RVA 30589824 and slot +0 method RVA 11251376 (VA EBAEB0); this table belongs to the object's secondary subobject at +4. Both pointer values were read offline from executable bytes whose SHA-256 is `4DAC1F5E2AC6710B7378FDCE74601F616F4753E3756CB5FDA63C7519CC2EB028`, from read-only initialized-data sections (flags 40000040). Both actual declarations pass native Win32 parsing without resolving game addresses. The first offline query had a PowerShell array-expression error; the corrected explicit-RVA query produced the recorded values.

These additions are not an activated viewport recipe. Window/process/thread checks, live renderer/device observations, supported target validation and reset sequencing remain required.

The migration's viewport path stores an array data pointer and a separate signed count. `X86SingleObjectBinding` composes existing main-image pointer/count bindings, requiring exactly one object before dereferencing array storage and recapturing count, data pointer and element identity. It reads only a complete four-byte ordinary-data pointer and returns its required nonnull object only to native callers. No engine call, write or script pointer capability is added.

- [x] Owned tests first failed compilation on the missing header.
- [x] Add exact bounded `dataRva`/`countRva` parsing with distinct aligned DWORD slots; construction performs no engine reads and refuses x64 pointer ABI.
- [x] Test real indirect capture, original-owner checks, zero/negative/multiple count refusal, null/unreadable element, missing array, uninitialized engine, foreign thread and malformed declarations.
- [x] Build and run Win32/x64 suites. Correct the fixture's mixed nullptr/void-pointer initializer to an explicit typed array before passing verification.
- [x] Add Batman `viewport-owner.json`, preserving legacy VAs 0x26CCAB0/0x26CCAB4 as RVAs 36489904/36489908. The actual artifact parses through the Win32 fixture without resolving game addresses.

Files: `tools/HelenScriptRuntime/X86SingleObjectBinding.h/.cpp`, `X86SingleObjectBindingTests.cpp`, CMake target, and `games/HelenBatmanAA/scripts/live-graphics/viewport-owner.json`.

Remaining: viewport vtable/secondary-vtable identity, complete field extents, HWND/process/thread checks, idle flags, renderer/device/presentation consistency, target support, reset invocation and full owner transaction activation. This resolver alone does not prove object type or lifetime, exclude destruction/ABA, or authorize resize. All checks are point-in-time under the enclosing owner thread's lifetime exclusion; no polling or installation occurred.
