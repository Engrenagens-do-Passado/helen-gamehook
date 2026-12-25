# Live DLL activation

Execute inline on main under the approved migration design. No installation or commit.

## Design

Use the existing unpublished executable-entry handoff as the trusted lifecycle and native producer thread. Load and start all prepared sessions before exposing native callbacks. Native callback exports select only already prepared profile/event names and bounded numeric payloads; no script-chosen resource authority, waits, polling or implicit thread rebinding. Keep the opt-in separate from startup-only shipping behavior.

Before publication, an RAII owner joins workers on initialization failure outside loader lock. Successful runtime publication is process-lifetime, like the existing installed hooks: pin the DLL and retain the live owner without running a joining destructor in DllMain. The OS-owned kill-on-close jobs retire workers when the process exits. Completion callbacks remain on the trusted producer. Game-specific GFx binding and initial saved-state execution remain subsequent integration work.

## Tasks

- [x] Add an actual proxy/DLL host test for live exports, native slot hook publication, wrong-thread refusal and completion correlation; observe missing activation/export failure.
- [x] Add a generic live runtime aggregate that prepares validated pack sessions and exposes bounded native dispatch/completion access.
- [x] Wire explicit live opt-in compilation, entry-thread activation, rollback and process-lifetime publication into the DLL. Default builds retain explicit rejection.
- [x] Stage a fresh neutral fixture, install only temporary approval/copied worker permissions, and run the actual DLL chain with the x64 worker. Verify original/redirected files and cleanup.
- [x] Run startup-only/full-native regressions and record remaining Batman integration gates.

## Verified checkpoint

- Test-first real host failure: `REAL_RUNTIME_LIVE_FAILURE: Real DLL live callback exports are missing` against the startup-only DLL.
- Final actual Win32 proxy/DLL + x64 LPAC worker cases: `output/live-dll-neutral-{Valid,WrongHash,ForeignPack,BadSource}-c/report.json`. All Pass, cleanup true. Valid checks entry-before-CRT readiness, live hook scale 4, session-only INI bytes, unknown profile/event, numeric/pointer/count bounds, foreign-thread refusal, completion correlation and undersized-buffer preservation. Rejection cases verify the matching native reason, unpublished hook and unavailable native callback owner.
- Final runtime SHA-256: `1986605EA686535B3237147FFAE7EA134F1CC4DC2D9635787A0B21F5E24F70DF`.
- Host SHA-256: `838AE262454A0D9ED84A2AC25AACC134ECA2C4D0872A9FB2BCD758C65F39BEBD`.
- Worker SHA-256: `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`.
- Normal-account process inspection after the final cases found no worker from the exact neutral DLL fixture path prefix. The sandbox account's earlier CIM read was denied; it was not used as cleanup evidence.
- Startup-only explicit refusal: `output/live-dll-unavailable-a/report.json`, Pass and cleanup true, runtime SHA-256 `8CB8CC3140FF13A2996449AAC3491E2D8BEFC551AEB4E78CE4D0086BE1568569`.
- Fresh startup regression: `output/live-dll-startup-regression-a`, actual subtitle hook scale 4 across two installation/runtime/removal cycles, ten unsafe receipt refusals and byte-preserved receipt history. No installed game files were used as outputs.
- Rebuilt full Win32 native suite passes with startup-only and live opt-in configurations. Final live refactor was followed by another full native PASS and the four final DLL cases above.

## Remaining full-migration work

This verifies generic DLL activation, not Batman menu parity. The native ABI is a bounded entry-thread bridge; the actual Batman GFx adapter, initialization/saved-state event, persistent subtitle transaction, texture/menu integration and native graphics recipe extraction remain. No runtime callback polls or waits for the worker; fixture waits are harness-only. Process-lifetime worker ownership is intentional and uses the pinned DLL/OS job lifetime, not joining destructors inside DllMain. No release zip, commit or game installation was performed.
