# Windows interpolated shade and destination-lookup lines

Target: authentic `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base `0x400000`. Local fingerprint and Ghidra reachability are checked;
the active authentic program is the user-provided assumption, not independently
verified identity. Original compiler and source filenames remain unknown.

## Complete command extents

| Opcode / reconstruction name | RVA / VA | Bytes / instructions | Exclusive end VA | SHA256 |
| --- | --- | --- | --- | --- |
| 12 / `Lisa_DrawRasterShadedLine` | `0x549A3` / `0x4549A3` | 3235 / 790 | `0x455646` | `22070a7f3ce50dcfdee7b95f5e067313fb408057327b0b2d1bc1653dc75fe681` |
| 13 / `Lisa_DrawRasterLookupLine` | `0x4F1FB` / `0x44F1FB` | 3357 / 853 | `0x44FF18` | `a48acdd578b75afeb5f6918217040e74ee0ec69b90a840cacbebe8455702561b` |

Both are private ESI packet entries with a threaded JMP to hub `0x44F17D`;
they preserve EDI, EBP and ESP, with no calls or RETs. Full contiguous CFGs
include all computed-table targets: indices1..4 specialized,5..604 steep or
5..1404 shallow generic; index0 is a null instruction target. Earlier graphs
that stopped at those jumps were incomplete. DEV-007 adapts entry/continuation
to typed packet arguments and C return; private scratch GPR/flags are not
outputs. DEV-009 uses the existing immutable C line-role arrays for the identical
selection sequences, retaining separate direction and pixel operations.

## Layout and behavior

Each packet is 40 bytes: opcode, two 12-byte endpoints (X/Y8.8 and an opaque
word), a color DWORD (12) or lookup pointer (13), and two shade DWORDs. X1/X2
are read/shifted before shades. Reversing X swaps shades before publishing
the wrapped delta and current value. Command12 replaces BH of the initial
shade with color byte0, then adds the palette pointer; high bits and carries
are retained. Command13 copies the complete lookup pointer. Y1/Y2 are read
later, then coordinate ordering and original integer clipping execute.

Each owner has a 28-byte block: four clipping coordinates, Q31 ratio, lookup
pointer and shade delta. These start at `0x4B6530` (12) and `0x4ABE94` (13).
Distinct 12-byte step blocks at `0x4BA424` and `0x4AFD88` contain fraction,
minor count, major quotient and shade step as WORDs, then current shade DWORD.
All are initially zero. Width-step B (`0x4BA41C..423`) and C (`0x4AFD80..87`)
are existing backing and are reused; command12's step block ends immediately
before quad work at `0x4BA430`. No overlapping or duplicate cells are created.

Geometry clipping retains the flat-line calculations and exact publication/
reload order, then updates the attribute: removing an end scales the delta
by the signed high product of doubled delta and Q31 ratio; removing a start
also computes old end minus the new delta. Rendering does not write the local
interpolated shade back to global current shade. Signed32 IDIV computes the
step before the original DX:AX/CX-or-BX 16-bit slope divisions. Publication
order differs by quadrant; shallow count precedes IDIV. Table-index high bits
also differ by path and are not blindly copied from command11.

Each pixel advances only BX with a fresh shade-step WORD read. Command12
uses BH as the low lookup-address byte, then writes the palette byte.
Command13 sets DH from BH and DL from the existing destination byte, reads
that lookup entry and writes it back. All pixel stores are bytes. Optimized
paths retain their exact width/width-step reads; the flat-line WORD batching
and width caches do not apply here. No invented interpolation, blend formula,
success guard or replacement line algorithm is introduced.

## Validation limits

`uv run tools/verify_lisa_attribute_lines.py` compiles the complete Lisa module
as strict 32-bit C89. Each command passes 560 differential roots: command12
has 96,578 ordered data/state/selector events and command13 has 111,483; each
includes eight memory faults and two integer faults. All40 computed entries
and 12 clipping entries are asserted covered. Cases include signed/wrapped
attributes, color/pointer carries, all optimized quotients/directions, clipping,
valid table endpoints, null selectors, source/palette/frame aliases, and
persistent cross-family state. Existing quad work/temporary buffers are guarded.
Only verified original table labels normalize to C roles; caller pointers and
other state bytes remain literal.

Each routine passes 563 native pairs, with eleven access violations and two
divide faults. Three extra first-read cross-page DWORD cases per routine are
separate hardware measurements for Unicorn2.1.4's protection gap. Real original
CRT/table/width-step initialization, relocated original instructions and a
forced-relocated C DLL execute; hardware breakpoints observe the real hub
without instruction patches or assembly. Whole1MiB caller RAM and all2644
selected state/guard bytes compare, along with normal original EDI/EBP/stack,
C saved registers and x87 control/tag. Native state persists across cases,
including fault prefixes and the transition between families. Both packet/
state layouts, zero new-work initializers and complete selector arrays are
checked. Shared completion supplies the current full-suite proof, authoritative
audit and synchronized export snapshot.

One synthetic vertical 65,536-count case inherited from the flat-line matrix
is not a parity case here: these commands retain the major count's high word
in EBX, placing that index outside every recovered table. The difference is
recorded explicitly rather than treating it as flat command11's index0.
Logical table indices0..604/1404, including null0, have the scope above.
Arbitrary out-of-table indices, foreign
targets, module-global aliases/concurrency and private fault GPR/flags/stack
equality require separate evidence. Component proof cannot establish the full
dispatcher, scene/frame integration or native game startup, menus, rendering,
input, audio and representative races. Raw/instruction/linked equality and
original compiler identity remain unestablished.

## Source-built writable line tables

The lookup, flat and shaded line handlers at RVAs 0x4F1FB, 0x51747 and
0x549A3 each dispatch through four adjacent writable pointer arrays. Their
banks begin at VAs 0x4ABEB0, 0x4AFE06 and 0x4B654C respectively. Within
each bank the order is downward steep, downward shallow, upward steep,
upward shallow. Each indexed JMP uses EBX scaled by four. The steep arrays
have 605 slots and the shallow arrays have 1,405. Slot zero is null,
quotients 1 through 4 enter distinct specialized loops and all remaining
slots enter the corresponding generic loop.

The complete C data owner in `decomp/metadata/lisa_line_tables.c` gives
each destination as a byte offset into its line handler. Pinned VC4.2
emits 48,240 writable data bytes with 12,048 DIR32 relocations to the
three external handler symbols. Each bank occupies 16,080 bytes. The
original three banks are separated by other writable state. The verifier
checks each bank at its own original location, including null entries,
complete pointer addends, instruction boundaries, all twelve original
JMP operands and the loader relocation at every non-null slot.

The current compiled line routines still use shared selector arrays and
have different internal layouts. Resolving the original offsets against
those compiled routines would jump into unrelated instructions. Production
linking still requires verified compiled destinations for all sixty labels
and the original bank placement.

## File-backed state around the dispatch banks

The original lookup bank ends at VA 0x4AFD80. The flat bank begins at
0x4AFE06. The 134 intervening bytes are writable, zero in the file and
free of base relocations. The pinned C producer describes the complete
interval with two-byte packing. Its final alignment byte is at 0x4AFE05.

| Original VA | Size | Field | Instruction establishing the address |
|---|---:|---|---|
| 0x4AFD80 | 8 | Lookup width steps | 0x44F1E8 stores the forward step |
| 0x4AFD88 | 12 | Lookup line steps | 0x44F2D6 stores the 16-bit fraction |
| 0x4AFD94 | 88 | Flat triangle scratch | 0x4506CB loads the vertex copy destination |
| 0x4AFDEC | 4 | Reciprocal table address A | 0x45068C publishes the address |
| 0x4AFDF0 | 20 | Flat line clipping scratch | 0x4518E4 saves the first x coordinate |
| 0x4AFE04 | 1 | Flat line color | 0x451757 stores the lookup result |

The other four file-backed definitions are the lookup clipping record
at 0x4ABE94 (28 bytes), flat line steps at 0x4B3CDE (6 bytes), shaded
clipping record at 0x4B6530 (28 bytes), and shaded line steps at
0x4BA424 (12 bytes). The flat and shaded step records immediately
follow their respective eight-byte width-step pairs. The two attribute
line handlers each address seven DWORD offsets in their clipping record
and four WORDs followed by one DWORD in their step record. The flat
handler addresses five DWORDs of clipping state and three WORDs of step
state. The original relocations and public COFF references identify all
these field offsets. The 88-byte flat triangle record also supplies the
three vertex destinations to the original REP MOVSD.

## Production flat-line command

The complete 2,242-byte flat-line entry at RVA 51747 receives the packet in
ESI and preserves the command-list cursor in EDI. Its four quotient tables
occupy 16,080 writable bytes at VA 4AFE06. The indexed jumps at RVAs
51819, 51855, 51895 and 518D1 use EBX, including its upper word. The
quotient-one through quotient-four kernels have distinct store schedules.
The general kernels reread the shared step count. The clip exits and drawing
loops resume the packet list at VA 44F17D.

The previous C implementation called through a stack adapter and dispatched
through shared integer selectors. Neither operation supplies the original
register entry or the twenty addressable loop destinations. The assembly
uses the original mutable clip fields, register widths, named control-flow
labels and one-bit shift forms. The pinned compiler retains the native
block order with the two C labels around the upward clipping test.

VC4.2 rejects a conditional cross-COMDAT jump with an explicit interior
addend (C2405). The six clip exits therefore use the packet-loop symbol.
Before linking, the symbol is bound to the compiler's own next_command
label in the complete dispatcher. All compiler sections and relocation
records are checked unchanged. Opcode 11 points directly to the handler.
Each of the bank's 4,016 non-null words has a HIGHLOW relocation. The linked
verifier checks the destination of every slot and all four table operands.

## Production lookup and shaded commands

Opcode 13 enters the 3,357-byte lookup handler at RVA 4F1FB.
Opcode 12 enters the 3,235-byte shaded handler at RVA 549A3. Both take
the packet in ESI and leave EDI as the list cursor. Each command writes
its own clip and fractional step fields. They share the clipping, shade
interpolation, quotient dispatch and drawing schedules. The shaded command
forms its palette base using the packet's color byte and puts BH in DL at
each pixel. The lookup command takes a base pointer from the packet,
puts BH in DH, and reads the destination pixel into DL before the lookup.
Both then fetch the palette byte, store it and advance the low shade word.

The shared assembly body preserves the original signed divide, partial
register updates, direction-specific loops, mutable quotient targets and
cross-command exits. VC4.2 local size optimization and two C labels retain
the one-bit shift encoding and the upward clipping test's block order.
The production link includes all three C pointer banks. It checks every
null slot, all 12,048 HIGHLOW relocations and all twelve indexed jumps.
The rebuilt banks have their own linked addresses. Absolute placement
and the intervening state regions remain part of whole-image layout work.
