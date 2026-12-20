# Native perspective row fragments

Owner lisa, complete decomp/src/lisa3d.c. Scope: Lisa_DrawPerspectiveRows
RVA537DC, with original regions537DC+1111 and53CC8+2174; its phase caller at51470
has two direct calls at45157B/4516D9. The independent149-byte initializer53C33
is excluded from both original and object-region mappings and remains unchanged.
The target SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly Ghidra receipts are in build/lisa-perspective-native-ghidra.json.
Complete876-instruction decoding is in build/lisa-perspective-native-original.txt.

Both original regions form one reachable CFG, with no CALL or indirect branch,
one RET in the first region and four cross-region near JMPs. Two complete /Gy
source fragments reproduce that ownership without slicing a COMDAT, filling
the gap, moving original boundaries, or weakening the comparator. The sampling
fragment at453CC8 is not a separate conventional function or inventory match.
Its two entry modes and two returns share the first fragment's saved EBP stack.
The source branch addends name authenticated instruction starts: compositing
at453CC8+1084 and row advancement at4537DC+475.

Two new correspondences are direct evidence: the second region's authenticated
start453CC8 and the existing g_lisaRasterCommandFrame storage at49C9F0, consumed
by ADD EAX,[49C9F0] at453821. All other existing typed state/callee bindings and
layout assertions remain. Neither binding comes from a guessed compiler operand.

Assembly exception: this native private ABI preserves EBP only, keeps packed
byte/word carries alongside a live x87 stack, interleaves FP instructions with
pixel reads/stores and has precise FNINIT/FLDCW/fault effects. Ordinary C cannot
represent that register and floating stack contract. The two source fragments use
symbolic instructions, checked existing data members and semantic branch labels;
there are no instruction arrays, emit directives, archive-code substitution,
padding recipes or binary patches. The single live original NOP at4540BC is
explicitly identified. The existing local declaration context emits no storage
or instructions in naked code. The unchanged C phase body saves/restores registers
around its two real row calls, while retaining all source state updates.

The complete-unit trial in build/lisa-perspective-native-trials/result.json
matches all1111/2174 original bytes and308 relocation fields. Both region
fingerprints are unchanged. The two fragments together establish one row match,
not two matches or exact executable equality.

## Fresh execution

/tmp/probe-lisa-perspective-native.py binds the actual complete production object
and uses the real separate table constructor in both original/source lanes.
There are486 paired roots:458 returns and28 guarded faults. All876 row instruction
starts execute. Every instruction-start GPR/flags state agrees;109802 FP-boundary
observations additionally compare raw physical80-bit registers, CW/status/tags,
FP instruction/data pointers/opcode and MXCSR. Ordered reads/writes, complete
arena/state/stack bytes, fault addresses and final machine state agree. No source
lane can fall back to original code and no callee is modeled.

Independent mutable-memory pixel and write-width/grouping oracles check374 flat-UV
roots, including90 alias read-after-write dependencies. Other roots cover varied
signed/wrapping UV/depth, infinities/NaNs, edge slopes, clipping, twelve masked
precision/rounding modes, dirty x87 stacks and entry-empty conditions. Guarded
roots cover stack push/return, shared state/frame fields, texture/frame/lookup,
and state revocation at observed FP boundaries. General random-depth pixels have
paired original/source evidence, not a separate arithmetic oracle.

/tmp/probe-lisa-perspective-adapters.py executes both actual emitted three-instruction
PUSHAD/CALL/POPAD windows from the complete phase object. Sixteen roots preserve
all caller GPRs/ESP and independent pixels while executing the real row fragments.
Unknown parent references outside those windows remain explicit and unexecuted;
this is not a claim of complete phase/triangle execution.

/tmp/native-lisa-perspective.py uses pinned LINK, all119 complete production code
owners, the existing code-free metadata and eight real import libraries under
/NODEFAULTLIB. It calls the actual two row fragments and separate149-byte table
constructor, without original instruction bytes, replacement globals or modeled
runtime/geometry helpers. Native Wine execution passes320 roots and62915847 checks,
with52 mutable alias dependencies, all twelve masked x87 precision/rounding modes,
dirty incoming FP stacks, early-empty entry, clipping and full-block/tail output.
Independent C byte expectations check all three real allocated buffers.

Six separate native access violations verify actual instruction/fault addresses,
read/write kinds, DF and partial x87 CW/tag state: saved-CW publication, opaque
short DWORD prefetch, opaque long frame prefetch, short lookup read, unaligned
DWORD output across a protected boundary, and first composited paired store.
The short lookup fault correctly has empty tags after its two retained FSTP stores;
other pixel faults retain live x87 values. The crossing opaque DWORD leaves the
unfaulted frame prefix unchanged. Native normal returns preserve EBP/ESP and
produce CW037F/status0/empty tags, including empty entries. Native MXCSR,
unmasked/pending trap timing, arbitrary module-state aliases and asynchronous
execution are not separately certified by this observer.

Preliminary native receipt:
build/lisa-perspective-native/b262aa4244ae485b99311d1e63623a1c/result.json.
Fresh final and actual-index artifacts must bind their own current inputs and
compiler outputs. The native observer verifies1081 complete production functions
and retains six unrelated private-operand blockers in its own map audit. The
production diagnostic independently proves all1087 complete compiled fragments
with its controlled COFF companion and restores all114 original import lookups.

