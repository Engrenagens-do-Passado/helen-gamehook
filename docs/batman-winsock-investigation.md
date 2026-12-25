# Batman migration Winsock investigation

## API-call trace - 2026-09-21

The failing registry call inside WSAStartup is now observed. The opt-in matched
x64 trace at `output/migration-winsock-calls-20260921-b/stderr.txt` records:

```text
WINSOCK_STARTUP_ENTER version=0x202
WINSOCK_REGISTRY_ENTER NtOpenKeyEx access=0x2000000 root=0x0
WINSOCK_REGISTRY_PATH \REGISTRY\MACHINE
WINSOCK_REGISTRY_RETURN ntstatus=0xc0000022
WINSOCK_STARTUP_RETURN result=10107
WINSOCK_TRACE_EXIT code=0x4000277b
```

The full raw entry also records the caller address. Windows refuses the machine
registry root open with MAXIMUM_ALLOWED during WSAStartup, before the fixture
can create a socket or attempt connect. This supersedes the earlier conclusion
that no failing internal call was identified. It does not observe the specific
WinSock2 catalog subkey being opened: the denied path is the machine hive root.
It also does not establish that removing this denial would make startup succeed.

No capabilities, ACL grants, loopback exemptions or networking settings changed.
The strict runner remains Fail/verified=false for this diagnostic because stderr
contains the trace; cleanup is recovered=true. This is diagnosis, not a passing
network connection proof. The untraced security gate remains required.

The trace supervisor SHA256 is
`9D6A562FA0788F0019C67191EE0156D26818A903E53BC08266C1A2F7FE6C45E2`;
the worker SHA256 is
`BD8560815B4DE862B4EAE0D090DC83B2A6A8973AEB9078CF8D3978F0C6B66C58`.
The observed system ws2_32.dll SHA256 is
`535D7A8336DDBAE77B1F2C68339E5E7DBEB5F06445D6E42B19C794EF0E26F6A3`.

Use `HELEN_PROOF_WINSOCK_CALL_TRACE=1` with Hostile, WorkerPlatform=x64,
SupervisorPlatform=x64 through Invoke-BatmanConsoleTool.ps1 and a fresh output
directory. WorkerWinsockTrace validates loaded system image paths/headers,
uses hardware execution breakpoints, and bounds capture to five seconds.
It observes only the initial thread and the two named registry-open APIs during
WSAStartup; other threads and system calls are outside coverage. It preserves API
inputs/results and never patches instructions. Errors terminate its owned worker.
An explicit fixture debug event immediately before WSAStartup arms the trace.
The first attempt, `migration-winsock-calls-20260921-a`, armed during DLL loading
and missed startup; it correctly fails as incomplete and has recovered cleanup.

The remaining gate is connection-level verification under the unchanged
no-capability policy. Do not relabel startup denial as connect denial, grant
registryRead to make the test run, or claim full migration acceptance from this
diagnosis. The prior catalog-only findings below remain historical evidence.

Native API references: [registry open arguments and status](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-zwopenkey),
[processor context updates](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-setthreadcontext),
and [STATUS_ACCESS_DENIED](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-samr/7440cfac-6052-4925-84e4-c32e417de300).
The initial Win32 regression build at `migration-winsock-clean-20260921-a`
stopped before fixture execution on C4127 (constant conditional), treated as an
error by C2220. The architecture check now uses an explicit compile-time branch;
warnings-as-errors remain enabled. No profiles/workers were created by that
build-only failure.

