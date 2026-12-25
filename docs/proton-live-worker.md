# HelenHook live menus under Proton

The Windows build runs its worker in an AppContainer. The Proton build runs the same QuickJS-NG handlers in a Linux process. Each live pack gets a separate process for the lifetime of its interpreter. Both hosts use the same event contracts and native transaction checks. The Proton build rejects startup-only script packs.

## Build

From a Visual Studio developer prompt at the repository root, build the x86 DLL and startup proxy. Use a separate build tree for Proton so the outputs stay distinct from the Windows distribution.

```powershell
msbuild HelenGameHook\HelenGameHook.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32 /p:HelenStartupScripts=true /p:HelenLiveScripts=true /p:HelenProtonWorker=true
msbuild HelenProxyDInput8\HelenProxyDInput8.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=Win32 /p:HelenStartupScripts=true
```

On Linux, use the same QuickJS-NG sources as the Windows build, a C++20 compiler with static libraries, Python 3.9 or newer, util-linux prlimit and Bubblewrap with user namespaces and support for `--disable-userns` and `--ro-bind-data`. Set the variables below to absolute paths. The makefile expects build and source paths without spaces.

```sh
make -f tools/HelenScriptRuntime/Linux.mk BUILD="$BUILD" QJS="$QJS" worker test
make -f tools/HelenScriptRuntime/Linux.mk BUILD="$BUILD" QJS="$QJS" "$BUILD/AsylumPolicyTests"
"$BUILD/AsylumPolicyTests" "$GRAPHICS_HANDLER" "$SUBTITLE_HANDLER"
sha256sum "$BUILD/HelenLiveWorker"
```

Record the digest from the trusted build separately. Use that value for both staging and launch. The launcher verifies an in-memory snapshot before starting Proton. Changing a package's configuration alone cannot change the image used by the launcher.

## Stage a separate copy

Use a clean candidate containing `helengamehook/config` and `helengamehook/packs`. Supply the two Proton DLLs in `$BINARIES`. The output must be a new directory. Staging rewrites the worker location, isolation profile and approved digest only in the copied live profiles.

```sh
python3 tools/HelenScriptRuntime/stage_proton.py --candidate "$CANDIDATE" \
  --binaries "$BINARIES" --worker "$BUILD/HelenLiveWorker" \
  --sha256 "$APPROVED_DIGEST" --output "$OVERLAY"
```

Copy the overlay into the Binaries directory of a **separate** game copy with no existing HelenHook files. Use a private Proton prefix, initialize the game's prerequisites, then start the unmodified copy once to the title screen and exit. The Asylum launcher alone did not finish generating the user's BmEngine.ini. Starting the mod with the factory INI led to an early exit. File routing requires ordinary single-link files without reparse components. The test used the private prefix's C drive. Use the updated DirectInput proxy. Proton supplies DirectInput8Create but omits GetdfDIJoystick, so the proxy checks the requested export individually. Use DXVK for the graphics test. The WineD3D software driver rejected a requested multisample mode.

From the copied Binaries directory, wrap the actual Proton command including its Steam runtime and normal environment. In this example `"$@"` represents that argument vector, including the path to the copied executable.

```sh
WINEDLLOVERRIDES='dinput8=n,b' python3 ./proton_launch.py \
  --worker ./helengamehook/script-runtime/HelenLiveWorker \
  --sha256 "$APPROVED_DIGEST" -- "$@"
```

The launcher opens an ephemeral loopback listener for the wrapped command. It passes two random capabilities through the child environment. Keep the launcher and game in the same network namespace. Treat the launcher, the game and the account that runs them as trusted. The capabilities do not protect against another process that can inspect that account's environment. The interpreter receives empty environment variables, a read-only executable in its own mount namespace, no host network and bounded IPC over pipes. It never receives the listener or the launch capabilities. A missing launcher, wrong worker identity or disconnected worker fails the session.

## Verify

Build the opt-in `HelenProtonHostTests` target from the existing Win32 HelenScriptEngineEvaluation CMake configuration. Wrap its Proton command as above. Give the executable the path to the Linux worker as visible to Proton, the uppercase digest and the subtitle handler path. A passing run prints `PROTON_HOST_PASS`. One intentional script failure appears on the launcher's stderr. Running without the wrapper must fail.

The combined synthetic host checks 55 exchanges with the graphics, subtitles and skip-video packs. Its scalar fixture contains an absolute address. Generate its fixture recipe for the test executable's actual load base. Do not reuse a recipe captured at a different Windows ASLR base. Retail builds use their own checked manifests.

See [caption integration](accessible-captions.md) for the distinction between processing menu settings and compositing live dialogue.
