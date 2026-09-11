# Script diagnostic capture checkpoint

Implemented 2026-09-10 in the isolated engine evaluation proof, not the shipping
Batman runtime. This is the capture layer of review finding 3, **not completed
worker-to-supervisor diagnostic delivery**.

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
Its standalone console failure path prints the escaped record. LPAC workers have
no inherited console handles, intentionally, so that print is **not** a diagnostic
transport. The worker can capture the record but cannot yet deliver it back to
the supervisor. No console inheritance, file access or sandbox capability was
added to work around that boundary.

Next, the source-session protocol needs a bounded terminal result/error message,
usable both before and after its one-shot snapshot request. The supervisor must
validate framing/session/lifecycle, retain independent timeout/exit evidence, and
log attacker-controlled diagnostic text without interpreting it as a command or
success authority. This also needs explicit execution versus diagnostic-delivery
budgets; do not reset an expired capability deadline to send another capability.
Timeout, process death and malformed source need host-owned failure records even
when the worker cannot report. Production pack identity/source-map integration
also remains open; current engine fixtures still use `fixture.js`.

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
