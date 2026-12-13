# LISA signed high-product and carry recovery

Owner: the complete existing `lisa` module, decomp/src/lisa3d.c. Original source
filename/TU boundaries unknown. Target IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

| Semantic owner | RVA | Original bytes | Prior source | Current source |
| --- | --- | --- | --- | --- |
| Lisa_InitRasterGradients | 24e000 | 500 | 1503 | 1349 |
| Lisa_ClipRasterEdgeToViewport | 24e530 | 539 | 2255 | 1875 |
| Lisa_ClipRasterLeftEdgeToViewport | 24e8a0 | 314 | 1058 | 908 |
| Lisa_DrawRasterFlatLine | 51747 | 2242 | 3410 | 3243 |
| Lisa_DrawRasterShadedLine | 549a3 | 3235 | 3996 | 3713 |
| Lisa_DrawRasterLookupLine | 4f1fb | 3357 | 4034 | 3753 |
| Lisa_DrawShadedTriangleRows | 535ab | 485 | 1745 | 1733 |

All seven remain DIFFERENT; no COMDAT is shortened, padded or mapped to a prefix.
Full existing FPO/code-range hashes, all source instructions and original extents
are retained in build/lisa-high-word-affected-scope-next.json and
build/lisa-high-word-affected-original-next.txt. Original code in the non-execute
STACK region is the already-authenticated called code; no PE flag is changed.

Read-only Ghidra identity is retained in build/lisa-high-word-next-ghidra.json.
The six requested function queries all return FUNCTION_NOT_FOUND in this project;
they are not successful decompilation/disassembly/xref evidence. Complete PE
instructions and prior extent/ABI documents provide the actual evidence here:
windows_lisa_edge_geometry.md, windows_lisa_flat_line.md,
windows_lisa_attribute_lines.md and
windows_lisa_basic_triangles.md. Failed Ghidra lookup does not permit a guessed
boundary or callee. The original complete extents remain unchanged.

## Callers and actual arithmetic

Original opcode-table HIGHLOW pointer slots4abe3c/40/44 identify the flat,
shaded and lookup line entries451747/4549a3/44f1fb. Shaded triangle command
calls the row renderer at4532eb,45336d,4533c6,4534b7,4535a0. Packet/left builders
call the respective clippers at64e29f and64e3bd. Triangle phase calls to the
gradient initializer include450106,4503df,45221b,452519,45299d,452c6d.
Authenticated decoded direct edges and relocation-bearing pointer slots are
retained in build/lisa-high-word-callers-next.json. This is not a complete
reachability or original scratch-register-liveness proof.

Original high-word consumers use one-operand signed IMUL and consume EDX.
Examples are64e050/64e064/64e076,64e558,64e8c7,45192d,454bdb and the lookup
line equivalents in the complete decode. Their parents do not call a wide-shift
helper. The old C expression sign-extends the first word but zero-extends the
ratio. For a high-bit coefficient this also changes behavior: input1 times
ffffffff yields original highffffffff versus old C high0. Valid clipping ratios
are31-bit, but saved line-work coefficients are raw DWORDs; no new mask/check
may replace the original signed instruction.

Documented arithmetic assembly exception: capture both DWORD operands in normal
C locals, MOV the first into EAX, signed IMUL the second, MOV EDX back to the
C result local. This is49 small arithmetic expressions, not opaque instruction
blobs, naked wrappers or copied original code. The compiler still owns function
prologues, epilogues, control flow and stores. It preserves full signed product
semantics without C64 multiply/shift helper calls. No new callee, fabricated
original address, layout assertion removal or comparison relaxation is involved.
The same recovered operation replaces the three duplicated gradient expressions.
Other fixed16 products still use their actual existing _allmul dependency.

Pinned complete-TU C trials are retained. Global and local two-word unions remove
the shift call but retain multiply helpers and perturb other compiler outputs;
a four-byte C memcpy view also removes it, but enlarges three line parents.
They are not retained as production source. Those trials establish the pinned
lowering limitation rather than claiming a missing original helper address.

The row pixel loop keeps its unsigned64 sum of shade, step and prior carry.
On this locked little-endian x86 target, a fixed four-byte memcpy from offset4
selects its high DWORD. The compiler emits only integer instructions, with no
memcpy or wide-shift call. This copies runtime numeric data, never instructions.
It preserves the original ADC recurrence at45377c, including carry into the
next pixel. Incoming CF from arbitrary invalid/wrapped workspace layouts and
complete original private flags remain outside current whole-renderer proof.

