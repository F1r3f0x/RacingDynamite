# LISA x87 foundations for pinned VC4.2: partial reconstruction

> Subsequent source progress: the [depth/phase recovery](windows_lisa_vc42_depth_blend.md) addresses three routines from the twelve-function foundation checkpoint below. Nine precision-dependent routines remain, and the complete-unit guard is still intact.

Target IGN_WIN.EXE SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
image base VA 0x400000. Local Ghidra get_program_info confirmed this identity
before instructions and callers were inspected. Undefined labels were examined
in authenticated PE disassembly; failed Ghidra lookups are not decompiler evidence.
The starting snapshot 1bfa5c8b4af1 has 66 relocation-aware matches,
321 differences and 201 blockers among 588 reconstructed functions.

## Scope and original extents

All four functions remain in the existing lisa owner and complete lisa3d.c.
Their established ranges and fingerprints are unchanged.

| Function | RVA | Bytes | Original complete-body SHA-256 |
| --- | --- | ---: | --- |
| Lisa_CreateDynamicObject | 0x46D90 | 285 | 5138ea38cefc534dabee6dc9e3b7f044b3862c27c0cb67a0ff5690ba58333900 |
| Lisa_SetCameraViewport | 0x471E0 | 146 | e21c4343e88b343bec26c892f342097c930927e2b0e859dee2597d8d75fff1fe |
| Lisa_GenerateMipmaps | 0x47280 | 830 | f80d9fd72a38de85a68a58108a5cd8931f8604e359881314797d5aed1204307d |
| Lisa_InitRasterizerPerspectiveTables | 0x53C33 | 149 | 39bf3f4da500dc1d262f4e48a98823156e422532425920a18ac2a6ca8f0abe7f |

These are documented assembly exceptions for x87 register arithmetic, conversion
boundaries and raw control/status behavior which eight-byte C long double and
the old modern-CRT adapter cannot express faithfully on the pinned compiler.
Only the relevant arithmetic/control sequences use named assembler instructions.
Integer control flow, allocations, loops and state interfaces remain C.
There are no instruction byte arrays, copied prologues, numeric callee addresses
or fabricated match results. Existing record/target behavior is retained as the
reconstruction requirement, not claimed proved by historical component receipts.

## Dynamic-object radius

Original VA 0x446E65..6E7D loads vertex Y, X, Z as signed DWORDs, exchanges
X into ST(0), squares X, exchanges Y into ST(0), squares Y, adds it into
the X-square register, squares Z and adds the sum before FSQRT and the
conversion call to VA 0x46950C. The new block uses that exact floating operation
order without binary64 C intermediate spills. The declared _ftol C helper takes
its input implicitly in ST(0) and returns signed64 in EDX:EAX; only EAX is used.
Its original and pinned ABI evidence is retained in windows_race_vc42_x87.md.

The signed-wrapped L1 prefilter, empty-mesh radius -1000, low-WORD result,
cursor/sentinel behavior and ordered record copies remain. New vertex Y/Z
assertions supplement the existing twelve-byte vertex and 42-byte object checks.
Ghidra callers include menu setup at VA 0x40CD43, scene/racer setup at
0x41B797/0x41B961 and the existing skid/scenery creation paths. Original
contract/layout evidence remains in windows_lisa_dynamic_object.md.

## Camera viewport stack

VA 0x4471E0..71FC starts with FILD width, FILD height, FLD factor0,
FMUL ST(2), FLD factor1, FMUL ST(1). The first _ftol consumes the projection
value while leaving scaled width, height and width live. The camera pointer at
VA 0x63C5F0 is read only after that call and retained for all five stores.

The Y path at 0x44720D..721D duplicates height, multiplies factors2/3 and
converts. The remaining height register is multiplied by factor4 before Y is
published. FADDP and factors5/6 then produce depth. After its conversion,
FXCH/multiply by binary32 half precedes the depth store. Another conversion,
multiply by half and ordered center-X/center-Y stores consume the final values.
The new source expresses these stack transitions across integer helper calls;
no C long-double locals substitute for the live registers. Width/height parameter
names avoid the assembler WIDTH operator without changing the public ABI.

