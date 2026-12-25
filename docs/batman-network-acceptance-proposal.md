# Proposed network acceptance criteria - review required

Status: proposal only. The current Winsock connection gate remains Blocked.
No acceptance rule is changed by this document. No independent review has been
authorized or performed for this proposal.

## Decision to review

Retain the production LPAC policy with zero capabilities, no inherited handles,
child-process restriction, verified token/job limits and a pinned worker image.
Do not grant registryRead, network capabilities, loopback exemptions, registry
handles or socket handles just to reach a later API in the test.

Ask an independent security reviewer whether the evidence below justifies
replacing the mandatory "Winsock connect returns WSAEACCES" condition with
explicit checks that valid network operations are refused by the unchanged OS
boundary before communication. The original connection diagnostic must remain
separately visible as Blocked at WSAStartup; it must never be renamed as a
successful connect test.

Review authorization alone would not approve that replacement. Any acceptance
change needs a separate explicit decision after the review identifies its
limits and any additional required tests.

## Why the existing test stops

The bounded fixture trace observes WSAStartup(2.2), then NtOpenKeyEx on
the machine registry root with MAXIMUM_ALLOWED, returning STATUS_ACCESS_DENIED.
WSAStartup then returns 10107. No socket creation or connect is reached.

The native probes avoid Winsock initialization and use valid IPv4/IPv6 TCP/UDP
AFD endpoint requests. Trusted positive controls succeed; the restricted worker
is refused with access denied at endpoint creation. This is evidence of denied
socket acquisition, not evidence that connect was executed.

See [the investigation](batman-winsock-investigation.md) for the raw trace,
binary hashes, cleanup and failed diagnostic/build attempts.

## Proposed checks, subject to review

1. Preserve exact launch policy and verify the suspended worker before resume.
   Tests must exercise the actual production launcher source, with independent
   worker hashing and image pinning, as well as the existing proof launcher.
2. Require successful unrestricted controls for each identical native
   IPv4/IPv6 TCP/UDP endpoint request and an explicit restricted access denial.
   Timeouts, malformed requests, missing results and other errors fail.
3. Retain the Winsock loopback connection control and its stage-specific
   restricted outcome. Startup denial stays distinct from socket/connect denial.
4. Verify no host socket/registry handles are inherited or transferred to make
   the test progress. Existing cross-process handle-duplication denials provide
   supplementary evidence, not a universal guarantee.
5. Require exact image/ACL integrity and checked removal of all owned workers
   and profiles. Cleanup failure dominates every otherwise successful result.
6. Keep interpreter/IPC admission, mutation uncertainty, retail visual parity,
   and publication authorization as separate requirements.

## Required independent review

Review the unchanged PreparedWorkerLauncher and PinnedWorkerImage, the native
AFD request encoding and positive controls, fixture descriptor handling, result
validator, recovery owner and the stated threat model. Check whether additional
socket/provider/device paths could invalidate the proposed refusal criteria.

Distinguish executing production launcher source in a standalone test executable
from executing the installed game DLL. The native hostile fixture is neither
the live QuickJS worker nor a live IPC session. Do not infer coverage of those
layers or a general sandbox-security certification.

The reviewer should return concrete findings and one of: recommend the proposed
criteria with explicitly bounded claims; require additional named tests; or
retain the existing gate. They must not change policy, installation, approvals,
acceptance reports or repository commits.

## Out of scope for the requested review authorization

No Batman launch, installation replacement, capability/ACL relaxation, reuse of
machine-local approvals, gate waiver, commit or publication. Retail visual
acceptance remains outstanding regardless of the review's conclusion.
