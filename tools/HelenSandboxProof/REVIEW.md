# Native boundary review brief

Helena approved a fresh standalone Codex review using gpt-6-astra at medium,
overriding the usual review model for this run. The review completed on 2026-09-10;
its full report is archived at `docs/superpowers/reviews/2026-09-10-sandbox-astra-medium.md`. The reviewer received
a line-numbered source/requirements/evidence snapshot through stdin after local
read-only CLI commands were blocked. Helena explicitly approved that transfer.
No conversation history was supplied; the reviewer executed no tools or changes.

The review reports seven findings: file/ACL identity races, unchecked launch
cleanup, unbounded cancellation draining, outer-timeout cleanup gaps, retained
disabled privileges, incomplete result validation, and missing CPU constraints.
Corrections and targeted red/green evidence are now documented in the latest
README checkpoint. The corrections have not received an independent re-review;
the review is not a security pass. The report separately lists coverage gaps and
materials absent from the snapshot. The original review request follows below.

## Scope

Review the uncommitted standalone implementation in `tools/HelenSandboxProof/`
and `tests/HelenSandboxProof.Tests/` against:

- `docs/superpowers/specs/2026-09-10-typescript-handlers-design.md`
- `docs/superpowers/plans/2026-09-10-script-sandbox-proof.md`
- repository style and safety instructions in AGENTS.md

Baseline is commit `72ed269`. Ignore unrelated untracked `batma/` and the Batman
windowed-resolution Python cache. There are no shipping runtime modifications.
Read the proof README and implementation directly; prior conversational reasoning
is not needed. Review is read-only; no installation, game launch, ACL changes,
profile creation or test execution without separately scoped authorization.

## Evidence and limits

`output/sandbox-final-proof-a/summary.json` records Protocol/Launch/Bridge passes,
eight controlled native OS denials and network coverage blocked at WSAStartup
10107. Per-suite artifacts include hashes, captured results and empty native
stderr. `output/sandbox-runtime-regression-a` contains the rebuilt runtime tests.
The runner checks unchanged executable hashes and worker-image SDDL after tests.

Only x86 supervisor to x64 worker startup is working on the measured host. The
x86 worker fails with 0xC0000135. No downgrade policy exists. No JavaScript engine,
TypeScript SDK or Batman integration exists; do not judge this as a finished mod
runtime or infer general hostile-code safety from the fixture tests.

## Review priorities

1. Check observed LPAC/token/job guarantees, the native token-attribute ABI and
   fail-closed behavior. Check the read-only linked elevated-token negative and
   its distinction from end-to-end elevated process execution.
2. Check file identity, path/reparse races, temporary exact-SID ACL grants,
   restoration, handle ownership and pre-job failure cleanup. In particular,
   launcher exception cleanup currently does not check TerminateProcess/Wait
   results; determine the required correction and test coverage.
3. Check pipe ACL/mandatory label, desktop namespace, client/server process
   identity, non-impersonation QoS, replay/session gates and wire validation.
4. Check backpressure and lifetime limits. I/O uses deadlines, but cancellation
   drains GetOverlappedResult synchronously; assess whether teardown can exceed
   the intended bound. Sustained queue/cancellation stress is still missing.
5. Assess how to obtain a real network-denial observation without granting
   network access or treating Winsock setup failure as connection denial.
6. Check whether test/report controls can produce false passes or omit required
   scenarios. Check the optional test-only debugger separately; its PEB offsets
   are architecture dependent and it must never reach the shipping hook.

Report concrete findings with file/line evidence, severity, suggested correction
and a bounded validation case. State which prerequisites remain before adding an
interpreter. Passing this review alone must not erase unresolved coverage gaps.
