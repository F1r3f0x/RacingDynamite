# Textured polygon batch C port

`Lisa_EmitTexturedPolygonBatch` at RVA `0x4BB90` has an accepted assembly-free C implementation for the contract below. Its base is production commit `c182eb784da521022e39cf70233f2f19c2ed8b9c`. The selected partial owner from legacy tree `1044f80a6bd1a997f5a2646245f85d306a139742` supplied the initial C depth expressions. The C implementation names the per-vertex depth-delta calculation, preserves the single-precision blend-factor publication, and converts the scaled delta toward zero before the wrapped addition. The original loop advances differently after a visible and a fully clipped polygon. Both continuations are preserved.

## Observations

| Check | Result |
|---|---|
| Complete VC4.2 owner | 105 functions compared. All 96 protected matches preserved. |
| Function bytes | 1,704 rebuilt and 1,625 original. The comparison remains different. |
| Differential execution | All 43 complete calls agreed on return to the caller, stack and nonvolatile registers, x87 control word and empty tag state, final image and fixture memory, and the ordered non-stack writes. |
| Wrong-depth control | Substituting the second vertex depth for the third changed final memory in 23 cases. |
| Native x86 caller under Wine | The original recovered dispatcher selected slot 17, emitted two packets across a culled polygon, linked the bucket in reverse emission order, terminated the cursor, preserved its guard word and agreed on all 34 packet words. The wrong-depth control exited at packet word 10. |

The fixtures cover visible, partially clipped, wholly culled, reversed and mixed polygons, count and opcode termination, both packet layouts, depth interpolation, mip selection and two x87 precision settings. They use initialized, non-overlapping RAM. Concurrent changes, exceptional arithmetic, faulting inputs, display presentation and an end-to-end race remain outside this contract. The three historical handoffs also agreed on final memory and ordered writes in these 43 cases. The negative control distinguishes this result from a test that never enters the blend path.

## Replay

Use a checkout containing the port with the authenticated executable at the path in `decomp/target.json`, the locked VC4.2 toolchain, Wine and the workspace renderer runtime. Supply the verified private `vendor-runtime/result.json` from a production link, including its referenced files. The standalone replay compiles the complete positive owner and a negative control that changes the third-depth expression inside this function. During staged qualification, the batch and depth bucket contracts share one freshly compiled positive owner. Each contract builds its own mutation and native caller and checks the hashes of reused support objects. It runs the original executable's callback and float conversion code in Unicorn. The caller smoke runs a separate linked executable on the host x86 CPU under Wine.

```sh
python ../run-build-scratch.py -- uv run --frozen \
  python tools/run_pinned_renderer.py -- uv run --frozen \
  python tests/lisa_batch/run.py --production-link "$PRODUCTION_LINK_REPORT"
```

The command prints the new evidence directory under `build/lisa-batch-contract/`. It retains the input bindings, complete-owner comparisons, per-case verdicts, native linker maps and return codes. The [reviewed verdict](../tracking/behavior/0x4bb90.json) contributes one behavioral acceptance and zero new byte matches.
