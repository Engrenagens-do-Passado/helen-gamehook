# Session payload application sequence

`X86SessionPayloadApply` composes the settings portion of the graphics transaction: identity-bound session/cache access, complete payload copy validation, pre-reload guards, fixed reload, selected cache readback, reload guards, conditional owner-scalar update, no-save payload Apply, synchronous rendering flush and payload/mirror/scalar/original readback. It does not stage files itself, perform a display operation or publish success. Its caller must use the existing sticky mutation boundary after session staging and retain engine lifetime/thread ownership.

Construction validates scalar/payload field roles and both guard lists without native reads. Guard fields must exist; duplicate payload IDs or case-insensitive cache keys are rejected before use. Readiness validates target domains, exact selected-copy equality including unselected bytes, settings control, original/cache identity and cache/payload equalities. Scalar mutation requires its approved selected bit and conditional-write readiness. Post-reload guards compare against the incoming payload before scalar or stock Apply, supporting the display-tuple checks that suppress nested stock resize.

The field index, payload mask and guards are explicit native constructor inputs. The pending recipe factory must admit these from pack policy; Batman offsets/field indices/INI names are not compiled into the class.

## Evidence

The fixture first failed for the missing service header, then passed in `output/session-payload-composition-a`. Expanded guard/mirror failure cases passed in `output/session-payload-composition-b`. Duplicate reload-guard construction failed the new test in `output/session-payload-composition-c`; after early validation was implemented, the fixture passed in `output/session-payload-composition-d`. Final Apply-before-flush ordering checks passed in `output/session-payload-composition-e`, reporting `X86_SESSION_CONFIG_PASS`. `git diff --check` passed.

The Win32 test uses real compiled fixed ABIs, repository-owned files/main-image storage, and a two-integer payload with an unselected readonly guard. It proves readiness performs no mutation, altered unselected bytes are refused, reload reads the actual session copy, and the Apply callee sees updated cache/scalar values with save=0. Exactly one Apply precedes its flush; full payload and independent mirror/scalar readback follow. An incompatible unselected cache guard introduced by reload stops before scalar mutation or Apply entry. Mirror corruption causes failure after Apply/flush. Existing session tests continue to cover original-byte preservation and sticky transaction failure/no retry.

Fixture-owned state is explicitly restored between independent injected failures; production has no retry or recovery fallback. No game, installed files or user configurations were changed. Nothing committed.

## Remaining integration

Assemble the complete graphics transaction using fresh capture/request validation, this settings phase, post-effects viewport/renderer identity and unchanged-display checks, one explicit resize/refresh, final readback and verified publication. Capability checks, policy admission, normal DLL factory/engine pump and nonfatal failure reporting remain incomplete. These fixtures do not prove migration completion or in-game parity.
