# Live menu hook admission implementation plan

> Use executing-plans inline on main. No installation or commit.

**Goal:** Refuse a menu diversion without independently approved live ownership, then verify the actual shared inline patch route.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

Native hook metadata gains optional `requiresLiveInterface`, a strict nonempty lowercase identifier. Declared module-export relocations to reserved `HelenMenuDispatch` / `@HelenMenuDispatch@24` require this field. The pack must declare that interface and exactly one live profile request; the installed profile must approve its menu before workers start. All workers must become ready before the existing hook installer runs. Shared recipe equivalence includes this dependency. This does not sandbox arbitrary native machine code: native pack blobs remain trusted executable assets.

- [x] Add real loader rejection for a menu-export relocation without a dependency; observe missing enforcement.
- [x] Parse and validate dependency in pack selection and live profile binding, including programmatic definitions and shared equivalence. Test missing/mismatched declarations and malformed identifiers.
- [x] Add an x86 naked neutral vtable diversion probe to the real host and first observe that unpatched calls do not reach approved menu dispatch.
- [x] Stage a shared inline blob with the same EDX diversion mechanism as the existing game hook, using only fixture RVAs and the generic export. Verify single and two-pack callbacks through the actual installed patch, not a direct export call.
- [x] Test missing installed menu approval rejects activation before patches/workers, run full native/Win32/x64 metadata regressions and record exact cleanup/provenance.

Verified reports: `output/dll-inline-menu-unapproved-final-a/report.json` and `output/dll-inline-menu-shared-final-a/report.json` both Pass with cleanup true. The refusal fixture checks all seven original call-site bytes; the shared fixture reaches separate sessions through one actual patch. Runtime SHA-256 `7C192838B5597C47D5BE8C619875ED4EF509258832E008E522B9C5CD66826053`; final host `DFE7DEC5649B578C7E282F5D12651A154FDC762793153CB738EDE1443BECDA21`. Loader tests passed Win32/x64 in `output/menu-hook-admission-final-{win32,x64}-a`; full live-enabled native suite passed. Earlier red fixtures: `output/menu-hook-admission-red-a` and `output/dll-inline-menu-red-a`.

Actual Batman frontend integration, status/cancellation, graphics extraction and all-pack packaging remain required. Passing the neutral inline fixture is not manual game parity.
