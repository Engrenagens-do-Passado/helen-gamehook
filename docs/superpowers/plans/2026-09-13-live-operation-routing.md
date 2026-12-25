# Live Operation Routing Implementation Plan

> Execute inline with executing-plans and test-driven-development. No installation or commit.

**Goal:** Let one retained pack worker invoke several independently prebound native operations, without worker-selected resource authority.

**Architecture:** `LiveProposalRouter` implements the supervisor's existing target interface. Its immutable `LiveProposalBinding` entries map native event IDs to required target references. One `LiveProposalInvocation` captures the selected target and native identity. Begin selects and captures once; Apply consumes first and checks identity; cancellation and any rejected application clear that target's authority. Routing never reads an event ID or resource name from worker output.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, one worker per pack and named native-approved operations.

## Tasks

- [x] Create `LiveProposalRouterTests.cpp` using two real `LiveScalarTarget` instances and native float32 storage. Verify each event changes only its assigned slot, wrong/unknown identity cannot switch targets, overlap and replay fail, cancellation clears the captured target, and invalid results do not retain authority. Observe missing router API before implementation.
- [x] Create `LiveProposalBinding.h`, `LiveProposalInvocation.h`, `LiveProposalRouter.h/.cpp`. Require 1..32 unique nonzero event IDs; required targets outlive router and joined supervisor. Add library and tests to CMake; run x64/Win32 tests.
- [x] Extend the actual `IniWorkerFixture` with both scalar and INI operations through the router in one LPAC worker. Use retained JavaScript state to prove the second event uses the same context. Assert correct native slot/session bytes and unchanged original. Retain cancellation/stale-file tests through routing. Run cross-bitness cases and verify fixture ACL/profile cleanup.

This is native operation dispatch, not a new unrestricted capability. Runtime profile loading still must verify each event/resource grant and pack ownership before constructing these bindings. Graphics engine execution and persistent subtitle transactions remain required.

## Evidence

The test-first build failed on missing `LiveProposalRouter.h`. Both x64 and Win32 production router/real-slot tests subsequently pass, including the exact 32-route limit and 33-route refusal. The fixture's second event returns a value derived from the retained JavaScript call count, and checks the native scalar only after verified completion.

Actual Win32 host/x64 worker reports all Pass with cleanup true: `output/live-router-crossbit-IniRouter-a`, `output/live-router-crossbit-IniCancel-a`, `output/live-router-crossbit-IniStale-a`, `output/live-router-crossbit-Slot-a`. Worker SHA-256 `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`; host SHA-256 `7EC29F2272EEEE594BAD36B60149ECDB7C2CB28650B35168D7BD0BBF8A39AB8E`. The tests verify unchanged original INI bytes and retain scalar regression coverage.

No installed files or commits changed. This checkpoint does not activate live profiles in the DLL.
