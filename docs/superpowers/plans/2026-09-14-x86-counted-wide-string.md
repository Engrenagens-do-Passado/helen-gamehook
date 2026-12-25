# Engine-owned counted UTF-16 buffer

Continue the migration inline. The user-root source is an x86 object containing a pointer/count/capacity string at offset 8. Implement its reusable bounded reader separately from the required object/vtable authority checks; do not activate it without those checks.

Descriptor: `{owner:{rva}, vtable, dataOffset, maximumCount}`; the required vtable was integrated by the subsequent vtable-binding plan. Offset is aligned 4..4096; maximumCount is 2..32768. Capture the required owner, validate its vtable, read the 12-byte header, require nonnull data, count 2..maximumCount and capacity >= count, read count UTF-16 units from readable non-executable storage, require exactly a final terminator with no premature NUL, then recheck owner/header/vtable identity. No writes or pointer exposure. Recipe must exclude concurrent mutation/destruction and admit executable/type authority; comparisons do not solve address reuse.

- [x] Fixture valid Unicode, length/capacity/pointer/termination failures and wrong-thread refusal; observe behavioral RED.
- [x] Implement bounded read, run Win32/x64 tests, and record the Batman string layout while keeping required vtable validation explicitly outstanding.

The compiled fixture first failed with `Counted string capture is not implemented`. Release Win32 now exercises real owned object/buffer memory, Unicode, null/inaccessible pointers, small/oversized/negative counts, insufficient/negative capacity, premature/missing terminators and wrong-thread rejection. x64 rejects the x86 owner binding before capture. The reader rechecks owner/header but no concurrent-lifetime safety is claimed; native owner-thread exclusion remains mandatory.

`user-root-string.json` records the legacy manager slot RVA 0x22667C0 (36071360), string header offset 8 and maximum count 32768. The subsequent vtable-binding work added the legacy table and three method checks as required data. Executable admission and graphics/session-route composition remain incomplete. No game memory, installation or user files were accessed.
