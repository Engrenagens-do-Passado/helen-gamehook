# Graphics restricted-worker integration

Add a `Graphics` case to the existing `Test-LiveWorker.ps1` fixture. Supply the actual fresh compiled graphics entry unchanged, not an injected alternative callback. Use the production LPAC launcher/supervisor and mailbox for no-op plus every supported direct setting, checking exact 16-number proposals and event/ticket/generation identities against literal expectations.

- [x] Add dispatch to a graphics fixture and observe its missing implementation fail compilation.
- [x] Implement 14 owned mailbox exchanges with bounded event contracts; only the test harness waits. Do not add native mutation targets or game calls.
- [x] Build the worker/harness, run the new case with fresh outputs and verify its report plus exact temporary ACL/profile cleanup. Report sandbox or runtime failures honestly; do not substitute Node for this check.

This proves the compiled entry's restricted transport/execution path only, not the complete graphics transaction or full sandbox security audit. Preserve existing test modes and never touch installed Batman files.

## Verified evidence

- Missing-header red build preceded implementation. Both Win32 and x64 integration harnesses now build successfully.
- Actual graphics entry: `output/graphics-dual-projection-0cc72c79f0d94a6d97baaa46a66ad8a7/handler.js`, SHA-256 `B8A46C8AA3A3583810BD4D2812BCB7EE3D13FD6F697CB96B0A9DA9B434F0B9C4`.
- `output/graphics-lpac-x64-d/report.json`: x64 host/x64 worker, Graphics Pass, cleanup true.
- `output/graphics-lpac-crossbit-e/report.json`: intended Win32 host/x64 worker, Graphics Pass, cleanup true. All fourteen literal proposals and their event/ticket/generation identities checked through the production supervisor/mailbox.
- Cross-bitness staged inputs: `output/graphics-crossbit-build-e/live/Release`. Worker SHA-256 `0B4ABB16E7FD5E4320EEC1345D778759D5C74EE1F8038BB7DEE0E85A28A7E3B3`; host SHA-256 `18B4FDECF87CD7E0712C340784F5329C1118A21411352EC67FCEF68E70291612`.
- Regression reports `output/graphics-control-crossbit-f/report.json` (Valid subtitle exchanges and idle lifetime) and `output/graphics-reject-crossbit-f/report.json` (BadInit terminal refusal): both Pass, cleanup true.

## Failed diagnostic runs, not supported-worker evidence

The initial Win32-host/Win32-worker run `graphics-lpac-win32-a` timed out before connecting. The existing Valid control `graphics-lpac-control-b` failed identically. Temporary connection instrumentation in `graphics-lpac-diagnostic-c` observed worker exit code 3221225781 (`0xC0000135`) before connection, rather than a graphics callback timeout. Static imports are ADVAPI32, KERNEL32, and ntdll; the exact inaccessible or missing loader dependency remains unproven. Every failed fixture reported cleanup true.

The earlier integration plans already select an x64 worker for a Win32 host; this run accidentally selected the native Win32 worker from its build root. Restoring that explicit cross-bitness staging passes without changing timeouts, worker restrictions, permissions beyond the owned fixture grant, or graphics policy. The temporary diagnostic change was removed before the final cross-bitness build. No claim is made that a Win32 LPAC worker is supported or its loader failure fixed.

Remaining migration work includes the native graphics transaction/factory and real game-thread activation, frontend/resource composition, native Batman removal, and complete pack verification. These tests neither invoke Batman nor authorize installing the incomplete migration.
