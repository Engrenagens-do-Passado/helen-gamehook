# Owned graphics recipe construction

## Implemented

`GraphicsRecipeAssets` parses the exact `graphics-session-x86-v1` recipe schema. It requires all 28 named assets and explicit window/control/mirror/format/preflight-guard roles. Every asset path is validated before reads; absolute paths, parent traversal, unknown/missing roles and unsupported kinds fail. Existing ordinary-file reader rules reject reparse points and multiply linked files. Per-file reads are bounded at 64 KiB and the aggregate at 256 KiB. The resulting object owns immutable content rather than retaining filesystem references.

Batman now has `scripts/live-graphics/graphics-recipe.json`, referencing its existing declarations plus standalone flush-rendering and resize-viewport code descriptors copied from the existing entrypoint evidence. The loader contains no Batman filenames, offsets or field indices.

`OwnedX86GraphicsTransaction` constructs and retains the complete dependency graph before its final `X86GraphicsTransaction`. It owns field grants/policy, overlay, thread/cache/root/file mapping, payload/control/mirrors, scalar/native Apply, rendering flush, viewport/window/renderer, resize/refresh/VSync, format capability source, codec/projection, guards and composed services. Copy and move are prohibited because dependent services retain binding identities. Reverse destruction removes the transaction before its dependencies. Only the already-established routing service remains an explicitly borrowed external dependency.

Construction does not resolve or call engine code and does not install the refresh patch. Native executable/build admission and own-pack route authorization remain the factory's responsibility; they must precede activation. The recipe object's input lifetime need not outlive construction because each binding retains its own parsed metadata.

## Verification and limits

The recipe loader test first failed for its missing header, then passed on Win32 and x64 against all actual Batman recipe assets and the 17 compiled proposal cases. Negative cases cover path traversal, absolute paths, unknown asset roles, unsupported kind, invalid mask/field IDs and empty/duplicate/fractional field lists.

Win32 `HelenOwnedX86GraphicsTransactionTests` passed at `output/owned-graphics-construction-a`: complete retail declaration construction and destruction occurred in a non-game fixture process, original fixture bytes remained unchanged, and inconsistent mirror authority was rejected. This is constructor/dependency validation only; it does not prove the newly owned graph executes in Batman. The existing complete graphics transaction has separate real hidden-window execution coverage, but that fixture has not yet been converted to instantiate this new owner.

## Next required work

1. Factory construction is implemented: `X86GraphicsTransactionFactory` reads the requesting build's `recipes/<grant>/graphics-recipe.json`, uses shared `SessionRouteAdmission`, and transfers the graph into `ApprovedOwnerTransaction`. Fresh Win32 construction/admission checks passed at `output/owned-graphics-factory-a`; the extracted direct-target route checks passed at `output/bound-route-extraction-a`. The build first exposed a missing `<filesystem>` include, now corrected. These tests do not execute the owned graph against engine objects.
2. Validate exact build and startup refresh installation separately from construction; Create must not start mutation phases.
3. Wire the factory into normal LiveScriptRuntime only alongside the stable owner-thread pump and required startup activation.
4. Owned-graph execution now has fixture coverage described below. Finish graphics frontend/pack combination integration and retire legacy Batman-native work; same-size refresh startup activation and actual game parity remain separate gates.

No installed game files were changed, no game was launched, and no commit was made. Full migration remains incomplete.

The factory now also enables the approved registration's owned message dispatcher before returning it. See `2026-09-14-owner-message-dispatch.md` for real prepared-worker notification tests and lifetime coverage. Normal DLL factory activation and refresh installation remain separate unfinished work.

The normal Win32 Release `HelenGameHook.vcxproj` also rebuilt successfully after the shared route-admission extraction. MSBuild initially failed before compilation because the process environment contained both `PATH` and `Path`; normalizing the process environment resolved that tooling failure. The DLL build does not activate the new factory: `LiveScriptRuntime::Create` still calls `PreparedLivePack::Create` without an owner factory, and neither the exported completion consumer nor numeric menu dispatch pumps owner transactions. Wiring those paths without a deliberate engine-owner scheduling boundary would leave Apply requests pending. That integration remains the next implementation task, not a verified game feature.

## Owned graph execution checkpoint

`FullGraphicsTransactionFixture` now additionally creates a fresh 28-asset recipe against its own native settings/cache/string storage and the enclosing real hidden D3D9 viewport. It constructs `OwnedX86GraphicsTransaction`, destroys all input asset maps and parser objects, then runs the transaction through `VerifiedOwnerOperation`. The existing borrowed-graph coverage is retained rather than replaced.

The owned path verifies stale-baseline rejection before staging; scalar/cache reload and save-disabled native Apply; a real windowed 64-to-73-pixel reset with VSync enabled; a second transaction restoring 64 pixels and VSync disabled; exact native readback publication; no-op without another native Apply; and selected-mirror corruption causing permanent mutation lockout. Original fixture INI bytes remain unchanged. This is synthetic engine storage with real D3D, not Batman execution, fullscreen switching, or an installed same-size refresh bridge.

The expanded fault case initially failed because it corrupted VSync while selecting only the scalar: mirror readback intentionally checks selected mirrors. The test now selects the corrupted VSync field and a changed width, and verifies failure before display mutation. Production code was unchanged. Assertion failures now include source line numbers.

Fresh Win32 run: `output/graphics-transaction-11124-34480718`, exit 0, with `OWNED_GRAPHICS_EXECUTION_PASS`, `FULL_GRAPHICS_TRANSACTION_PASS`, capture/display/renderer/VSync passes and 26 fullscreen modes enumerated. Native DLL factory activation, event-driven owner scheduling, full menu integration and legacy removal remain unfinished. No commit, installed-game change or game launch occurred.