## Preservation and remaining scope

Baseline d05c2d1 has678 matches,405 differences and one blocker. The row becomes
one new match:679 matches,405 differences and zero blocked reconstructed functions.
Matched code grows154742 to158027 unique bytes;46 inventory rows remain unreviewed.
The inventory still has1130 functions and1084 reconstructed rows. The compiled
function/fragment count grows1086 to1087 solely because one original row now maps
two complete source fragments. It does not add an inventory routine or duplicate
matched bytes. The149-byte initializer and every established match stay intact.

The source row and two phase call sites are the only changed executable statements.
C2 also changes25 already-differing C sibling tuples; their source statements are
unchanged and they remain different, with no new execution/matching claim:

- Lisa_RenderScene RVA466D0.
- Lisa_InitEngineMemory RVA468D0.
- Lisa_CollectVisibleObjects RVA48E70.
- Lisa_TransformVertices RVA49E70.
- Lisa_TransformVerticesPanorama RVA4A3D0.
- Lisa_TransformObjectVertices RVA4A900.
- Lisa_TransformObjectVerticesPanorama RVA4AE20.
- Lisa_EmitPointPacket RVA4B5E0.
- Lisa_EmitIndexedTriangle48 RVA4B770.
- Lisa_EmitIndexedTriangle56 RVA4B980.
- Lisa_EmitTexturedPolygonBatch RVA4BB90.
- Lisa_EmitDefaultTexturedBatch RVA4C2E0.
- Lisa_EmitMipTexturedBatch RVA4C610.
- Lisa_EmitDepthBlendTriangle RVA4CB20.
- Lisa_EmitShadowTriangle RVA4CF00.
- Lisa_EmitShadedBillboard RVA4D0F0.
- Lisa_EmitLookupBillboard RVA4D230.
- Lisa_EmitLinePacket RVA4D3A0.
- Lisa_EmitPayloadLinePacket RVA4D470.
- Lisa_EmitDefaultExtendedTexturedBatch RVA4D550.
- Lisa_EmitAdaptiveTexturedBatch RVA4DC60.
- Lisa_EmitAdaptivePerspectiveBatch RVA4E1B0.
- Lisa_EmitAdaptiveExtendedPerspectiveBatch RVA4E900.
- Lisa_ExecuteRasterCommands RVA4F0E9.
- Lisa_ClearRasterCommand RVA54548.

Preflight and append-only function notes include these measured effects. All118
other code owners, existing data/COMMON storage, headers' declarations, original
ranges/hashes, previous correspondences and compiler/comparison settings are
preserved. Existing named layout assertions, including all37 row operand checks,
remain. No generic inline-table/short-jump comparator exception is introduced.

Full workflow completion refreshes SQLite and both dashboards, followed by tests,
fidelity/export/history/preservation audits and the normal staged rebuild gate.
Zero blockers is a comparison-state milestone:405 different and46 unreviewed
functions, original code/data layout, complete non-code provenance, two clean
identical executable builds and native whole-game acceptance remain unfinished.

## Pure C behavioral port (`0x537dc`, `0x51470`)

Replaced the naked assembly `Lisa_DrawPerspectiveRows` (`0x537dc`, 3285B) and
its owned sampling region `Lisa_DrawPerspectiveRowsSampling` (`0x453cc8`, kept
as a named pure C symbol to preserve `decomp/code_order.json`), plus the four
inline assembly blocks in `Lisa_DrawPerspectiveTrianglePhases` (`0x51470`,
629B), with pure assembly-free C under pinned VC4.2 `/TC` (net -658 lines).

Preserved behaviors:
- 24-bit x87 precision control via `_control87` and `Lisa_CrtPrecision`
  matching `Lisa_InitRasterizerPerspectiveTables`, restoring `g_lisaSavedControlWord`.
- IEEE-754 single-precision round-to-nearest-even via `g_lisaPerspectiveRoundingBias`
  (`12582912.0f`) matching `FISTP` without calling `__ftol`, plus raw magic-bit
  UV deltas on opaque multi-block tails.
- Uses `g_lisaPerspectiveUnitScale - z_ratio` to avoid compiler constant temps.
- Exact 16-pixel block pipelining quirk in both opaque and composited paths:
  each pixel samples `u` before `uv += step` and `v` after `uv += step`.
- Short-span (`<= 16`), exact-16, multi-block + tail, upper-on-left vs
  upper-on-right edge orientation swap, left/right/top/bottom clipping,
  subpixel fractional `y`, and both upper/lower triangle phases.

Verified against `build/production-link/150d5000634145cc93742291dc7e310d/result.json`:
- `lisa-perspective-rows-v1` (`0x537dc`): 11/11 passed, 10/11 detected the
  `row->pixels = (uint32_t)(pixels - 1)` mutation, native exit `0` / `86`.
  Evidence: `build/lisa-perspective-rows/b6fa32b83f814314a32dfca634cfda9f/result.json`.
- `lisa-perspective-phases-v1` (`0x51470`): 8/8 passed, 6/8 detected the
  `edge->lower_delta_y8_8 = lower_length + 1u` mutation, native exit `0` / `86`.
  Evidence: `build/lisa-perspective-phases/48db932825454baea93f056b98b2f6bc/result.json`.

Exclusions: end-to-end gameplay and unmasked hardware fault contexts.
