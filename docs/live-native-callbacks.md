# Experimental native live callbacks

## Current integration checkpoint (2026-09-14)

The neutral real-DLL fixture now installs one shared inline diversion for two independently approved sessions. Declared relocations to `HelenMenuDispatch` or its decorated alias require `requiresLiveInterface`; the pack must declare that interface and one live profile request, and its installed profile must approve a menu. Refusal occurs before worker startup or patching. Native blobs remain trusted executable assets, not sandboxed code. See [hook admission](superpowers/plans/2026-09-14-menu-hook-admission.md).

Menu bindings additionally support exactly `{"name":"Helen_SubtitleStatus","kind":"status"}` and `{"name":"Helen_SubtitleClose","kind":"cancel"}`. No target is allowed; both require zero arguments and the producer thread. Status returns Idle=0, Pending=1, Applied=2, Cancelled=3, Unavailable=4, Failed=5. Applied acknowledges completed native target application, not merely a script reply. Status works before startup and after termination; other operations still require readiness.

One menu operation at a time owns its session's completion channel. Submission requires no outstanding native work. While pending, both another menu submit and ordinary native submits return Busy. The existing 16-operation native capacity is unchanged outside this interval. Status consumes only the menu-owned completion; ordinary native results remain available to their caller. Native Take may alternatively consume the same menu completion and also records Applied. Status never waits for JavaScript or file IO.

Cancel advances the native context generation and records Cancelled. Revoked results cannot reappear as a new operation; stale unread replies are reclaimed without consuming current-generation native results. Cancellation is not rollback: mutations already admitted by the supervisor may finish. Invalid result storage or arguments cannot cancel work. Actual Batman frontend close/status wiring and graphics extraction remain incomplete. Historical references below saying generic hook/status/cancellation are unimplemented are superseded by this checkpoint; they are not claims of Batman parity. See [lifecycle verification](superpowers/plans/2026-09-14-menu-operation-lifetime.md).

The opt-in Win32 DLL (`HelenStartupScripts=true`, `HelenLiveScripts=true`) exposes the following native-only ABI. These are not JavaScript globals or filesystem/memory capabilities. Pack TypeScript still receives only its approved numeric events. This is an integration surface, not the completed mod-author SDK.

All buffers are readable/writable caller-owned native memory. Profile/event strings are terminated and at most 128 bytes. Calls belong to the trusted executable-entry thread; another thread cannot claim ownership by calling first. Runtime initialization occurs before the host CRT through the existing proxy handoff.

```cpp
unsigned __stdcall HelenLiveSubmitA(const char* profile, const char* event,
    const double* values, unsigned count, uint64_t* ticket);

BOOL __stdcall HelenLiveTakeA(const char* profile, unsigned* event,
    uint64_t* ticket, uint64_t* generation,
    double* values, unsigned capacity, unsigned* count);

HANDLE __stdcall HelenLiveCompletionEventA(const char* profile);
```

Submit returns 0 accepted, 1 busy, 2 closed/unavailable, 3 wrong thread, 4 invalid contract, or 5 native exception. Only accepted requests issue a native ticket. At most 64 finite values are copied; each event's approved arity/ranges are checked before enqueue. Acceptance is not a promise of successful application: terminal failure or native cancellation can revoke work.

Take never waits. It requires a capacity of exactly 64 doubles and writes only meaningful result values. Invalid callers/buffers or absent completion return false without changing outputs or consuming a result. A completion carries the captured native event/ticket/generation, not script-selected correlation metadata.

The notification handle is borrowed, must not be closed, and is for native scheduling only. A menu/render callback must not wait on it. The neutral test harness waits explicitly; production callbacks only enqueue or consume already available native state.

The owner is published only after full initialization. Unpublished failures join workers before native resources are reset, outside loader lock. Published owners remain process-lifetime alongside the existing hooks; the DLL is pinned, DllMain never joins a worker, and OS job lifetime retires workers at process exit. There is no runtime profile/ACL creation or automatic fallback to a legacy backend.

Read-only saved-state evaluation and persistent subtitle transactions now have installed-profile/real-DLL fixtures. GFx binding, explicit menu-context cancellation wiring and game-thread graphics application remain integration work. Numeric record decoding is extracted into a layout-driven native component; the existing Batman adapter still temporarily supplies its layouts. See the [actual DLL verification record](superpowers/plans/2026-09-13-live-dll-activation.md) and [numeric record extraction](superpowers/plans/2026-09-14-numeric-menu-records.md).

## Pack-owned callback description

An optional `externalInterface` in `build.json` describes the existing x86 vtable callback shape independently of game-specific C++ constants:

