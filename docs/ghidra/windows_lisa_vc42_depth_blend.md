# LISA polygon depth and phase scaling: guarded VC4.2 recovery

The target is IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA 0x400000. The local Ghidra launcher confirmed identity before
instructions/callers were inspected. Authenticated PE decoding independently
covers undefined labels and the complete original extents.
The starting snapshot 40e2fa0518df has 66 relocation-aware matches,
321 differences and 201 blockers. All three functions belong to lisa3d.c.

| Function | RVA | Original bytes | Original complete-body SHA-256 |
| --- | --- | ---: | --- |
| Lisa_EmitTexturedPolygonBatch | 0x4BB90 | 1625 | 80fac63f7d6af73ebfd50efd92e57435fb0046ebc034178559f8a7f90f1d3d70 |
| Lisa_EmitDepthBlendTriangle | 0x4CB20 | 989 | ea8aaf53b5fdd73799f20fc8f4ac11d9962be2605f7e38c648d8edcfe952ad54 |
| Lisa_DrawPerspectiveTrianglePhases | 0x51470 | 629 | a5f7e68bfcfb22157ed2ab0fd8f3b6ac80b8a81d4465ed05e7da6cbb5e9b6f01 |

## Assembly exceptions and precision boundary

The pinned compiler cannot provide the prior C extended floating representation.
The new blocks express original x87 arithmetic, memory widths, stack retention
and spill/conversion boundaries directly. Integer clipping, winding, mip choice,
packet stores/publication, shared-state reloads, row calls and depth bucketing
remain C. Instructions reference named locals/globals and compiler-resolved
field offsets; no original instruction byte array or numeric callee is inserted.
The common _ftol declaration and verified callee correspondence come from the
foundation/race work: ST(0) input, signed64 EDX:EAX result, low EAX consumed.

Both polygon paths multiply a signed32 720-depth value by the binary32 constant
at VA 0x47AEA0. Its authenticated bytes are 8988883b, representing exactly the
float value 0.004166666883975267. The source literal preserves that value; its
emitted object bytes still require inspection once the full unit compiles.
The subtraction uses the existing wrapped-word arithmetic rather than a new
range check. The two paths deliberately have different precision boundaries.

## Batch emitter: retain the public binary32 spill

At VA 0x44BFD8, FILD loads 720-depth. The first vertex's wrapped difference
from mean is computed before FMUL at 0x44BFE2. FILD that difference at 0x44BFE8,
FXCH and FSTP at 0x44BFEE publish the scale into existing float global
VA 0x50DD18. Only then does FMUL at 0x44BFF4 reload the stored binary32 scale
for _ftol at 0x44BFFA. This float publication must not be bypassed by retaining
an extended local factor.

The second and third conversions at 0x44C014..C01E and 0x44C03D..C047 reload
that same public float. The existing C code retains the mean-global rereads,
first/second packet-depth stores and third-depth scratch publication between
conversions. In particular, packet/global aliases can affect later reads;
no cached common factor or mean replaces those reads. All other packet fields,
next-polygon reads and command publication remain unchanged.

Ghidra has no function definition for this body, so its failed function-xref
lookup is not caller evidence. Authenticated selector instructions at
VA 0x44B4D1 and 0x44B538 publish 0x44BB90 into dispatch slot 17 at 0x49C924.
The actual renderer loads a signed-byte opcode at 0x44C27B and calls through
[opcode*4+0x49C8E0] at 0x44C27E. Existing original scene/packet evidence is
retained in windows_lisa_scene_pipeline.md.

## Variant emitter: retain the extended factor between conversions

At VA 0x44CD43..CD57, FILD 720-depth and FMUL the binary32 constant produce
the factor. FILD the first depth difference and FMUL ST(1) then leave the
factor below the conversion operand. _ftol at 0x44CD59 consumes only that top
operand. The second FILD/FMUL ST(1) at 0x44CD71..CD77 again retains the factor.
The third FILD/FMULP at 0x44CD8F..CD95 consumes it before the final conversion.
There is no binary32 factor store on this path.

The new source keeps that live ST(1) value across the integer helper calls and
packet stores. It retains the second vertex depth reread after the first packet
write, the locally retained mean, conversion-result addition and ordered packet
stores. No extra C binary64 spill, range clamp, bounds guard or replacement
renderer is introduced. Four wrapper call sites at VA 0x44CAA8, 0x44CAC8,
0x44CAE8 and 0x44CB08 are reported by Ghidra and agree with the original wrapper
evidence in windows_lisa_scene_textured_variants.md.

## Perspective phases: operand and publication ordering

The upper phase at VA 0x45150E..51537 FILDs short-Y twice, then uses FXCH,
FMUL the upper scale at 0x4B6370, FXCH and FMUL the long scale at 0x4B6364.
It reads the top vertex X before FXCH/FSTP publishes short fraction at
0x4B636C and long fraction at 0x4B6360, in that order.

The lower phase at 0x45161F..51656 first loads long-Y at 0x4B635C, updates
lower length and short-Y, loads short-Y, and multiplies long/short registers
by the long scale and lower length-scale at 0x63B5D8. The middle X read and
lower-length store precede FXCH/FSTP long fraction then short fraction.
The new blocks retain these distinct orders. The phase wrapper neither forces
a precision mode nor substitutes for the actual row function; the caller's CW
is used until a row call changes it. All original row calls and post-call
shared clip/edge reloads remain.

The source's numeric field displacements are checked with new assertions:
row-progress long_y8_8 at offset 16, long_fraction at offset 20, and
lower-gradient length_scale at offset 4. A binary32 width
assertion supplements all existing record and precision assertions. Ghidra
reports no incoming function xrefs here, but authenticated wrapper bytes at
VA 0x45172B are a relative JMP to 0x451470. The phase body's two real row calls
are at 0x45157B and 0x4516D9. Existing ABI/control evidence is retained in
windows_lisa_perspective_parents.md; its historical UCRT receipts are not reused.

## Validation limit and remaining work

Complete production lisa3d.c compilation reports the retained
Lisa_PerspectiveExtendedPrecision assertion and only the pre-existing prototype
warnings; no new diagnostic appears in the three edited functions. No old
assertion was removed or weakened. The three routines remain blocked: no COFF
object, emitted-instruction qualification, native result or byte-match claim
exists yet. Focused comparisons and the full workflow must preserve that state.

Nine precision-dependent routines still require recovery before this guard can
be reconsidered: Lisa_InitPerspectiveGradients, Lisa_DrawPerspectiveRows,
Lisa_UpdateCameraOrientation, Lisa_TransformObjectVertices, Lisa_TransformVertices,
Lisa_BuildVisibilityMatrix, Lisa_CollectVisibleObjects,
Lisa_TransformObjectVerticesPanorama and Lisa_TransformVerticesPanorama.
These partial source changes do not establish a production link, complete
rendering behavior or whole-executable equality.
