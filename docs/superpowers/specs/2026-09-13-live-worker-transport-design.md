# Prepared live worker transport

Sub-project of the full Batman migration. Connect the existing retained interpreter and host admission gate through a real LPAC worker, preserving the startup scalar path and all existing launch restrictions.

## Lifecycle

The trusted host owns a pinned approved image, installed LPAC SID, private pipe, private job/process and `LiveEventSession`. It initializes the worker once, exchanges repeated events serially, and closes it explicitly. All host calls execute on a dedicated supervisor thread, never from render/menu callbacks. This component does not itself launch supervisor threads or publish native game state.

Keep no-network/no-child/no-inherited-handle launch policy, job memory/CPU/process limits, unelevated-host requirement, actual token/job inspection and exact peer PID verification. The prepared launcher gains only a second exact protocol prefix, `live|<current-host-pid>|<existing-local-random-pipe-name>`. Unknown protocols remain refused. No profile creation or ACL changes occur in production host code.

Worker pipe I/O is synchronous and bounded to one exact message of at most 4096 bytes. Its dedicated worker thread blocks in ReadFile while idle, without timers or polling. Closing the server disconnects it; host death closes the kill-on-close job. Host requests still use bounded overlapped I/O and kill/join their owned worker on failure. A stuck response cannot block game callbacks because they never call this synchronous supervisor interface.

## Startup/source/control wire

After peer verification, host sends the nonzero 16-byte session identity, then a 552-byte control Source header, then ceil(sourceLength/4096) exact 4096-byte messages. Source is 1..65536 bytes of UTF-8 with no NUL; only the last chunk can have zero padding, which is checked. Interpreter source remains independently validated. Worker initializes once and sends Ready before host permits events.

Control header: bytes 0..3 `HHLC`, byte 4 version 1, byte 5 kind, bytes 6..7 zero, bytes 8..23 session, bytes 24..31 uint64 sequence, bytes 32..35 uint32 detail, bytes 36..551 zero. Kinds: Source=1 (sequence 0, detail 1..65536), Ready=2 (sequence 0, detail 0), Close=3 (last completed sequence, detail 0), Closed=4 (same sequence, detail 0), Failed=5 (current attempted sequence, detail 1..3500). Failed is followed by the existing exact 4096-byte printable-ASCII diagnostic payload. Full expected session/kind/sequence/padding must validate before interpreting detail; magic sniffing is not validation.

Events/proposals use `LiveEventCodec` unchanged. Worker accepts exactly the next nonzero sequence; event ID is selected by the authenticated host and passed to the retained callback. Host validates the matching event reply through its immutable contracts. Close is accepted only when idle after the last completed event; its acknowledgement must be followed by verified process exit zero. Unexpected disconnect/exit, rejected reply, script error or timeout permanently fails the host/session; no restart, fallback or mutation retry.

Returned vectors remain proposals, not authority to execute native operations. Subsequent native queue/resource-generation integration must cancel unstarted operations on worker death and independently validate ownership and current state. This transport alone must not be described as finished game integration.

## Verification

Control framing tests cover all kinds, canonical bytes, malformed sizes/versions/kinds/identities/sequences/details/padding. Actual prepared LPAC integration exercises repeated stateful events, the compiled Batman policy bundle, idle periods longer than old two-second I/O windows, orderly shutdown and inspected worker exit, callback error/range violation/hang, failed initialization and wrong approved image hash. Record profile/ACL cleanup independently. Existing startup scalar launch/integration remains a regression gate. Never install the candidate into Batman during these tests.
