# Script diagnostic capture checkpoint

Implemented initially on 2026-09-10 in the isolated engine evaluation proof, not
the shipping Batman runtime. The follow-up terminal-report implementation now
delivers these records to the supervisor; see the demonstration below. Production
diagnostic identity/source maps and the wider review gates remain separate work.

## Contract

`ScriptDiagnostic` must be constructed on a pristine interpreter context before
supplied source executes. It retains the original native Error stack getter and
releases it before the context is destroyed. In the pinned QuickJS-NG revision,
that getter only duplicates an Error object's internal stack value; it does not
perform property lookup or call script formatting hooks during capture.

Capture consumes a pending exception. The evaluation adapter retains and restores
the original exception so diagnostics do not change the existing failure outcome.
Initialization and ready-completion failures carry different fixed phase values.
There is no retry, job draining, script callback or additional capability.

The ASCII JSON record contains schema 1, kind `script-error`, trust label
`untrusted-script-data`, phase, message, stack, `truncated` and `extractionFailed`.
It retains up to 128 UTF-16 message units and 384 stack units, with a compile-time
worst-case escaped-size bound below 4096 bytes. Truncation does not split a valid
surrogate pair. Control characters, non-ASCII units and JSON metacharacters are
escaped, preventing a script string from introducing a new console line.

Only primitive strings and genuine Error objects are inspected. Message lookup
accepts only an own string data property. Accessors, proxies, inherited messages,
and object coercion are not invoked. Unavailable fields are explicitly null.
Conversion allocation failure sets `extractionFailed`; it is not reported as a
successful extraction. Interpreter conversion scratch storage remains subject to
the existing 16 MiB runtime heap limit; the 4096-byte bound describes the retained
record, not all interpreter allocations.

Script-controlled messages, stack strings and source locations are observations,
not trusted identity, authorization, paths to open, or commands. Custom
`Error.prepareStackTrace` can run during the script's own Error construction and
can supply misleading stack text; capture does not treat it as authoritative.

## Current integration and remaining work

The evaluation path captures errors from both initialization and ready completion.
Its standalone console failure path prints the escaped record. LPAC workers still
have no inherited console handles. Source-mode workers now send one terminal
header and, for failures, a fixed-size diagnostic envelope on the authenticated
pipe. The host accepts completion before or after the single snapshot request;
success without the observed snapshot is rejected. Session mismatch, malformed
framing, controls and nonzero padding fail closed. Ordinary native proof sessions
keep their original protocol.

The host wraps received text as a JSON string under `worker-diagnostic` and
`untrusted-worker-data`, never parsing it as a capability or trusting it as an exit
status. It separately waits for the process and rejects contradictory success or
failure. The demonstration harness parses the inner fixture record only to
verify/display expected test data; it cannot grant worker authority.

Terminal sending closes client capability access before any I/O and has one
2500 ms transport-only deadline across header and payload. It does not renew the
script's capability deadline. Existing host per-I/O and outer process deadlines
remain: a slow/dead worker may produce a host-owned timeout/exit error rather than
a delivered script stack. The nonreporting-worker regression verifies this case.
No retries or diagnostic fallback silently manufacture worker evidence.

Production pack identity/source-map integration remains open. Supplied handlers
now use `handler.js`; trusted engine test literals still use `fixture.js`.

## Visible delivery demo

Run `tools/HelenScriptAuthoringProof/Show-Diagnostics.ps1` as documented in the
[authoring guide](../tools/HelenScriptAuthoringProof/README.md#run-the-diagnostic-demo).
It builds six TypeScript packs and executes them against unchanged native
binaries in LPAC. Observed examples:

```text
SUCCESS: TypeScript ready handler read snapshot 42 inside LPAC.
ready-completion: This is a TypeScript error from inside the LPAC worker
    at <anonymous> (handler.js:4:15)
ready-completion: Snapshot was 42; the following TypeScript operation failed
    at <anonymous> (handler.js:5:37)
```

The real demo prints errors with JSON escaping so control characters in script
text cannot operate the user's terminal. The readable excerpts above are from
fixed trusted test fixtures, not a raw rendering policy for arbitrary errors.

Delivery evidence:

- `output/delivery-demo-a/demo.json` and `output/delivery-demo-win32-a/demo.json`:
  six verified cases each with x64 and Win32 supervisors respectively, using x64
  LPAC workers. Each script change retained identical supervisor/worker hashes.
- `output/delivery-refusals-a`: success without a snapshot and an infinite-loop
  worker are rejected with native host errors; negative run receipts remain Fail
  and their exact cleanup receipts report recovered.
- `output/delivery-invalid-final-a` and `output/delivery-legacy-final-a`:
  malformed source rejection and the original one-shot fixture pass.
- `output/delivery-engine-final-a`: all eleven engine cases pass.
- `output/delivery-unit-final-a`: capture/terminal codec output parses as JSON;
  hostile text cannot add an `outcome` field to the outer host record. Ready and
  source-envelope suites also pass; TypeScript authoring passes in
  `output/delivery-authoring-final-a`.
- `output/delivery-native-final-a/summary.json`: Protocol, Launch, Bridge and
  twelve native denial cases pass. Aggregate remains Blocked for WSAStartup
  10107; this demo does not waive that separate acceptance gap.

## Verification

- `output/diagnostic-engine-red-a`: new initialization diagnostic regression
  failed before integration; existing nine cases passed.
- `output/diagnostic-engine-final-a/report.json`: eleven engine cases pass,
  including both diagnostic phases, preservation of the original error message,
  memory/stack limits and deadline regressions.
- `HelenScriptDiagnosticTests`: twelve actual-interpreter fixtures pass. They
  cover useful stack locations, hostile getters/proxies/coercion, overridden
  prototype stack access, oversized message/stack text, Unicode/control escaping,
  surrogate-boundary truncation and exhausted conversion memory.
- `output/diagnostic-capture-final-a/results.jsonl`: all twelve records were also
  parsed with PowerShell's JSON parser; control-character round trips, ASCII-only
  output and the record-size bound were checked independently.
- Existing `HelenReadyEventTests` and `HelenSourceEnvelopeTests` pass.
- `output/diagnostic-worker-green-a/report.json`: rebuilt x64 worker with Win32
  supervisor runs the TypeScript ready fixture under LPAC.
- `output/diagnostic-worker-final-a/report.json`: final strengthened assertions
  and rebuilt x64 worker pass with the x64 supervisor. These generated receipts
  are local test evidence, not publisher/build approval.

Build `HelenScriptDiagnosticTests` through the existing engine CMake project and
run its executable through `Invoke-BatmanConsoleTool.ps1` to keep failures out of
Windows dialogs. `Test-EngineEvaluation.ps1` runs the integrated engine cases and
supports `-Restricted` for LPAC fixture execution.

No shipping Batman files were changed or installed. No new independent security
review was performed, and the other production review gates remain open.
