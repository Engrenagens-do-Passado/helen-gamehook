# Bound Live Pack Implementation Plan

> Execute inline, tests first, using executing-plans. No installation or commit.

**Goal:** Resolve every installed live-profile grant against its requesting pack and actual native resources before worker launch.

**Architecture:** `BoundLivePack::Create(profile, pack, values, routeResolver, routing)` checks exact profile/pack/build identity and exclusive live lifecycle. Scalar grants require exactly one matching float32 declaration in that pack and an existing in-range native slot. INI grants require that pack's declared redirected-read/write route; `FileWriteRouteResolver` resolves its original path, which must match the active routing service by ID and file identity. The returned owner retains overlay publishers, native targets and their router in dependency order, plus immutable profile metadata. Factory failure publishes nothing and changes no slot/file.

**Spec:** `docs/superpowers/specs/2026-09-13-batman-pack-migration-design.md`, resource ownership and independent host approval.

## Work

- [x] Add real-slot/file tests for successful parsed mixed-profile binding and application, exact callback lookup, foreign pack/build/profile refusal, undeclared-but-existing slot refusal, wrong slot type, missing or original-read route refusal, and same route ID pointing to a different existing file. Every rejected bind preserves original/session bytes and scalar value.
- [x] Observe missing `BoundLivePack` API, then create `BoundLivePack.h/.cpp`. Use a factory so constructors only retain fully resolved objects; no worker, hook or mutation is started during binding. Routing may be absent only for profiles without INI grants.
- [x] Build/run x64 and Win32 tests through the actual parsed grants and native targets, using the existing route resolver rather than a second path policy.
- [x] Extend actual restricted-worker fixtures to use `BoundLivePack` for their profile/target mapping and contracts. Verify the same mixed-operation, cancellation and stale-baseline outcomes, with checked temporary profile/ACL cleanup.

Loader source/profile pinning, retained worker lifetime and native menu activation are the next integration boundary. This factory does not grant authority from untrusted pack names alone: its input profile must come from the separate approved installation, and its pack must come from the validated active pack set.

## Evidence

The first build failed on missing `BoundLivePack.h`. Both x64 and Win32 `HelenBoundLivePackTests.exe` now report `BOUND_LIVE_PACK_PASS`. Expanded checks cover duplicate declarations, mixed startup lifecycle, actual original-read routing policy, and successful scalar-only binding without an unrelated routing owner.

Actual Win32 host/x64 restricted worker: `output/bound-pack-crossbit-IniRouter-a`, `output/bound-pack-crossbit-IniCancel-a`, `output/bound-pack-crossbit-IniStale-a`, and `output/bound-pack-crossbit-Slot-a` all report Pass and cleanup true. Worker SHA-256 `430C04336AD94B9AC1BA9654C64EA895530A56049504ED1F327E0943FCE8A509`; host SHA-256 `511F080797C523C9A5A92ABA3EC39418CCEF960E20AC798B657DFC0148040272`.

Scope limitation: the fixture parses a synthetic **resource** profile and supplies trusted pack declarations directly. Its worker image and temporary container are separately verified/owned by the fixture harness, not selected from that profile's synthetic launcher fields. Thus this proves parsed grant/resource binding through the real supervisor, not installed-profile loading or a complete neutral fixture pack. Those integration gates remain open. No installed files or commits changed.
