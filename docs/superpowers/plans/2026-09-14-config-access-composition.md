# Pack-declared config access composition

Continue approved migration inline, without installation or commit.

Compose the fixed reader and reload adapters from one exact native-only JSON descriptor: cache, filename, getBoolean, getInteger, findFile, readFile. The filename role was added by the subsequent bounded wide-string integration. Each nested binding retains its strict existing schema. Parsing must not resolve or invoke the engine; the enclosing approved recipe supplies executable/filename authority and thread/lifetime guarantees. Unknown or missing roles fail, not defaults.

- [x] Add an integration fixture that parses actual JSON, reads owned cache state, reloads it and observes changed state through the real reader. Observe failing unimplemented parse.
- [x] Implement composition and reject malformed descriptors; test Win32 and x64 refusal.
- [x] Add Batman-owned descriptor matching the already recorded entry points/cache slot; validate with the actual native parser without resolving game addresses in a fixture process.

Evidence: Win32 initially built but exited 1 with `Config access parsing is not implemented`. After implementation, the composition fixture reads integer 3/Boolean false, reloads its owned cache and reads integer 9/Boolean true. It rejects missing/unknown roles, invalid root and oversized documents. Win32 and x64 Release targets pass (x64 proves rejection, not support); reader, pointer and code-binding regressions also pass. These native fixtures do not exercise real engine file I/O or the session overlay.

`config-access.json` was compared member-by-member against all four corresponding entries in `engine-entrypoints.json` and the cache slot descriptor. The actual Win32 native parser accepts the artifact via `HelenX86ConfigCacheReloadTests.exe games/HelenBatmanAA/scripts/live-graphics/config-access.json`, reporting `CONFIG_ACCESS_CANDIDATE_PARSE_PASS`. Candidate parsing never resolves the game's addresses in the unrelated fixture process.

The graphics owner-transaction factory still needs to admit and consume this descriptor together with executable, filename, field, payload and rendering authority. The component is not an activated graphics pack and the installed game remains unchanged.
