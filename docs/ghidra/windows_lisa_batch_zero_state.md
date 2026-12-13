# LISA textured polygon batch zero-state identities

Owner: `decomp/src/lisa3d.c`, `Lisa_EmitTexturedPolygonBatch`, RVA `0x4BB90`.
This batch binds fourteen existing scalar/pointer names to their original
virtual-zero fields and replaces separate initialized C definitions with
unchanged typed external views. The original zero-fill producer supplies their
backing. In the storage-only batch `c681b0f1`, all 106 complete LISA code bodies and relocation lists remained unchanged.
This is address/layout progress; the complete batch function remains different.

## Native evidence and ownership

The authenticated Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra MCP inspection through the project-local launcher read the
complete 1625-byte batch, 213-byte selector at RVA `0x4B480` and 502-byte renderer
at `0x466D0`, then inspected calls and xrefs to the batch and every field.
All 2340 bytes agree with the authenticated PE. The separate analysis project
was opened read-only and discarded. Receipts are retained in
`build/lisa-batch-state-trial/ghidra-evidence.json` and `evidence.json`.

The selector stores the batch address `0x44BB90` in the callback cell `0x49C924`
at `0x44B4D1` and `0x44B538`. The existing selector and renderer are unchanged.
The fresh full-function comparison must continue protecting their established
matches. The original batch calls and all field operands are preserved in the
receipt; no original instructions are emitted or patched into production.

A whole-image HIGHLOW census finds sixty direct references into these fourteen
fields, all in the complete batch body. Every reference targets the start of a
field and uses a DWORD memory operand. No other direct relocated operand targets
an interior byte. This does not exclude computed aliasing through other bases.

| Source field | Original VA | C view | Native references |
|---|---|---|---:|
| `g_lisaSceneSelectedMip` | `0x50DD48` | volatile signed integer | 6 |
| `g_lisaSceneSelectedDepth` | `0x50DD1C` | volatile signed integer | 11 |
| `g_lisaSceneCachedVertices` | `0x4CDBE4` | volatile vertex pointer | 1 |
| `g_lisaSceneFirstVertexWord` | `0x4CDBC4` | volatile unsigned word | 5 |
| `g_lisaSceneSecondVertexWord` | `0x4CDBC0` | volatile unsigned word | 7 |
| `g_lisaSceneThirdVertexWord` | `0x50DDA8` | volatile unsigned word | 7 |
| `g_lisaSceneBoundScratch` | `0x4CDC34` | volatile signed integer | 6 |
| `g_lisaSceneSignedArea` | `0x50DD3C` | volatile signed integer | 1 |
| `g_lisaScenePixelArea` | `0x4CDC5C` | volatile signed integer | 3 |
| `g_lisaSceneMaterial` | `0x50DD24` | volatile signed integer | 1 |
| `g_lisaSceneMeanDepth` | `0x4CDBF4` | volatile signed integer | 5 |
| `g_lisaSceneThirdDepth` | `0x4CDBB0` | volatile signed integer | 1 |
| `g_lisaSceneDepthBlend` | `0x50DD18` | volatile binary32 | 4 |
| `g_lisaSceneActivePacket` | `0x50DDF8` | volatile pointer to volatile words | 2 |

Each view has four bytes in the pinned i386 model. These are individual field
identities, not inferred array capacities. Their original VAs lie inside the
existing authenticated virtual-zero span of `.data`; the original PE header
establishes loader-zeroed backing. There is no original file payload to copy.

## Source and linked placement

The old complete object defines all fourteen names as separate public zero
initializers. The accepted pinned VC++ 4.2 trial replaces only those definitions
with typed externs. All 106 instruction bodies and complete relocation lists
agree exactly with the preceding object. The trial command, old/new object
hashes and definition checks are in `build/lisa-batch-state-trial/result.json`.
No type, volatile qualification, expression, branch, compiler flag or layout
assertion changes.

`decomp/matching.json` records fourteen explicit native correspondences.
`decomp/zero_fill.json` places the names at their original offsets inside the
one existing backing span, restoring the relative positions of 56 scattered
state bytes. It adds labels rather than runtime storage. Completion and the
actual-index gate require every fresh complete owner, typed declarations and
absence of duplicate source definitions. Production linking verifies each
public label at its actual backing-relative offset. Existing numeric, command,
resource, code-order and layout checks remain mandatory.

## Schedule at storage restoration

At `c681b0f1`, the batch had 1708 compiled bytes against 1625 original bytes. Its source
had 58 static references to these fields, while the original has sixty.
The second vertex word has two original store sites (`0x44BBBC`, `0x44BCF5`)
but one source store site. Selected mip has four original store sites
(`0x44BF09`, `0x44BF1D`, `0x44BF2A`, `0x44BF32`) but three source store sites.
Their access schedules and the rest of the complete parent still require
reconstruction. This batch leaves those C blocks unchanged and cannot certify
full parent behavior, native game execution or exact executable equality.

Subsequent control-flow work is recorded in [the batch schedule evidence](windows_lisa_batch_schedule.md).
