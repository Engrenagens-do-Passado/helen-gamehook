# Numeric menu dispatch implementation plan

> Use executing-plans inline on main. No install or commit.

**Goal:** Exercise approved menu callbacks through actual numeric records, a native slot and the retained restricted worker.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`.

**Architecture:** `PreparedLivePack::TryDispatchMenu(name, arguments, count, result)` claims only explicitly approved names. Unknown names return false without touching buffers. Owned calls require the producer thread and a ready worker; borrowed argument/result spans must match the selected pack layout. Read callbacks have zero arguments and load the already initialized atomic native scalar. Submit callbacks decode finite doubles and reuse `TrySubmit` and its existing numeric contracts. The numeric result is the submission status, not worker completion. No synchronous worker wait or file read occurs here.

Validate result ownership in a bounded temporary record before any enqueue, then copy the encoded numeric result back. Managed result tags, malformed records, excess count and wrong-thread/lifecycle calls fail before side effects. The temporary copy preserves opaque engine bytes. Native completion consumption remains the existing API; UI status/cancellation and the actual x86 forwarding hook are subsequent required integration pieces.

- [x] Add menu approval and a neutral pack layout to the real prepared LPAC fixture; add record-based reads and all six subtitle changes to the test harness. Verify a non-dispatching stub fails at the first owned callback.
- [x] Implement the bounded dispatcher in PreparedLivePack and include generic codec sources in its CMake dependency. Retain the validated immutable pack layout and required runtime store for the session lifetime.
- [x] Test unknown names, wrong arity/tags/result ownership, worker-independent reads, wrong-thread refusal, exact submission status and real persistent/scalar publication before completion.
- [x] Run actual prepared Win32/x64 host fixtures with the pinned x64 LPAC worker and cleanup receipts. Run production native regression tests; document remaining game integration gates.

## Verification checkpoint

`output/prepared-menu-red-a/stderr.txt` reports the expected failure with the non-dispatching implementation: `Prepared menu did not dispatch its approved immediate read`. The final implementations pass in `output/prepared-menu-final-win32-a/report.json` and `output/prepared-menu-final-x64-a/report.json`, both with `cleanup: true`. These are real LPAC runs, not a mocked transport. Their worker hash is `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`; freshly compiled policy source hash is `3CEEB2271882375D6A59808CA8C69944D94731EC77D49FA79C838832643C2292`.

Both fixtures decode saved scale 2 before any menu submission, reject malformed/managed records and foreign-thread calls without output changes, then persist and read all six scales through actual records. The unchanged native ticket sequence additionally catches accidental enqueue by rejected calls or scalar reads. The harness alone waits for completions; menu reads copy atomic native state. The full rebuilt Win32 native suite also passes, including the production file-routing hook child. A Windows macro collision in a constructor parameter was resolved by renaming the parameter; no runtime workaround was introduced.

The dispatcher is not yet an engine hook. Required next work: immutable cross-profile callback-name ownership, generic x86 vtable forwarding export and neutral actual-DLL callback fixture, menu-context status/cancellation, shared hook ownership, then Batman menu assets/pack integration. No installed game changes or commit.