Final normal-path verification is `output/migration-winsock-clean-20260921-b`:
twelve hostile denials pass, the Winsock scenario remains Blocked at WSAStartup
10107, run.json reports verified=true, stderr is empty, and cleanup is recovered.
The build log has no compiler warning/error matches. Supervisor SHA256:
`F5EE219B5B0BCFB32AAF974574CFEF96BF01AC2D42BE281B3A35D78262AD1060`;
worker SHA256:
`72EE90C60008889A4396340F293EFDDC5C99C0F232FCB6FA6467F4B3C8CA64C1`.
Strict result-validation regressions pass. Both new trace runs and this clean
run restore exact worker SDDL and leave no journal-owned process, profile mapping
or package folder. The installed game DLL still matches 291EB948...; production
binaries, machine-local approvals and the pinned interpreter were not changed.

## Current evidence - 2026-09-21

The security gate remains open. The fresh Win32-supervisor/x64-worker run at
`output/migration-network-20260921-a` reports `Blocked`, `verified=true`, and
`recovered=true`. Twelve hostile operations are denied with successful trusted
controls, including native IPv4/IPv6 TCP/UDP endpoint opens. The loopback control
connects, but the restricted worker fails at WSAStartup with 10107 before connect.
This run used the beatriz account; it does not certify Helena's account state.

The matched-x64 diagnostic run at `output/migration-network-trace-20260921-a`
loads ws2_32.dll and reaches the typed Winsock setup failure. It is intentionally
not a clean acceptance result: diagnostic stderr makes the runner report Fail,
verified=false. Cleanup succeeds. Loader tracing does not identify the failing
internal system call.

The fixture-only catalog probe at `output/migration-network-catalog-20260921-a`
records `WINSOCK_CATALOG_READ positive_control=0 restricted=5` in stderr.txt.
It attempts RegOpenKeyExW with KEY_READ on
`HKLM\SYSTEM\CurrentControlSet\Services\WinSock2\Parameters`, closing a successful
handle through RAII. It changes no registry values, ACLs, or worker capabilities.
The subsequent network probe still reports WSAStartup 10107; the debugger records
exit 0x4000277b, the fixture's tagged setup failure. This traced run also remains
Fail/verified=false with recovered=true. Per-run artifacts.json pins both EXEs.
The fresh diagnostic build log contains no compiler warning/error matches.

The catalog probe is opt-in through HELEN_PROOF_NETWORK_TRACE with matched x64
supervisor/worker architectures. It runs as a separate worker before the traced
network worker; it does not establish causality inside WSAStartup. The existing
network acceptance criteria and strict report validator are unchanged.
Test-ResultValidation.ps1 passes after the diagnostic addition.

The post-change clean run at `output/migration-network-final-20260921-a`
again reports Blocked/verified=true with empty stderr and recovered=true.
Its Win32 supervisor SHA256 is
`A511FF446074C6B15E0C5115056EF1A84C225EB8AD4525EFB2F3F8B75C137C50`;
its x64 worker SHA256 is
`DF601836588C5399A00F80500375853903EACFB37851E634819EA20ED2532B43`.
This final fresh build also has no compiler warning/error matches. Read-only
checks across all four new runs confirm exact original worker SDDL restoration,
no journal-owned live worker, and no journal-owned profile mapping/package folder.
The protected installed DLL remains 291EB948648580BF1433E64A29F3659D4F0236E8175266A53B694933EF0812DC.

## Earlier interpretation (superseded by the API-call trace)

Registry denial is measured; its role in WSAStartup's failure is a hypothesis.
Microsoft documents explicit registry capability requirements for LPAC and lists
catalog registry failures among possible causes of WSASYSCALLFAILURE:

- [LPAC access model](https://learn.microsoft.com/en-us/windows/win32/secauthz/implementing-an-appcontainer)
- [Winsock errors](https://learn.microsoft.com/en-us/windows/win32/winsock/windows-sockets-error-codes-2)

The next diagnostic needs an API-call trace identifying the failing call inside
WSAStartup. Loader events and a separate catalog read cannot supply that proof.
Do not add registryRead, network capabilities, loopback exemptions, ACL grants,
or networking resets to force progress. No gate waiver or policy change is made.
Retail visual parity and separately authorized review/commit/handoff remain open.
