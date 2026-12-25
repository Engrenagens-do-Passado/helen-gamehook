# Config engine-thread authority

Require the existing `MainImageThreadBinding` in both cache adapters. Keep constructors parse-only for offline descriptor validation. Before each getter/find/read and after each returned engine call, require initialized native thread identity. A failed identity check is never treated as an absent field. `X86ConfigCacheAccess` adds one mandatory `ownerThread` role; no old-schema fallback.

- [x] Add owned DWORD thread fixtures and tests for disabled initialization before getters/reload and after find; observe missing constructor/API failure.
- [x] Store required native thread bindings, add checks, parse the seventh access role and update the Batman artifact and owned composition fixtures.
- [x] Build/run Win32/x64 reader/reload/location regressions and actual access parsing; record evidence. Installed game and production activation remain unchanged.

Evidence: initial reader fixture compilation failed because the required four-argument constructor did not exist. Final Release reader, reload and location tests pass on Win32/x64. Win32 additionally parses the actual updated `config-access.json` without invoking game addresses. Tests cover initialization loss before calls, inside find (read never invoked), inside read (mutation occurs but success refused), and inside an absent getter (error is not hidden as absence). Artifact SHA-256: `0C38F4221322284415D207608DC66ACC3169578D50C6B0BA26BDCF3DF86F025A`. `git diff --check` passed.
