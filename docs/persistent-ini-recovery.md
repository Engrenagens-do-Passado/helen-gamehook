# Persistent INI recovery evidence

The native persistent writer is still an integration component, not an enabled script capability. It does not automatically restore files or silently clear recovery evidence.

Before modifying an original, it verifies and flushes a sibling backup and creates `<original>.helenhook-recovery.json` with `CREATE_NEW`. A retained native handle prevents replacement of that marker during the operation. The bounded JSON contains:

- `schemaVersion`: `1`.
- `phase`: `prepared` or `committed`.
- `original` and `backup`: absolute native paths, JSON-escaped without evaluating their contents.
- `baselineSha256` and `proposedSha256`: uppercase SHA-256 of the exact before/after bytes.

`prepared` means mutation may have been attempted; it does not imply that the original is unchanged or that dependent native state succeeded. `committed` is flushed only after file readback and the caller's explicit confirmation of dependent publication. Cleanup then removes the backup and marker. If cleanup fails, a committed marker can remain with or without its backup; it must not be interpreted as an instruction to roll back a successful save.

Any existing or inaccessible marker for any declared candidate blocks another save. The writer does not parse a marker to obtain authority, overwrite malformed evidence, or make a recovery decision from its phase alone. A fresh writer/process therefore cannot bypass a previous operation's pending state. Clean pre-write failures remove their own marker by retained handle; uncertain mutation preserves evidence and latches the current writer.

For diagnosis, first establish the approved original from trusted pack/host configuration. Treat marker paths as untrusted data, confirm their scope independently, and compare actual original/backup hashes with the recorded hashes. Do not follow arbitrary record paths or delete the marker just to make saving work. A recovery command/UI remains to be implemented; restoration needs an explicit decision.

Tests cover normal completion, abandoned publication, failed session synchronization, changed-file completion, blocked backup cleanup, malformed foreign evidence, restart refusal and forced termination of the fixture process without C++ destructors. PowerShell independently parses the crash records and checks both file hashes. These tests establish process-exit persistence, not a guarantee of crash-atomic writes or power-loss recovery on every storage device.
