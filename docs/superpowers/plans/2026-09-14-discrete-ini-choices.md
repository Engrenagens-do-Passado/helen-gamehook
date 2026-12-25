# Discrete native INI choices

Continue migration inline. Graphics fields such as MSAA require a finite declared choice set, not only an inclusive range. Extend numeric field approval with optional `choices`: when absent, existing range semantics remain; when present, require 1..64 distinct signed integers within the declared bounds. Encoding and full-state validation reject any value outside that set, including untouched baselines. Empty/present choices never mean unrestricted authority.

- [x] Parsed-grant tests for valid choices, holes, invalid arrays and both sparse/full-state consumers; observe missing schema support.
- [x] Implement and run existing profile/INI/full-state regressions on Win32/x64.

The compiled choice fixture first failed when the old exact field schema rejected `choices`. After implementation, `HelenDiscreteIniChoicesTests`, `HelenFullStateIniProposalTests`, `HelenLiveScriptProfileTests` and `HelenLiveIniTargetTests` pass in Release on Win32 and x64. Tests reject holes, empty/null/non-array declarations, duplicate/out-of-range/fractional/non-numeric values and an invalid untouched baseline. The sparse target also refuses a disallowed Boolean choice without changing its real session file. Range-only profiles retain their existing behavior.

Native declarations may add `"choices":[1,2,4,8,16]` alongside integer minimum/maximum/format. Hardware availability remains a separate preflight check; a declared value is not automatically supported by the current device. The graphics pack field inventory and transaction still need integration.
