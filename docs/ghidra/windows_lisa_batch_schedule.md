# LISA textured batch entry and continuation schedule

Owner: `decomp/src/lisa3d.c`. Primary scope is `Lisa_EmitTexturedPolygonBatch`,
RVA `0x4BB90`. The two numeric consumers at `0x4D0F0` and `0x4D230` are included
because their compiler-private constant names change. The batch shrinks from
1708 to 1694 complete bytes. It remains different from the 1625-byte original.
No function match, original frame recovery or executable equality is claimed.

## Authenticated instructions and callers

The Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The original complete batch SHA-256 is
`80fac63f7d6af73ebfd50efd92e57435fb0046ebc034178559f8a7f90f1d3d70`.
Identity-first project-local Ghidra inspection reads the full 1625/318/355-byte
consumers, their call/xref information, the 213-byte selector and 250 dispatcher
context bytes. A second identity-first session reads both eight-byte numeric
cells identified by the native instructions. All 2777 bytes agree with the
authenticated PE. Separate analysis projects are read-only and discarded.
Receipts and independent checks are in `build/lisa-batch-schedule-trial/`.

The selector at `0x44B480` publishes the batch address into callback `0x49C924`
at `0x44B4D1` and `0x44B538`. The two numeric consumers are referenced by the
existing initializer slots `0x49C8FC` and `0x49C900`. Their complete source
bodies and the existing writable table recipe remain intact.

The original normal entry loads its three vertex indices at `0x44BBA9`.
Its culled continuation has a second setup at `0x44BCE2`, publishes second and
third word offsets at `0x44BCF5`/`0x44BCFA`, and jumps directly to complete bounds
checks at `0x44BBF6`. A visible continuation instead performs the first-vertex
clip test again. This distinguishes the two control paths without a carried
visibility flag. Original mip selection has separate computed and default
publications at `0x44BF2A` and `0x44BF32` after the two raw UV-area publications.

## C reconstruction and preserved effects

The previous common loop used `force_bounds = !visible` to select the next
iteration. Semantic C labels now represent normal setup, complete bounds,
visible work and culled advancement directly. The normal path still evaluates
the same signed clip mask. Each failed bound takes the same counter/advance
operations, then resumes complete bounds with the next indices. No arithmetic,
volatile qualification, pointer width, capacity, range check or normalization
is added or removed.

Both advance paths reuse the previous statement sequence: read the following
opcode, advance the polygon pointer, read/publish/decrement the remaining count,
and restore the count on exit. The old entry and visible-continuation flag was
zero; the old culled-continuation flag was one. The two C destinations encode
those same choices. Eliminating the two control temporaries shortens their live
ranges rather than inserting instruction filler or changing a data layout.

Mip selection publishes the derived value directly on its original branch and
uses an explicit -5 default branch. The observable sequence remains:

| Condition | Executed selected-mip stores |
|---|---|
| Mode differs from one | -5 |
| Mode one, UV area below screen area | UV area, then -5 |
| Mode one, UV area at least screen area | UV area twice, then comparison-minus-four |

All wrapping arithmetic and intermediate publications remain. Static field
references now total sixty, including two second-word store sites and four
mip store sites. These counts agree with the original, but do not prove the
entire instruction schedule. The compiler's stack allocation shrinks from
`0x8C` to `0x78`; the original uses `0x34` with its frame pointer omitted.
That mismatch remains reconstruction work.

## Private numeric correspondence requalification

All 105 other LISA instruction bodies are unchanged. The only reference-name
changes are the compiler's renaming `$T5430` to `$T5431` and `$T5434` to `$T5435`
in the two already-differing emitters. Their source expressions, complete bytes,
relocation offsets/kinds/addends and stored numeric values are unchanged.
No other complete owner references the new private spellings.

| Current COFF name | Original VA | Binary64 value | Original operand VAs |
|---|---|---|---|
| `$T5431` | `0x47AEA8` | 2.8 | `0x44D1BD`, `0x44D31B` |
| `$T5435` | `0x47AEB8` | 0.004820206304829848 | `0x44D2F3` |

Each original use is a qword `fmul` with a HIGHLOW operand. Both private source
initializers agree with the readonly, file-backed original cells, which have no
base fixups. They are independent eight-byte identities; the intervening
original data and their absolute linked placement are not reconstructed here.
Neither old private name had a configured address. The new explicit bindings
resolve two previously missing correspondences without changing a comparison.

## Candidate selection and remaining scope

Complete-owner trials are retained in `build/lisa-mip-schedule-trials`,
`build/lisa-batch-optimizer-trials`, `build/lisa-batch-frame-trials`,
`build/lisa-batch-flow-trials` and `build/lisa-batch-condition-trials`.
Optimizer resets and frame-option trials did not reproduce the original and
were rejected. The retained form keeps the existing pinned compiler options
and pragma scope. No toolchain, source owner, function range or comparison mask
changes. Formatting was separately recompiled and verified to preserve all 106
candidate code bodies and relocation lists.

The unchanged 924-label zero backing, all layout/numeric assertions and every
established match remain mandatory. Full-function differences remain unfinished:
the batch is 1694/1625, and the numeric consumers remain 326/318 and 368/355.
Fresh workflow completion, all required tests/audits, staged rebuilding and
production linking are required before committing this partial schedule progress.
Native whole-game acceptance and exact executable equality remain open.