Before this change the complete object referenced __aullshr50 times and _allmul
49 additional times for these high-word products. Those50 shifts and49 product
helper calls disappear; no replacement unresolved name is introduced. Remaining
source-vs-original differences, dispatcher ABI adaptations and production
link/layout are unfinished reconstruction.

## Fresh execution and preservation scope

Complete focused object fa97e55c11bf410aa3326725709c17f7, SHA256
9f812f13808bb3268d0412efef25cd69525a71d69eb3bd6ad5039a6327837d49,
is used directly in both current probes; there is no extracted-function C build.

build/lisa-high-word-operations/3a9194763d2046fe810a2c3650c1512a retains377 signed
input pairs over all49 source blocks and55 original IMUL sites, plus8946
carry cases and123727 checks. Full product words, signed overflow flags, actual
result stores, original ADC carry and actual compiled row sum/carry agree with
an independent integer oracle. Original instructions are only execution evidence,
not production output. These bounded spans do not certify the complete renderers.

build/lisa-high-word-parent-emulation/86e59ed13ee146a289da45bc343c9090 retains
7200 complete-function pairs and43558 checks for the two viewport clippers and
gradient initializer, including2006 divide-error pairs. It compares complete
public fixtures, exact ordered writes and fault-visible state, varied wrapped
attributes/geometry and four stack alignments. Remaining fixed16 products execute
the actual complete production crt_arithmetic object, whose _allmul is a full
52-byte match; source execution is forbidden from entering original code.
The emulator CPU context is restored between cases so a prior divide trap cannot
leak into a subsequent case as a spurious double fault. No substitute helper,
default CRT or native game/dispatcher acceptance is claimed.

The complete-TU compiler also changes28 other currently differing function bodies;
all35 measured bodies were explicitly preflighted and their full original ranges
inspected. These secondary effects are not silently called byte-identical.
All seven established LISA matches and all other HEAD matches must be preserved.
Full runtime data, initializer relocations and logical BSS/COMMON extents must
remain unchanged; compiler-local label renumbering is checked against actual
definitions, not guessed temporary-number offsets. Other64 complete units must
remain unchanged. Current full/staged objects must agree with the tested object.
Both remaining mapping blockers, all byte differences, original register liveness,
native complete rendering, linking/layout and exact executable equality remain open.

## File-backed shaded triangle workspace

The original writable data section contains the zero-initialized 56-byte
command copy at VA 0x004B3CE8, the 108-byte edge and shade state at
0x004B3D20, and 600 consecutive 16-byte row records at 0x004B3D8C.
All 9,764 bytes are present in the file. The command handler at RVA
0x52ECB copies and updates the packet and state. The row renderer at
RVA 0x535AB walks the records with a 16-byte stride and restarts at the
first record for the pixel pass.

The source definitions now emit all three objects in writable file-backed
data. The packet and state have the original relative offset. VC4.2
inserts four alignment bytes between the state and the row table.
A single aggregate achieved the original offsets in a complete-unit
trial but changed code generation outside these two routines. Both
renderer bodies and the four-byte layout difference remain open.


### Shaded row table offset

The authenticated work state starts 56 bytes after the packet. The 600
row records begin another 108 bytes later, at packet offset 164. The
previous independent array definition placed them at 168. The packet
address is eight-byte aligned in the original file. All 9,764 bytes of
the region are initialized file data. The two native routines contain
171 relocated operands referencing 32 distinct addresses in the region.

The numeric producer and section-relative labels preserve the three
relative offsets and original type sizes. Production linking verifies
the file-backed range, its initial contents, and each label against the
actual PE and map. Both renderer bodies remain different.

### Shaded row clipping and lookup base

At RVA `0x535AB`, vertical clipping compares signed 32-bit row indices.
Horizontal clipping compares BX or CX with a signed 16-bit bound. The
subsequent row width and framebuffer delta use the full 32-bit values.
The source keeps the packet, row and shared work accesses volatile and
holds intermediate arithmetic in ordinary locals. VC++ 4.2 emits 800 bytes
for the complete row routine, down from 1,732. The original takes its
packet in ESI and occupies 485 bytes. Its caller saves and restores ESI
around the call at VA `0x004532EB`.

The dispatcher loads the lookup-table pointer from context offset 12 and
stores it at VA `0x0049C9F8` at instruction `0x0044F103`. The shaded
row loop adds that cell to the shifted packet color at `0x00453753`.
The original cell occupies four zero-initialized bytes in the writable
data section. Eight HIGHLOW operands resolve to its address, at RVAs
`0x4F105`, `0x50675`, `0x509EE`, `0x50E92`, `0x51751`,
`0x53755`, `0x545A9` and `0x549CE`. These reads and the dispatcher
store identify the existing source pointer `g_lisaRasterCommandLookup`.
