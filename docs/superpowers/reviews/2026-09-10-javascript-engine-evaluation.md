# JavaScript engine evaluation

Date: 2026-09-10. Scope: the interpreter prerequisites of the approved TypeScript-worker design, not an independent security review.

## Candidate and provenance

Evaluate QuickJS-NG v0.16.0, commit `10b99693cdc3f37cdf05114bc2d5225de495c4a3`. The tag was resolved directly using `git ls-remote`, then fetched into ignored `output/quickjs-ng-v0.16.0-evaluation`. The runner requires that exact revision and a clean checkout. This is not a vendored or shipping dependency.

The upstream [release](https://github.com/quickjs-ng/quickjs/releases/tag/v0.16.0) includes memory-safety corrections. In particular, the [CallSite allocation-failure advisory](https://github.com/quickjs-ng/quickjs/security/advisories/GHSA-v647-xff9-jxf7) identifies versions before 0.16.0 as affected. Deliberately applying memory limits makes allocation-failure handling especially relevant. This does not establish that the selected version has no vulnerabilities.

The [core build](https://github.com/quickjs-ng/quickjs/blob/v0.16.0/CMakeLists.txt) supports MSVC and separates the interpreter from its optional operating-system standard library. The fixture links only `qjs`, with `QJS_BUILD_LIBC=OFF`, static linkage, and no CLI target. The core's MIT notice and the Unicode data notice in `libunicode-table.h` must both accompany any eventual distribution. No legal compatibility certification is implied.

## Why evaluate this candidate first?

QuickJS-NG offers the engine memory, stack, and interrupt controls required by our design, with a direct native Windows build. Bellard's [QuickJS documentation](https://bellard.org/quickjs/quickjs.html) describes comparable embedding controls and a MinGW Windows route; choosing NG first is a toolchain-fit decision, not a claim that Bellard's engine cannot work. Node's ambient application environment is outside the approved design. A larger engine could still sit behind the same worker adapter, but adds integration scope we do not currently need.

## Fixture boundary

The console fixture accepts no external script source. Every evaluated script is a trusted repository literal. Its only optional argument is the supervisor-owned endpoint descriptor used by the native proof client. It is never a launcher for downloaded mods.

The target behavior is a fresh runtime per case, 16 MiB engine memory, 256 KiB engine stack, an 8 MiB native stack, nonblocking Atomics policy, and a 100 ms monotonic interrupt deadline. A separate parent enforces a 15-second whole-fixture deadline; the restricted supervisor waits at most 10 seconds for its worker. These are evaluation budgets, not final public SDK defaults.

Cases cover modern syntax returning 42; absent `process`, `require`, `fetch`, `std`, and `os`; exception filename diagnostics; denied oversized allocation; recursion exception; and host-interrupted infinite loop. This small suite does not establish complete ECMAScript conformance, import safety, promise-job budgeting, or resistance to all adversarial engine workloads.

## Measured ordinary-process evidence

`output/script-engine-evaluation-red-b/results.jsonl` first passed modern syntax, absent ambient APIs, and source location, then correctly failed the missing memory-limit expectation. After adding the resource controls, `output/script-engine-evaluation-green-a/report.json` reports all six fixtures Pass, exit zero, and empty stderr. This was a fresh x64 Release build with MSVC 19.51.36256.0, Windows SDK 10.0.26100.0, CMake 4.3.1-msvc1, on Windows build 26200. The executable SHA-256 was `A592101CF1552E535988B7FD8B66271F93008608B09CCCBBFD3CC9B6E36341DB`.

The initial configure attempt failed due to duplicate `PATH`/`Path` environment entries, before any engine test ran. The runner now normalizes that process-local environment exactly as the existing proof runner does. Upstream core code emits MSVC warnings; the Helen fixture itself builds with `/W4 /WX`. This is not a warning-free upstream build claim.

## Remaining integration gate

Engine selection remains provisional pending package-source ownership, module/import policy, promise-job budgeting, and further hostile-runtime testing. The fixed-fixture bridge adds no new protocol operation: its single native callback invokes the existing authenticated `ReadSnapshot` client, using a private launch descriptor that JavaScript cannot replace. Unexpected arguments are rejected without consuming the one-shot request; the first valid call consumes it before native I/O; repeated calls fail even if the first fails. Native exceptions become script exceptions. The 8-second bridge fixture budget applies only on the worker thread, with existing per-I/O deadlines; game callbacks still never wait on JavaScript or IPC.

Do not put the engine in the game DLL. The sandbox's separate Winsock connection probe remains Blocked; the successful native socket-denial probes do not silently turn that result into Pass. The native review corrections and this engine fixture have not received an independent re-review.

## Native regression evidence

`output/script-engine-native-bridge-regression-a/run.json` reports Bridge Pass, verified true, with empty stderr and `cleanup.json` recovered true. This reruns the native happy path, malformed/replay requests, peer identity checks, disconnect, and hung-worker behavior without changing the native proof code.

## Restricted engine and script bridge evidence

The six fixed fixtures first passed in LPAC in `output/script-engine-lpac-a`; that build tree was subsequently rebuilt for the missing-binding negative test, so its original report is historical evidence, not a hash assertion about its current binary. The negative test passed the six engine cases and failed `read-only-bridge` before the binding existed.

The final fresh build/run is `output/script-engine-bridge-a/report.json`: restricted-engine Pass, exit zero, empty supervisor stderr, and cleanup recovered true. The worker ran all six engine cases and the script capability case before returning zero. The capability case rejects a script-supplied argument, reads 42 through the authenticated pipe, then rejects reuse. Worker SHA-256: `BC44958D35464515772C7014685196E1020615461FF88D15C339ACE27CE69693`. Supervisor SHA-256: `87BB6C7DF848EB3D68AA1E150C3BEDEEBF2E3AB8C59489A38CE5F23D28BA7B0F`. The runner checked the worker hash and original SDDL before external recovery, then checked SDDL again after recovery. A direct no-argument rerun of this final worker also passed all six ordinary engine cases.

Reproduction (use a fresh output directory):

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/HelenScriptEngineEvaluation/Test-EngineEvaluation.ps1 -SourceRoot C:\dev\helenhook\output\quickjs-ng-v0.16.0-evaluation -OutputRoot C:\dev\helenhook\output\script-engine-bridge-retest -Restricted
```

The LPAC worker does not inherit stdout/stderr handles. Its fixed fixture suite is checked by its exit status; the supervisor emits the aggregate result. Per-case script diagnostics over the bridge remain future work, rather than silently adding inherited handles or granting a log directory.
