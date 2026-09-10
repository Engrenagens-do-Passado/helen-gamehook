# Sandbox review remediation

Continue inline on main under Helena's authorization; no repeated go-ahead gates.
Do not touch Batman installation, add broad capabilities, or host JavaScript until
the native boundary and its evidence are ready. Preserve unrelated untracked files.

Use the Astra medium report at `output/sandbox-astra-review-c/review.md` as input,
not as proof that every hypothesis is exploitable. Reproduce each actionable
defect with a failing behavioral test, implement the narrow correction, and run
fresh standalone verification. Keep cleanup failures visible.

1. Require exact native scenario/schema/exit contracts and a final runner report
   written after integrity checks. A runner failure must dominate blocked coverage.
2. Reject retained unexpected privileges, including disabled ones. Verify the
   observed real token. Add observed CPU job limits and bounded hostile CPU tests.
3. Pin executable and parent-directory identities using retained handles; perform
   ACL changes/restoration through the inspected handle and preserve protection
   state. Prove attempted replacement cannot redirect the grant or launch.
4. Assign the job atomically at creation where supported, with no fallback. Keep
   ownership and checked termination through every later failure path.
5. Remove unbounded cancellation from caller-facing deadlines using correctly
   owned pending operations and explicit teardown failure handling; stress blocked
   writes and cancellation races without freeing live buffers.
6. Make timeout cleanup externally owned and exact-target: persist original
   security/resource identities before mutation, preserve evidence, and verify
   profile/process/ACL cleanup after forced supervisor termination.
7. Resolve Winsock setup sufficiently to observe actual network denial without
   granting network capabilities/exemptions, or record the exact remaining gate.
8. Run fresh combined proof and runtime regressions, record all remaining limits,
   then checkpoint only verified changes. Follow-up independent reviews still
   require explicit authorization; do not launch them implicitly.

This plan does not widen the product architecture or authorize elevated games.
The first safe correction is evidence validation so subsequent results cannot
hide missing scenarios or integrity failures.

## Checkpoint evidence

Items 1–6 have corrections and targeted passing regressions. CPU policy also ran
a real bounded multithreaded worker. The original seven findings and the current
limitations are documented in `tools/HelenSandboxProof/README.md`.

Item 7 now includes direct native AFD endpoint-open denials for IPv4/IPv6 TCP/UDP
with successful trusted controls, without Winsock initialization or transmission.
The separate Winsock connection diagnostic remains blocked at startup 10107 and
the aggregate report remains nonzero; its coverage was not silently waived.

Fresh combined evidence is `output/sandbox-remediation-final-a`; forced timeout
recovery is `output/sandbox-forced-cleanup-final-a`; rebuilt shipping runtime
regressions passed at `output/sandbox-remediation-runtime-a`. Additional strict
result-validation tests passed after those builds. No installed game was changed.

Remaining boundaries: incomplete Winsock-connect coverage and x86-worker loader
compatibility, more cancellation/race/inheritance fault combinations, and any
future independent re-review. No JavaScript engine is included in this checkpoint.