```json
{
  "id": "batman-aa.gfx",
  "kind": "x86-vtable",
  "arguments": {"recordSize":16,"tagOffset":0,"tagWidth":4,"numberOffset":8,"numberTag":3,"undefinedTag":0},
  "result": {"recordSize":16,"tagOffset":0,"tagWidth":1,"numberOffset":4,"numberTag":3,"undefinedTag":0},
  "resultOffset": 2524,
  "originalMethodIndex": 1
}
```

Every field is required. Unknown fields/kinds, nonintegral or coerced numbers, out-of-record fields, overlapping tag/payload storage, or tags that do not fit their width fail loading. Records are at most 256 bytes, result displacement at most 65535, and method index at most 63. These bounds limit descriptions; they do not prove a particular game object is readable or writable.

The active pack set accepts matching descriptions and rejects any identity/layout/offset/index disagreement before publishing the merged set. This does **not** deduplicate hook ownership or install a dispatcher. The example records existing Batman data; no shipped Batman pack consumes it yet. A separately approved native binding and verified shared hook are required before activation. Workers cannot choose this layout, a callback address or a native export.

## Independently approved menu bindings

A native-installed live profile can optionally approve named menu operations:

```json
"menu": {
  "interface": "batman-aa.gfx",
  "bindings": [
    {"name":"Helen_SubtitleRead", "kind":"read-scalar", "target":"subtitle.scale"},
    {"name":"Helen_SubtitleChange", "kind":"submit", "target":"subtitle.change"}
  ]
}
```

These are exact schemas, not arbitrary JavaScript or native function names. There must be 1..64 uniquely named bindings. `submit` must name an ordinary event in the same approved profile; initialization-only events cannot be exposed. `read-scalar` requires a finite initialized native float32 slot declared exactly once by the requesting pack. A slot registered by another pack is insufficient. The pack must itself declare the matching interface ID. No menu object means no generic menu authority.

`PreparedLivePack::TryDispatchMenu` now consumes these approvals and the retained pack layout. It accepts bounded borrowed record spans, returns false without touching buffers for unowned names, and rejects malformed owned calls before submission. Approved reads return the atomic native scalar without worker IPC. Approved submits return the numeric `NativeSubmitStatus` (0 accepted, 1 busy, 2 closed, 3 wrong thread, 4 invalid); acceptance is not completion. Owned dispatch itself requires the ready session's producer thread. Result storage is prevalidated in a bounded temporary copy so a managed engine value is never overwritten and an invalid result cannot enqueue work.

Actual Win32/x64 prepared-worker fixtures exercise saved reads, all six persistent subtitle states, wrong-thread and record refusals, opaque-byte preservation and exact completion identity. See [numeric menu dispatch evidence](superpowers/plans/2026-09-14-numeric-menu-dispatch.md). The shared entry below adds cross-profile ownership and stock forwarding; actual hook installation, UI completion/status and menu-close cancellation still remain before a Batman candidate.

## Shared x86 entry point

The live-enabled Win32 DLL now exports `HelenMenuDispatch` (also decorated `@HelenMenuDispatch@24`) with this diversion ABI:

```cpp
void __fastcall HelenMenuDispatch(void* handler, void* ignoredEdx, void* movie,
    const char* name, const void* arguments, unsigned count);
```

Its immutable callback registry is built before workers start. Duplicate names across independently approved profiles reject activation. Owned names route to their exact prepared session. Other names call the pack-described original vtable slot with the original handler, movie, name, arguments and count unchanged; stock engine exceptions are not swallowed. Null/overlong unowned names are not converted into owned requests. All native object/record pointers must be valid engine-owned storage for the selected build; numeric bounds do not validate arbitrary memory mappings.

Native hook declarations can explicitly opt into `"shared": true`. Matching hook IDs then produce one recipe only when all metadata, relocations and captured blob bytes agree; different asset paths are permitted when bytes match. A shared blob is bounded to 1..1048576 bytes, captured during pack-set admission, and installed from that immutable snapshot. A missing snapshot is an error, not permission to reopen the asset. Ordinary hooks remain nonshared by default. Sharing is keyed by the declared hook ID; it does not infer identity from overlapping addresses or authorize an otherwise unavailable live interface.

Owned callback errors are logged without overwriting the result or falling back to a stock/legacy handler. Calling the export without a published live runtime and interface is invalid configuration and fails explicitly. The actual-DLL neutral fixture verifies forwarding, saved reads, persistent changes, duplicate-name rejection, and independent dispatch to two real sessions. See [shared entry evidence](superpowers/plans/2026-09-14-shared-menu-entry.md). The actual shared inline hook installer admission and Batman call-site/frontend integration remain required; this export does not by itself install a hook or handle UI completion/cancellation.
