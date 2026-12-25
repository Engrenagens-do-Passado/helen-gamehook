# Persistent INI setting declarations

Build manifests can declare a persistent setting independently of session file routing:

```json
{
  "persistentIniSettings": [
    {
      "id": "subtitle.font",
      "root": "documents",
      "paths": ["Example/Game/Engine.ini", "Example/Game/Game.ini"],
      "section": "HUD",
      "key": "FontSize"
    }
  ]
}
```

The declaration records the owning pack, exact section/key and an ordered list of candidate files. It does **not** grant a script permission to read or write them. The independently installed profile recognizes the approval below. Native binding requires exactly one matching setting and float32 slot in the requesting pack, with retained native ownership and no worker-selected paths.

```json
{
  "kind": "persistent-ini-scalar",
  "setting": "subtitle.font",
  "slot": "subtitle.scale",
  "minimum": 5,
  "maximum": 10,
  "scalarMinimum": 1,
  "scalarMaximum": 8
}
```

This exact seven-field target belongs inside an independently installed live event approval. The event must have exactly two numeric outputs, ordered `[persistent integer, native scalar]`. The persistent bounds must fit signed int32; scalar bounds must be finite, ordered and float32-representable. Required names are identifiers, not paths. Unknown/substituted fields, coercion, invalid ranges and wrong output shapes are rejected. The native target independently checks proposal bounds, including float32 rounding; profile parsing does not replace native validation or own-pack binding.

Each build admits at most 32 settings, each with 1–8 distinct candidates. Roots are `game` or `documents`; paths are bounded ordinary relative paths, excluding traversal, rooted paths, streams, wildcards, reserved DOS device names and trailing-dot/space aliases. Section/key names use bounded printable ASCII without INI delimiter/comment injection.

Active-pack validation rejects two claims on the same candidate/root/section/key, including differently named setting IDs. It allows different keys in the same file. INI names are case-folded, not path-normalized; the conflict encoding keeps section and key boundaries unambiguous. Game-relative candidates cannot overlap active virtual or missing-file declarations.

The live runtime additionally resolves all active persistent claims before preparing workers. Existing candidate ancestors are pinned and must be ordinary directories; existing files must be ordinary single-link files. Native final-path inspection rejects physical/short-name aliases rather than giving an alternate spelling a separate claim or recovery marker. Missing suffixes are allowed for ordered selection, but do not grant file creation. Every candidate is checked for unresolved recovery, including candidates not selected for reading. Resolved path/section/key conflicts are rejected even when different logical roots name the same file.

Binding captures the selected original without writing. Each later operation captures and revalidates its own baseline. Graphics session-route ownership is separate: saving one permitted key must not copy session graphics into the original or reset unrelated graphics in the overlay. Installed-profile worker activation, persistent publication and read-only initialization have real neutral DLL coverage; actual Batman menu integration remains a separate migration gate.

## Saved-value initialization

A scalar event may declare this optional initialization-only input:

```json
"initialize": { "kind": "persistent-ini", "setting": "hud.font" }
```

This requires a scalar target with exactly two inputs and one output. The host captures the original and supplies `[1, value]` for a strictly parsed signed int32, or `[0, 0]` for a missing key. The second zero is inactive when presence is zero; it is not a native default. The script explicitly chooses missing-value policy. Malformed present values fail startup.

The supervisor dispatches these events after script loading but before Ready. Original bytes/identity and scalar baselines are revalidated before publication. No persistent writer is invoked, so startup neither rewrites existing values nor saves defaults. Initialization is one-shot and its event is excluded from live callback lookup. Failures prevent hook/callback publication; no retry or rollback of staged scalar values is implied.

See the [full persistent-subtitle integration plan](superpowers/plans/2026-09-13-persistent-subtitle-integration.md).
