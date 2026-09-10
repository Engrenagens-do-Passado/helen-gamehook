# TypeScript fixture-pack evidence

Date: 2026-09-10. Continues source-delivery checkpoint `09d0685`. This is implementation evidence, not an independent security review.

## Implemented

The development compiler is pinned to [TypeScript 6.0.3](https://github.com/microsoft/TypeScript/releases/tag/v6.0.3), with its npm integrity in the committed lockfile. Lifecycle scripts were disabled during installation. Local Node v24.19.0 runs the compiler only; emitted JavaScript is never evaluated in Node. Configuration uses ES2022 libraries without DOM/Node ambient declarations, strict checking, and [noEmitOnError](https://www.typescriptlang.org/tsconfig/noEmitOnError.html).

The builder emits one script and a canonical fixed-schema manifest. Validation checks exact schema/API/entry/compiler/capability fields, types, duplicate/alternative fields through canonical encoding, source byte limits/UTF-8/NUL, and SHA-256. The trusted runner captures the validated source, passes canonical bounded Base64 to the supervisor, and the supervisor validates it before creating a profile. The existing authenticated source envelope carries bytes to LPAC; no source path is passed to the worker.

The reader is deliberately restricted to generated repository-output fixtures. It does not claim production-grade pack-root race handling or publisher approval. The native capability is still only the fixture read, not real game memory or native recipes.

## Tests and observed results

- Red compilation: `output/typescript-pack-red-a` failed TS2304 before the host declarations existed.
- Typed build: `output/typescript-authoring-final-a` passed. The negative fixture reports TS2554 (extra argument), TS2304 (fetch), TS2591 (process), and TS2540 (host-method reassignment), and emits no invalid script.
- Manifest/source validation: `output/typescript-validation-final-a` passed valid source plus tampering, source-size, JSON, schema type/case/duplicate, API, traversal entry, unknown capability, wrong capability type, and extra-field rejection.
- Native supplied-source codec: the test first failed to link without the decoder, then passed canonical Base64 round trip and rejected invalid length/alphabet/padding bits, bad UTF-8, NUL, and oversized input, alongside the existing envelope mutations and ordinary-process self-gate.
- Initial TypeScript execution: `output/typescript-pack-run-a` passed in a Win32 supervisor/x64 LPAC worker with source digest `09ec508515bbfefe0d4e89e4ba9bd995b9723ccdcec45e048bcede3d9d0ac54d`.
- Script-only edit: after adding the integer-value check and recompiling, `output/typescript-pack-run-b` passed with source digest `75dd7a9f292346f26f3be12632a17969f8e934d84739364129931de481b5c8c1` and `nativeRebuilt: false`.
- Both runs have the same supervisor SHA-256 `113FE21F9A0967C8A568E5A6D4713E04837390EB3568080BBE149383F5E26F08` and worker SHA-256 `5C8ADFCAB757569547973ECF57DA56950171E1B4C52300D11F7D7C32C782A694`.
- End-to-end tamper refusal: `output/typescript-pack-refusal-a` passed. Source digest mismatch was reported before the attempted native run directory was created.
- Original fixed-script and malformed-source modes still pass with the final prepared binaries in `output/typescript-baseline-final-a` and `output/typescript-invalid-source-final-a`.
- Final runner repeat: `output/typescript-authoring-final-b` passed compilation/type-negative checks and `output/typescript-pack-run-final-a` passed the same changed pack with unchanged native hashes and `nativeRebuilt: false`. The shared process-local no-dialog policy is inherited before child startup and restored afterward; its required Windows error-mode bits were queried and verified.

## Remaining work

This is not the full authoring SDK: it has no declared event lifecycle, real binding resolver, discovery CLI, module bundler, promise-job drain, production approval store, or Batman migration. Native sandbox aggregate acceptance still retains its Winsock setup Blocked result. No live installation or new independent review occurred.
