# Owner-thread proposal target

> Execute inline on main with TDD under the approved migration design; no installation or commit.

**Goal:** Adapt the existing supervisor-side `LiveProposalTarget` lifecycle to the owner-thread handoff, preserving both captured native request/baseline and worker proposal until execution completes.

The original request and proposed values must remain distinct. Packing only the reply into a request would discard the baseline needed for preflight. Extend handoff submission to require both; retain fixed bounded copies and pass both to `OwnerThreadOperation::Execute`. Completion keeps original native identity. Add a request notification for native test/scheduler observation; the game callback still only uses nonwaiting Pump.

`OwnerThreadProposalTarget` borrows the source `NativeEventMailbox` and handoff. Begin binds the submitting role once and retains the exact native request. Apply checks that identity/input matches Begin, validates/copies proposal data, and waits on the supervisor only. Completion returns only after execution/cancellation, with original exceptions propagated. Source close or generation revocation cancels Pending work and drains its handoff completion, so another owner frame is not required for shutdown. Already Running execution may finish. Notifications are hints and state is checked after every wake; no timer-based mutation retry.

- [x] Extend handoff tests with differing original/proposed values, malformed proposed payload and owner request notification. Run RED then implement and rerun Win32/x64 existing repetition tests.
- [x] Add adapter and real-thread tests using actual NativeEventMailbox request/generation/stop events. Verify normal applied completion, cancellation before owner pumping, close, exception propagation, mismatched request refusal and no premature outer completion.
- [x] Build/test both architectures, document evidence and retain the graphics integration gate: no installed runtime target until native recipe authority, owner pumping, worker death handling and transaction readback are wired.

The new tests first exposed the absent two-argument handoff contract and absent adapter header. After implementation, both Win32 and x64 reported `OWNER_THREAD_PROPOSAL_TARGET_PASS 50 repetitions` and `OWNER_THREAD_HANDOFF_PASS 100 repetitions`. One initial build invocation encountered the known duplicate PATH/Path environment issue; the process-local build environment normalization restored normal compiler execution without any machine-wide change.

The adapter is not startup initialization. Required engine baseline capture must happen on the owner before the supervisor/worker readiness wait. Worker-exit observation while an owner operation is queued must be integrated with supervisor lifetime before runtime activation; this bounded adapter does not replace that supervision.

## Worker-exit integration checkpoint

`LiveWorkerSupervisor` now supplies its live exit signal after worker initialization and before readiness publication. The router forwards it; the owner target binds it before accepting Begin. Pending and Running waits observe real process exit and drain the handoff before reporting failure. The updated tests first failed because the lifetime-binding API was absent, then passed 50 repetitions on Win32 and x64, including real owned child exits through the actual router. Existing router tests pass, and the rebuilt Win32 staged subtitle-plus-skip fixture passed in `output/batman-live-worker-lifetime-a` with temporary-profile cleanup true. No DLL was installed and graphics target/recipe activation remains outstanding.
