# Resource fixed-angle rotation builder

RVA `0x5EA20` belongs to the existing `graphics_resources` owner and its complete
production translation unit. The original region is 282 bytes. This batch adds
ordinary C and the original code-order entry; it does **not** establish a match.

## Authenticated evidence

The project-local Ghidra launcher identified the Windows program before reading
instructions. The separate analysis copy supplied the entire matrix builder,
the 412-byte caller at RVA `0x5E880`, and the eight-byte numeric scale at
VA `0x47AEF0`. Independent PE reads authenticated all 702 bytes against target
SHA256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The direct call at VA `0x45E8BB` targets VA `0x45EA20`.
The matrix region SHA256 is
`dae44d9ba58d442b56294df363155843846d55b4a5755b37a9e9c11994fb654d`.

The sole new address correspondence is the binary64 constant `2^-31` at
`0x47AEF0`, emitted from `1.0 / 2147483648.0`. The original signed-integer sine
lookups use the existing table at `0x51BB60`. A quarter phase is `0x40000000`;
mask `0xFFF3FFFF` followed by shift 18 produces a byte offset. No new table,
allocation capacity, guessed address, instruction-byte producer or padding is added.
The nine-float matrix view and all existing public headers remain unchanged.

## Observed arithmetic and memory order

Six integer-to-x87 loads occur in CX, SX, CY, SY, CZ, SZ order before any matrix
write. Each is scaled by `2^-31`. The original eight-byte private frame stores
SZ as binary32 at +4 and SY*CX as binary32 at +0; the other intermediates stay
on the x87 stack. Output floats are written in index order 0 through 8.
These intermediate roundings and ordered accesses matter for aliases and floating
point control modes. The unchecked fixed-angle arithmetic and wraparound remain.

The new function uses a const integer read view of the existing sine declaration.
The complete pinned-compiler comparison verifies that it still emits all six
original direct FILD reads, at the original positions, before the first output
store. Existing volatile declarations and consumers are unchanged. Volatile reads
in this particular C expression instead produced MOV/temporary/FILD sequences.
Two volatile float cells own the observed private frame, without extra cells.
This compiler-specific read view and the two remaining arithmetic differences
require continued scrutiny; source-level expressions alone do not prove equivalence.

## Compiler experiments and remaining differences

Every trial compiled the complete production owner using pinned CL10.20.6166.
The initial C form was 334 bytes. Sixteen table/local-qualifier experiments,
eight private-frame/expression experiments (two struct variants rejected for
invalid generated identifiers), and sixteen operand-order variants were retained
under `build/resource-rotation-*-C-trials/`. No established owner match regressed.
The adopted array-frame form emits 282 bytes, including the three original
four-byte zero-displacement stack accesses. The earlier 279-byte symbolic assembly
trial remains rejected; its three shorter encodings were never accepted or padded.

Strict complete-region comparison still reports **different: 11 bytes**, first
at region offset `0xC1`. At `0xC0`, the compiler chooses ST0/ST4 for the first
product and reverses the two frame operands. At `0xD5`, it chooses ST1/ST5 and
an x87-register load followed by a frame-memory multiply. The original uses
ST3/ST1 and ST4/ST2 respectively, with the observed frame reads. The rest of
the complete instruction stream agrees after evidenced DIR32 address resolution.
No comparison rule, extent, assertion, previous match or original instruction is
changed. These operand choices can affect exceptional values and fault timing;
this function remains unfinished and has no native equivalence claim.

## Validation scope

Workflow completion and the normal actual-index gate rebuild every reconstructed
owner, preserve all 801 existing relocation-aware matches, and record this new
function as different. Database history is append-only; both dashboards and the
SQL/JSON exports derive from the current authoritative database. The inventory
moves from 33 to 32 unreviewed routines, with 296 to 297 differences and zero
blocked comparisons. Unique matched code remains 189782 bytes.

Fresh production diagnostics must retain all 1101 complete code bodies, all four
numeric data producers, five code-free metadata objects and 114 original imports.
Existing source/native and relative-layout checks remain applicable to the prior
matched functions. They do not certify this differing matrix, native game
acceptance, original absolute layout, two clean identical builds, or exact
executable equality. Complete production linking and original layout remain open.

## Follow-up compiler evidence

The named-selection batch retains the same differing C matrix. Further complete
owner experiments include 23 expression forms (six rejected for invalid vintage-C
declaration placement), 23 corrected forms, 15 processor/pragma variants, four
symbolic local-address variants and ten displacement syntax probes (nine rejected
by the compiler). No alternative is installed. G4/GB retain the 11 differences;
G5 produces 300 bytes and regresses 19 owner matches. Corrected C forms still
choose different x87 operands or different extents. Naked C locals resolve through
EBP and cannot stand in for the observed ESP frame; symbolic zero operands still
shorten. The source/compiler limitations remain concrete unfinished work. These
trials do not change the comparison, source flags, private frame or any match.

## Scalar stack temporaries

The complete VC4.2 owner now uses separate binary32 temporaries for SZ and
SY*CX. The loads, stores, stack offsets and memory operands agree throughout
the 282-byte routine after address resolution. Four instruction bytes still
differ. At offsets 0xC0 and 0xC2 the original loads ST(3) and multiplies by
ST(1), while the rebuild loads ST(0) and multiplies by ST(4). At 0xD5 and
0xD7 the corresponding pairs are ST(4)/ST(2) and ST(1)/ST(5).

A Wine harness called the original and rebuilt PE routines using the same
4,096-entry signed-integer table. Its 12,288 calls per image covered all
combinations of three x87 precisions and four rounding modes, with boundary
angles and deterministic mixed phases. Both produced identical nine-word
matrices and x87 status words across the tested cases. Output guards held.
The strict comparison continues to record the four operand differences.

Ordering the local cosine of Z between the cosine and sine of X lets
VC4.2 duplicate SX before multiplying it by CZ for matrix element 3.
The original and rebuilt instructions at offsets 0xC0 and 0xC2 are now
FLD ST(3) and FMUL ST(0),ST(1). The complete 282-byte extent retains
two different operand bytes for element 4 at offsets 0xD6 and 0xD8.
The original duplicates CX and multiplies by CZ there. The rebuild
duplicates CZ and multiplies by CX. Both binary32 temporary stores
and all nine result stores retain their original widths and order.

## Complete x87 schedule

The authenticated 282-byte matrix body and 412-byte caller confirm that
the call at VA `0x45E8BB` supplies the three phases and output pointer.
Declaring CZ before CX lets the pinned compiler duplicate CX at
`0x45EAF5` and multiply it by CZ for element 4. The separate product
and accumulation for element 7 reproduce the in-place register multiply
at `0x45EB20` and the final pop order. The two binary32 spills and nine
ordered output stores remain in their original positions. The complete
function agrees after resolving all twelve sine-table and scale operands.

## Adjacent read-only constants

The original file-backed .rdata span from VA 47AEC8 through 47AF17
contains the two font spacing doubles, the sprite fixed-point scale,
the two joystick calibration doubles, and the rotation, projection and
lightmap values. The four zero bytes after the sprite scale align the
following binary64 field. None of the 80 bytes contains a relocation.

Ordered read-only contributions keep these definitions with their established
source owners in the reconstruction. LINK aligns the first joystick field
after the sprite float. The production link verifies the offsets and owners
of all twelve symbols and compares the entire span against the authenticated
image, including the alignment gap and the zero float after the unit value.
