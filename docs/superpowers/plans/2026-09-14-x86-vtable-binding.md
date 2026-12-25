# Native object vtable binding

Continue migration inline; no installation or commit.

Add a native-only `{rva, entries:[{offset,rva}]}` vtable descriptor. Require compares the object's first x86 word to the declared main-image vtable, then checks 1..16 unique aligned slots against declared main-image read/execute targets. Vtable slots must be wholly read-only image data; targets must be committed read/execute storage in the same main image. No methods are called, no arbitrary module is loaded and no pointers reach the worker. Executable identity and object lifetime exclusion remain recipe obligations.

- [x] Test actual owned vtable/object memory and rejection of wrong table, wrong entries, writable table and malformed schema; observe behavioral RED.
- [x] Implement and verify Win32/x64 behavior, then record the legacy Batman manager table/method requirements outside native code.

The native test first failed with `Vtable verification is not implemented`. Release Win32 then passed against actual owned read-only/writable tables and compiled method addresses, without invoking the methods. x64 rejects the x86 descriptor. The counted-string integration initially rejected the added vtable member, then passed after making it required and checking it before/after capture. A fixture with a valid string but zeroed vtable is rejected.

Batman `user-root-string.json` now includes table RVA 32323520 and method slots 4→1377520, 80→1377264, 84→1392944, derived from the existing backend's exact virtual addresses minus base 0x400000. This preserves the old type checks as data, but the combined descriptor still requires enclosing executable admission, lifetime/thread ownership and session-route integration. No game files or live game memory were changed or read in these fixtures.

Subsequent offline validation: `Test-UserRootBinding.ps1` passes against the supported executable hash 4dac1f5e2ac6710b7378fdce74601f616f4753e3756cb5fda63c7519cc2eb028. It runs the actual Win32 parser on the complete user-root artifact and compares all three little-endian method pointers from a single 88-byte offline table observation. Descriptor hash BEE2214CB0C531BE2375C221F2C88FF89D3EEA3865F2A731A7D8172F0276A513; native fixture hash 0122EAD5868909109A9A8DD0B25251F4322903B38982E77256F2833BA1D5F27E. The executable was read only, not launched, loaded as a library or modified. This adds file evidence, not proof of a live manager object's lifetime or full graphics integration.
