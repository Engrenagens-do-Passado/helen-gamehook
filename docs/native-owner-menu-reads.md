# Approved immediate native menu reads

The new `read-owner-state` menu operation names a recipe already granted to one event in the same live profile and a fixed zero-based field:

```json
{"name":"Helen_ReadGraphicsWidth","kind":"read-owner-state","target":"graphics.apply","field":12}
```

The callback accepts zero arguments. The field is approval data, not a script-selected pointer or index. Exact schema validation rejects missing/extra members and indices outside 0–63. Profile validation requires exactly one matching owner recipe event. Binding additionally requires a unique own-pack registration that explicitly supports the requested field; no native capture runs during admission.

`ReadableOwnerThreadTransaction` separates readable recipes from mutation-only implementations. `ApprovedOwnerTransaction::CreateReadable` transfers that typed implementation and retains a non-owning alias into the same owned object without casts. The normal constructor grants no read capability, even when its concrete transaction type could implement one. Graphics factory registrations explicitly use the readable constructor path.

At callback time, `PreparedLivePack` checks producer thread, Ready state, zero arguments and result-record ownership before calling the bound recipe. `ApprovedOwnerTransaction` checks its native owner thread, capability, field bounds and sticky mutation lock, then requests the selected field and requires a finite result. Failure leaves caller result bytes unchanged. Graphics reads additionally require the transaction to be idle and capture fresh native state without worker IPC, rendering flushes or file access. Reads do not consume completion tickets or change menu operation status.

## Independent graphics sources

The selected field uses its pack-declared source from `NumericStateProjection`, followed by that field's `NumericStateCodec` mapping. Payload fields read/recheck only the selected integer; they do not require viewport, renderer or cache availability. Fullscreen/width/height require the viewport. VSync requires the renderer and actual presentation but not a viewport. The separate scalar requires its own typed owner. Only the auxiliary cache field requires the approved native cache filename. Unsupported sources, invalid mappings and changed selected values fail explicitly.

`ReadState` remains a full coherent snapshot, and Apply preflight still validates the complete native baseline, physical file authority and dependent state. Independent menu reads do not weaken those mutation requirements.

The Win32 D3D fixture now removes the viewport and verifies that samples, scalar, VSync and auxiliary reads survive while fullscreen/dimensions refuse. Restoring the viewport immediately restores width reads. It also corrupts the cache filename and a sample value independently and checks unrelated fields survive. Initial/full-state, wrong-thread, post-failure lock and real display apply/restore coverage remain in place. Final native root: `output/graphics-transaction-4380-38918390`. Numeric codec alias/inversion/bounds and projection-source bounds tests pass. Prepared menu regression `output/independent-menu-read-prepared-a` passes with cleanup true and host SHA-256 `2D6DB478BB8A1E9F76D911665EE7D5C3B39E7BAA5B3CA9D0F83344B64125F62C`.

The live/startup-enabled Win32 DLL rebuilt with independent reads, SHA-256 `A1A4EDE1E08EA3AB7813D26632A1DF04BCBE8B7BC8A55DCB34CC8C7F2B62A6BC`. Bootstrap fixture copies must be refreshed before later DLL runs; the earlier DLL evidence below uses the pre-independence build.

## Verification

- Test-first builds failed for missing readable registration APIs and menu operation metadata.
- Win32 `HelenLiveScriptProfileTests` passed parsing and foreign-recipe rejection.
- `HelenOwnerTransactionAdmissionTests` passed mutation-only registration refusal, out-of-range native field refusal and valid readable ownership.
- `output/menu-owner-read-prepared-b` passed actual prepared-worker menu reads before mutation, after an external native change, and after Apply. Unexpected arguments and foreign threads are refused without output changes. Preflight rejection leaves reads available; mutation lock refuses those reads while unrelated subtitle events still work. Cleanup true; host SHA-256 `31A576AC1FBEDBEDEB4808669CBEB51D1538B30B66D05486C525ACE5E51E7F77`.
- The hidden D3D fixture passed typed graphics read registration, field-bound refusal, application and restoration at `output/graphics-transaction-32232-38361515`.
- The live/startup-enabled DLL built; staged DLL hash was checked against the build output. `output/menu-owner-read-dll-a` passed graphics read-capability admission, startup patching, real graphics proposal/preflight rejection and subsequent subtitle success. Runtime SHA-256 `167F48ADDD40069AF5E1A32574A779E3E46189BE74806B564990BCC0B94569CC`, cleanup true. That DLL fixture does not invoke a successful graphics read against real game addresses.

## Remaining scope

The generic callback now has independent native field reads, but Batman frontend bindings/assets, per-row presentation of unavailable values and resolution catalogs are not complete. Successful full Batman graphics application through the normal DLL, pack combinations, legacy removal, sandbox audit and actual game parity remain separate migration requirements. No game installation or commit was made. Rebuild other fixture architectures before using these changed native class layouts and virtual interfaces.
