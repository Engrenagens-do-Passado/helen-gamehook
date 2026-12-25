# Post-engine original INI verification

Continue migration inline. The graphics transaction must verify that the protected original still matches its preflight snapshot after engine reload/Apply, without requiring the session copy to remain at its old bytes.

Add `SessionIniOverlay::VerifyOriginal(snapshot)`: reject foreign snapshot ownership first, compare the bound original with that snapshot's exact original bytes, throw on mismatch or read failure, and perform no writes. Existing Stage already checks this around publication; the new operation enables the later native-engine verification phase to use the same baseline without exposing its private original bytes.

- [x] Extend real routed-file snapshot tests for unchanged original after session staging, changed original and cross-owner refusal; observe behavioral RED.
- [x] Implement, run the full neutral session-INI suite and live-INI regressions on Win32/x64.

The compiled session fixture first failed with `Post-engine original verification is not implemented`. After implementation the full `HelenSessionIniTests` and `HelenLiveIniTargetTests` suites pass on Win32 and x64 Release using fresh repository fixture roots. Coverage proves the original check remains valid after a legitimate session edit, rejects a snapshot from another publisher, and reports an original-byte change without modifying either file. Existing stale-snapshot, encoding, budget, routing, publication and malformed-proposal checks still pass.

This adds the verification primitive required after native engine calls; it is not yet invoked by the migrated graphics owner transaction. It compares current bytes, not a history of transient changes, and relies on existing file-write routing for write prevention.
