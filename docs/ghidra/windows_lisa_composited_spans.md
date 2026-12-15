# Windows Lisa destination/texture lookup span rows

The current production entry is complete pinned-VC4.2 C with a cdecl cursor;
the composited parent now calls it directly. See the
[reviewed C pipeline and limits](../ports/lisa-composited-spans.md).
The earlier reconstruction, native probes and register-entry recovery below
remain historical evidence, including the former assembly implementation.

Authentic IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782,
base400000. RVA558C0 / VA4558C0,232 bytes through RET4559A7, SHA256
1d8d0e706be348f30cd308aac6b7c529fb154d3f14359077541e314998423b6f.
Complete aligned CFG, both return paths and direct branches independently
verified; no FPO record or overlap with active inventory. A separate complete
opaque span begins559A8. Ghidra MCP responds, with authentic active target a
user operating assumption, not an automated loaded-program fingerprint.
Local target fingerprint and raw instruction/data evidence are verified.

Verified direct call operands: 0x4501c0, 0x4501ff, 0x4502b3, 0x45030a, 0x4504a9, 0x4504ef, 0x4505b3, 0x45061b.
Original ABI matches the shared row cursor: EAX left-edge pointer, ESI12-byte
sampling packets, EDI frame row, EDX count; EBX texture cursor/ECX fraction are
clobbered outputs, EBP preserved. EDX output also carries the last lookup result
in DH, so do not treat its low16 bits as an independent signed row count.
DEV-007 adapts these six fields into a valid disjoint C cursor, not a claim that
the original leaf is cdecl. The existing packet/cursor and three texture globals
are shared with the opaque consumer; do not duplicate their storage.

The extra pointer at VA4BA580 starts zero. Its low16 address bits are replaced
with destination byte in AL and sampled texture byte in AH, then one lookup
byte is fetched. This describes table indexing, not an assumed alpha/lighting
formula. The caller supplies the real table. Source iteration must retain
right-to-left destination preloads, texture-coordinate carry and delayed byte
writes, including four-pixel unrolling and its tail. Original subtracts/DECs
width before testing sign; wrapped extreme widths differ from a simple width
<=0 guard. Unlike the opaque leaf, this body does not prefetch packet[2].
Original row width49CA3C is reloaded each row.

## Production C89 and actual evidence

The complete body is reconstructed directly in lisa3d.c. It borrows the verified
12-byte LisaOpaqueSpanPacket and24-byte LisaOpaqueSpanCursor ABI; the old name
identifies the first reconstructed consumer, not duplicate compositing storage.
Only the separately authenticated lookup pointer at4BA580 is added. Its actual
mapped initial value is zero. Unsigned operations preserve32-bit fraction/count
wrap and8-bit ADC column behavior. The last lookup byte remains in the counter's
bits8..15 exactly as original DH; no independent count normalization is applied.

Actual differential execution passes539 root comparisons,72 overlap cases,
5 faults,2 persistent followups and103,096 external RAM accesses in exact order.
It compares complete buffers and all six normal-return fields. Cases include
zero/negative/packed-wrap counts, signed width extremes, all four alignments,
short/four-pixel groups, multirow pipelines, negative left/row stride, unaligned
texture/lookup pointers and frame overlap with texture, lookup, packets and left
edges. Independent fault checks verify a byte store at protected RAM+6002,
right-X DWORD read at RAM+3000, and null-lookup index read; additional extreme
widths fault at the actual original prefix. The shared opaque harness adds only
an explicit read-only-page option and remains independently validated.

Actual native Win32 execution passes260 original/C pairs,32 overlaps and three
real access violations. Both bodies execute on CPU through the existing own-thread
Get/SetThreadContext harness without assembly; original EBP and rebuilt cdecl
nonvolatiles, return stack, integer-body CW/tag state, complete caller RAM and six
normal-return outputs match. Own-thread vectored exception observations compare
operation/address and exact buffer prefixes. The expected write address6002,
packet-read address3000 and computed zero-lookup index are independently asserted.
Threads normally ExitThread, join and close; no unrelated threads are controlled.

The runtime-copy original maps at30000000 with HIGHLOW fixups, and the real
rebuilt DLL is forced away from10000000. The compositor probe configuration uses
no opaque-dispatch initializer or heap/startup substitution. The opaque mode of
the same native host retains252 span/251 dispatcher pairs with24 overlaps/3faults.
No original file or asset is changed. The arbitrary caller lookup bytes are the
same in both executions; no guessed color-combination formula is introduced.

Commands: `uv run tools/verify_lisa_composited_spans.py --record` and
`uv run tools/verify_lisa_composited_spans_native.py --record`. Without--record,
no passing results are stored. Shared verification registers both real contracts.
Input/artifact/host hashes and actual provisional GCC16.2/LLD command lines are
recorded with results. Original compiler/source filename, instruction/linked
matching, parent geometry, real lookup-table construction, complete scene/window
presentation and whole-game startup/menu/input/audio/race acceptance remain open.
The private cursor is valid and disjoint from all data/globals; concurrent mutation
and incidental fault GPR/stack parity are outside these tests.

## Private register entry in the production image

The compositor has the same EAX/ESI/EDI/EDX/EBX/ECX cursor convention as
the adjacent opaque span routine. The C parent now calls both entries
through the shared register adapter. It writes all six return registers
back to the cursor and preserves the C caller's registers. The parent has
four source calls covering the eight original call sites.

VC++ 4.2 emitted 1,044 bytes for the portable cursor implementation.
The symbolic assembly exception restores the original private ABI and the
ADD/ADC carry chain without converting carry to a separate C value. AH/AL
select the lookup texel and destination, DH retains the previous lookup
result, and DEC leaves carry intact for the next column. Each row reloads
the framebuffer stride and advances the packet by 12 bytes. All five absolute
operands resolve and the full 232-byte contribution matches after relocation.

Fresh register-entry comparisons cover 539 cases and 103,096 ordered RAM
accesses, including 72 overlapping buffers, five faults and two persistent
followups. A separate comparison of the three textured triangle parents
covers 359 cases. The trial and preceding production image agree throughout.
Only 18 of the 359 parent cases agree with the original on every observed
event. In all three parents the first residual trace reads the first vertex
at packet offset 4 where the original first reads its texture at offset 32.
The parent comparison therefore remains incomplete.

The subsequent VC4.2 parent comparison recovers that packet-read sequence.
At VAs 0x45007b, 0x45216b and 0x45291b the original loads the texture
pointer into EDI, reads the first sorted vertex into EBX, then publishes
the texture. A volatile local pointer preserves that order in all three
complete C handlers. Across 117 composited, 125 wrapped and 117 textured
cases, the ordered caller-memory accesses, fault prefixes, child calls,
selected module state and whole test RAM agree with the original. The
three parent functions still differ in their compiled instructions.
