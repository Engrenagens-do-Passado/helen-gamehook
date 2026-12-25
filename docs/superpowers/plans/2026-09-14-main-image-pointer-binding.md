# Native x86 pointer-slot binding

Continue the approved migration inline, leaving the game installation unchanged.

The config getters need the engine-owned cache pointer from an approved main-image slot. Add a bounded `{rva}` descriptor for a four-byte x86 slot, not a worker-visible address API. Capture validates complete readable main-image storage, uses ReadProcessMemory, rejects null, and checks that the receiver begins in committed readable non-executable memory. RequireSame re-reads the slot and rejects replacement. Only the construction thread may access it; x64 refuses the ABI. The trusted enclosing recipe remains responsible for executable identity, receiver type and engine lifetime exclusion. Memory readability does not prove object validity or prevent concurrent destruction.

- [x] Tests: owned main-image slot and heap receiver, null, replaced, inaccessible receiver, wrong thread, invalid RVAs/schema and x64 refusal.
- [x] Implement, run Win32/x64 tests and existing config-reader/resolver regressions.
- [x] Record the cache-slot RVA in Batman-owned data, cross-check against the legacy source. Do not claim live integration.

The reader now owns the pointer binding and no longer accepts a raw cache pointer on each read. It checks the slot before invoking the getter and requires the same receiver afterward, before returning the value. The fixture deliberately clears its slot inside the getter to prove that a nominally successful return is rejected after receiver replacement. This is point-in-time identity validation, not synchronization or proof against address reuse.

`config-cache-slot.json` records RVA 36071344 (0x22667B0), derived from the existing backend's VA 0x26667B0 minus preferred image base 0x400000. This data belongs with the exact executable identity in `engine-entrypoints.json`; it is not independent authority or an activated profile. No live game object was read.

Initial fixture build failed on the missing implementation header. After implementation, a missing standard string include in the test was fixed. Both Release architectures pass the pointer fixture; Win32 exercises native reads and x64 proves refusal. The integrated config-reader fixture and code resolver also pass. The graphics recipe, owner-thread hook and actual game integration remain outstanding.