The seven original binary64 factors at VA 0x47ADD0..47AE00 and binary32 half
at 0x47AE08 were read from the authenticated image and agree with the retained
source values. All existing camera field assertions remain. Ghidra identifies
caller VA 0x43E5A9 inside Lisa_Init. Details remain in
windows_lisa_camera_viewport.md.

## Mipmap progress arithmetic

The original computes the wrapped signed progress*3 before calloc at VA 0x4472C2.
FILD at 0x4472DF precedes allocation-registry publication, FMUL at 0x4472F0
uses the binary64 value at 0x47AE10, and FST at 0x4472FA publishes binary32
estimate without popping the extended conversion input. _ftol follows at
0x4472FE. That distinction is retained: FSTP or converting the reloaded float
would change the result. The progress value is captured before the allocator.

The estimate-doubling sequences at 0x447324..7332 and 0x44751D..752B
reload binary32 estimate, multiply the binary32 factor at 0x47AE18, FST back
to estimate and convert the still-live ST(0). Authenticated operand bytes are
000000000000803f for 0.0078125 and 00000040 for 2.0f. Busy-loop limits,
wrapped arithmetic, allocation accounting, filter selection, more-than-five-level
ownership and final pointer publication are unchanged. Ghidra callers include
VA 0x40CC5A and scene loading at 0x41B525/0x41B58C/0x41B5B8. Original producer
evidence is retained in windows_lisa_texture_producer.md.

## Perspective initialization and control word

The original begins at VA 0x453C33 with FNSTCW into 0x4B6334, masks only
precision bits 8/9 into 0x4B6336, and executes FLDCW. No synthetic conversion
through SSE-aware CRT encodings is needed. The source now uses those raw
operations and removes the otherwise unused __control87_2 declaration/call.
Other remaining precision routines and their _control87 calls are not covered
by this conversion.

For indices16 down to1, FILD scratch15, FIMUL the published ascending counter,
and FISTP generate the step table. FLD1/FIDIV the published descending index and
FSTP generate reciprocals. Index0 uses the original non-popping integer FIST
into the reciprocal slot and FISTP into the step slot. It then publishes
scratch4096, FILD/FSTP scale, and restores the complete saved word using FLDCW.
No pending exception is cleared, no rounding mode is assumed, and no C builtin
lrint or modern-CRT query substitutes for those instructions. A new four-byte
scratch assertion supplements the retained layout checks.

Ghidra has no function definition for this label. The authenticated initializer
at VA 0x44F0AF loads callback-table base 0x4ABE6C and calls through it at
0x44F0BD. The ninth slot at 0x4ABE8C contains 0x453C33, followed by a null
at 0x4ABE90. These file-backed pointers were read directly and checked. The
existing C callback ABI is still an adaptation; original private register ABI
and instruction equality are not established by this source change. Original
startup evidence remains in windows_rasterizer_initialization.md and
windows_lisa_perspective_parents.md.

## Validation boundary and remaining prerequisite

The complete pinned translation-unit compile reports the retained
Lisa_PerspectiveExtendedPrecision negative-size assertion and the pre-existing
prototype warnings. It reports no new diagnostic in these four functions.
No assertion was removed; three operand-layout assertions were added.
The module is still blocked and no COFF object or match claim exists for these
functions. Emitted instruction/constant objects must be inspected when the whole
unit becomes compilable. Historical behavioral harnesses/receipts are not reused.

Twelve precision-dependent functions remain: Lisa_InitPerspectiveGradients,
Lisa_DrawPerspectiveRows, Lisa_DrawPerspectiveTrianglePhases,
Lisa_UpdateCameraOrientation, Lisa_TransformObjectVertices,
Lisa_TransformVertices, Lisa_EmitTexturedPolygonBatch, Lisa_EmitDepthBlendTriangle,
Lisa_BuildVisibilityMatrix, Lisa_CollectVisibleObjects,
Lisa_TransformObjectVerticesPanorama and Lisa_TransformVerticesPanorama.
The complete-unit guard must stay until all have evidence-backed replacements.
This is partial source reconstruction, not completion of any blocked routine,
native rendering acceptance, a production link or exact executable equality.
