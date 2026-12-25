# Live event protocol and host admission

Required next component of the full Batman migration. The retained interpreter returns numeric proposals; only host-selected, independently approved contracts may admit them. No arbitrary method names, native addresses, file paths or pointer-shaped authorities cross this boundary.

## Numeric frame version 1

Exactly 552 bytes, little endian: bytes 0..3 `HHLV`; byte 4 version 1; byte 5 direction 1 (event) or 2 (proposal); bytes 6..7 zero; bytes 8..23 nonzero 128-bit host session; bytes 24..31 nonzero uint64 operation sequence; bytes 32..35 nonzero uint32 host event identifier; bytes 36..37 uint16 value count (0..64); bytes 38..39 zero; bytes 40..551 up to 64 IEEE-754 finite doubles followed by zero padding. Negative zero is a valid finite value and retains its bits.

Decode requires exact expected session, sequence, event identifier and direction. Validate length/count before reading payload; require canonical header/padding, reject unknown versions and nonfinite numbers. A previous operation's frame is not valid for the current operation, even if its values are otherwise legal. Both peers track sequence; decoding alone is not a consumed-message lifecycle.

## Host admission

`LiveEventContract` is an immutable host-owned declaration: nonzero event identifier, exact input/output vectors of at most 64 `LiveNumberConstraint` entries. Each constraint has finite inclusive minimum/maximum and an integer-only flag. An integer-only range must contain a representable integer; malformed host configuration is refused at construction.

`LiveEventSession` owns a nonzero session identity and 1..32 unique contracts. It serializes exactly one in-flight operation, providing a queue bound of one at this layer. It captures its owner thread; foreign calls fail before accessing mutable state. `Begin(eventId,values)` validates the approved input contract, allocates the next monotonic sequence without wraparound, and returns its request frame. `Complete(wire)` requires a pending operation, decodes the exact matching proposal and validates every output against the selected contract before returning a native copy. The pending operation is then consumed. Unsolicited, duplicate, stale, malformed or out-of-range results permanently close the session. Invalid owner-thread submission also closes it; no retry/fallback. `Close()` revokes any pending operation. Sequence numbers are never reset in an existing session.

This is admission, not native mutation. A returned vector must still go through the owner-bound operation/transaction and generation checks of its native resource capability. Event contracts cannot be supplied or widened by the script. One session is one worker/trust domain; sharing a session across packs is forbidden by the subsequent host integration.

## Tests

Verify hand-authored literal frames (not round trips alone), all identity mismatches, direction/version/reserved/padding mutations, malformed lengths/counts, NaN/infinity payloads, maximum 64 values, zero identity/sequence/event rejection and exact signed-zero encoding. Session tests cover two sequential operations, duplicate/replayed results, invalid input/output arity/range/integrality, unknown events, reentry, close/revocation, malformed/duplicate contracts and wrong-thread refusal. No process launch or game installation is needed.

Connection authentication, source delivery, worker idle I/O, disconnect/watchdog supervision, native resource generations and game callbacks are still required by the full migration; passing codec/admission tests does not prove those boundaries.
