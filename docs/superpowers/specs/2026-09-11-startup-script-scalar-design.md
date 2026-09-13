# Startup TypeScript scalar for the Batman subtitle pack

## User-facing outcome

An experimental Batman pack runs a TypeScript handler in the restricted worker
at startup. The handler maps a declared subtitle-size setting to a scale. The
host validates the result and initializes the existing native `subtitle.scale`
slot before installing its native subtitle hook. Changing the TypeScript mapping
does not require rebuilding the game DLL. This is a real pack/runtime integration,
not another synthetic `42` capability demonstration.

The first implementation is startup-only. It does not promise live menu changes
or migrate all Batman graphics behavior. Keep the working V1 installation intact;
stage the experimental pack separately and never enable old and new subtitle
backends together. Installation/manual visual acceptance requires a separate
user decision; no automatic game launch is authorized.

## Separation and limits

- Core knows only a startup scalar policy: a required config input, an existing
  host-owned float32 slot, permitted finite bounds, and a one-shot commit.
- Batman paths, executable fingerprint, slot identifier, hook declaration and
  setting-to-scale mapping belong to the trusted profile and TypeScript pack.
- Scripts receive a scalar input, not a config path, game pointer or arbitrary
  filesystem broker. They return one numeric proposal. The host independently
  validates its type/range, process outcome and request/session lifetime.
- Commit is allowed only during unpublished startup. If the slot changed since
  request capture, reject rather than overwrite newer state. Any rejected or
  committed terminal attempt consumes the transaction; no retries or fallback.
- Script/native runtime initialization finishes before hook publication. Render,
  menu and file callbacks never call JavaScript or wait on IPC.
- Use the existing LPAC restrictions and refuse elevated hosts. Pin and verify
  the exact approved worker image before launch, not only after execution.
  Approval of the privileged slot policy remains separate from script integrity.
- A worker error, bad result, identity mismatch, timeout or cleanup failure
  prevents activation. Do not switch to the compiled Batman backend silently.

## Delivery and acceptance

1. Test the generic one-shot commit against the real `RuntimeValueStore`, including
   invalid bounds, nonfinite results, stale state, duplicate attempts and an
   unrelated slot that must remain unchanged.
2. Add a scalar worker session and checked startup host, retaining diagnostics,
   explicit trusted worker identity, and exact resource lifetime ownership.
3. Extend pack loading/activation with the startup declaration and prove the
   sequence: validate profile/assets, create slots, evaluate, commit, publish hooks.
   Declarative packs that do not opt in retain their existing behavior.
4. Stage a separate Batman TypeScript subtitle pack using the existing reviewed
   native hook/texture assets and supported executable fingerprint. Remove its
   legacy observer/startup command paths so they cannot overwrite the script result.
5. Build the game DLL/worker/pack and exercise the real runtime integration with
   both the Batman declaration and a game-neutral fixture. Report remaining manual
   visual acceptance honestly. A standalone scalar unit test is not completion.

The wider production review gates remain visible. This proposal does not declare
the unfinished scripting platform universally safe, grant arbitrary native recipe
approval, or claim the Batman-specific C++ migration is complete.
