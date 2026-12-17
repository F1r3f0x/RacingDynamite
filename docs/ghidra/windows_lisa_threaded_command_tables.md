# LISA command dispatcher and initializer tables

For the current C entries at slots 0, 1, 2 and 19, see
[command behavior and private adapters](../ports/lisa-lookup.md). The
instruction sizes and earlier adapter arrangements below record historical
matching work. The dispatcher itself remains open.

The dispatcher at RVA 0x4F0E9 takes its context in ESI. The menu and race
bridges call that register entry. The original saves all registers, publishes
the context, reads the list into EDI, and writes the framebuffer, lookup
pointer and clip bounds. At VA 0x44F17D it reads the next packet into ESI,
publishes it and advances EDI by four. An empty slot restores the caller
and returns zero. The opcode load and the indirect JMP at 0x44F18F occur
without an adapter stack frame or an opcode bounds check.

The JMP indexes writable DWORDs at VA 0x4ABE10. The 23 command pointers
occupy 92 bytes. Eight entries share the invalid-command return and
opcodes 20 and 21 share the perspective handler. The next 40 bytes at
0x4ABE6C hold nine initializer pointers and a null terminator. The complete
121-byte initializer at RVA 0x4F070 independently references that address.
All 32 nonzero pointers have original HIGHLOW relocations.

The source retains the native context and packet registers through dispatch
and uses a writable array of instruction pointers. Entries for handlers with
a reconstructed C calling convention enter assembly adapters in the dispatcher.
The clear adapter supplies its cursor structure and the lookup triangle
retains its ESI entry. The independent table producer uses a byte-address
declaration for the dispatcher so VC++ 4.2 emits the interior addends.
The 132-byte aggregate also preserves the unchecked adjacency of the
initializer table. Recovering the direct threaded bodies and the original
positions of their entries remains necessary for whole-image equality.

VC++ 4.2 placed two standalone arrays 96 bytes apart, including with
one-byte packing. The single aggregate has member offsets 0 and 92.
Two COFF data labels export those fields for the existing typed consumers.
Publishing the labels leaves all compiled sections and relocation records
intact. The full dispatcher shrinks from 563 to 364 bytes. Its first 184
bytes through the invalid-command return match after relocation. The
complete original extent is 250 bytes and remains different.

The production link places the initializer array directly after the command
array. The 62,508-byte context contribution still links separately. In the
original, the context ends at the first command-table slot. The 12 writable
line tables referenced inside the drawing handlers are separate layout work.

## Threaded point entries

Opcode 1 enters the complete 82-byte point handler at RVA 0x50630.
Opcode 2 enters the 76-byte lookup-point handler at RVA 0x53790.
Both read ESI directly, perform four signed 8.8 clip comparisons, and
read the row and frame pointers only on a visible pixel. Opcode 1 combines
a color and shade byte before reading the lookup table. Opcode 2 retains
the high word of its pointer, inserts the packet color into BH, and reads
the destination pixel into BL before looking up the replacement.

Every exit is a near JMP to the packet loop at dispatcher offset 0x94.
VC++ 4.2 emits a REL32 relocation with this addend on an unconditional
symbolic JMP. The original table entries point directly at these routines.
The producer uses the actual function symbols for both slots. The staged
comparison verifies both full functions, and the linker checks both live
branches against the verified dispatcher entry. Removing the two cdecl
adapters reduces the hub from 364 to 340 bytes. Other adapted destinations
retain their own table slots and the complete hub remains different.

## Threaded rectangle clear

Slot zero targets the 187-byte clear at RVA 0x54548 directly. ESI supplies
the packet and EDI remains the live list cursor. The code reads the same
lookup byte four times while building the fill DWORD. Each iteration stores
four DWORDs before decrementing the block count. A rectangle narrower than
16 pixels therefore underflows that count and keeps writing. The row finish
adds the live skip to EAX once and to ESI twice, then decrements the rows
field in memory. Its final REL32 JMP returns to dispatcher offset 0x94.

The clear has no cursor structure on the stack. Removing its 24-byte
adapter also puts two continuation jumps within short-branch range. These
changes reduce the dispatcher from 340 to 310 bytes. The table and production link checks
verify the direct clear address, its complete function and its linked
continuation alongside both point commands.

## Transformed quad and command slot seven

The slot at VA 0x4ABE2C points to the CALL at VA 0x44F1A1. It passes the
quad packet in ESI without a stack argument. The 631-byte subroutine at
RVA 0x55648 saves EDI, reads the source through EBP and the matrix through
ECX. Its eight signed products take bits 16 through 47 of EDX:EAX by moving
DX into AX and rotating EAX. The work record retains all four translated
vertices. The subroutine constructs two triangle packets in the same
temporary and submits them to RVA 0x4FF60. It reloads the temporary and the
live work fields after the first call, then restores the list cursor and
returns. The earlier 700-byte C version used a stack argument and compiler
temporaries. Symbolic assembly preserves the original register and fault
schedule as well as all 631 instruction bytes after relocation.

The slot-seven wrapper is seven bytes. Removing its redundant argument
and cursor handling puts all six native call wrappers back at their original
offsets. The first 250 dispatcher bytes now agree after relocation. The 54
remaining bytes adapt the three line and two triangle command bodies, so
the 304-byte complete dispatcher remains different.
