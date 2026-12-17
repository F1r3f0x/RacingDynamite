# Windows raster point commands

See the [current behavioral review](../ports/lisa-lookup.md) for both typed
C handlers and the private register adapters in the unfinished dispatcher.
The earlier compiler trials and instruction matches below are historical.

Primary evidence is authentic `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA400000. The active Ghidra program is the user's operating
assumption, not an automated identity check. Fresh Ghidra8080 queries have no
defined function at either entry but corroborate table data xrefs4ABE14/18.
Local instruction CFGs and binary hashes independently establish both bodies.

| Role | RVA / VA | Bytes | SHA256 |
| --- | --- | ---: | --- |
| Palette point, opcode1 | 50630 /450630 | 82 | e2151b3b05b172151ff35f66c431e8038724193295ea23ddfd29443406f4ad0c |
| Destination-lookup point, opcode2 | 53790 /453790 | 76 | 7d6dd8d71abc39a4e2b3220679bf24f14c606874b12a28930499376d4d73301f |

These non-FPO entries are direct targets of the23-way table at4ABE10. All22
and21 decoded instructions respectively are reachable; there are no calls,
indirect branches or RETs. Local conditional branches converge on their final
JMP to the authentic dispatcher continuation44F17D. INT3 padding beginning
450682 and the separate initializer450684 are excluded from the first body;
the second ends at4537DC exclusive. No original source filenames are recovered.

## Interface, layout and behavior

Both handlers receive their packet in ESI, preserve ESI/EDI/EBP/ECX/EDX and
clobber EAX/EBX/flags. The continuation immediately fetches the next packet
using EDI and replaces ESI/EAX. DEV-007 permits typed C packet inputs and a
normal return to a future C dispatcher; incidental scratch GPR/flags values
are not C outputs. Full dispatcher integration and remaining handler live-ins
still require independent validation.

Both read32-bit X/Y at packet4/8 before any rejection. They compare signed
8.8 coordinates against inclusive fixed-point clip cells49CA1C/20/24/28.
These are distinct from integer viewport49C9FC..49CA08 and other fixed/copied
clip fields49CA2C..38. The dispatcher builds left/top as integer bounds*256,
right/bottom as `(integer_bound+1)*256-1`, retaining32-bit wrapping. Accepted
coordinates are arithmetically shifted by8, then the600-entry row table49CA44
and framebuffer49C9F0 determine the exact byte destination. Rasterizer pitch
is already reflected in that table; no independent pitch substitute is added.

Opcode1's24-byte packet has opcode, X, Y, an opaque DWORD, color-index DWORD
at16 and shading DWORD at20. Only the color's low byte and shading byte1
(packet21) are fetched, in that order. The palette address is
`lookup_base49C9F8 + (color_byte*256 + shade_byte)` using actual addition,
then one byte is read and stored at the destination. The old destination is
not read by this command.

Opcode2's20-byte packet has opcode, X, Y, color-index DWORD12 and encoded
lookup word16. The word is read first; bits8..15 are replaced by the color's
low byte, then bits0..7 are replaced by the existing destination byte. The
resulting address is sampled and written back. This is the actual lookup
rule, not an invented blend formula. Packet/frame/lookup aliases and fault
prefixes must retain the original read/store order. Rejected points fetch
neither color/shading/lookup nor destination pixels. No new clamp or bug fix
is introduced.

## Validation and supported commands

`uv run tools/verify_lisa_points.py --record` compiles the entire production
Lisa module as strict C89 with provisional GCC16.2/LLD, authenticates both
complete CFGs/body hashes/table slots and executes416 original/C pairs per
command. All512KiB of fixture RAM and2,424 bytes of clip/pointer/row-table
state are checked, including fault prefixes. The832 differential roots compare
5,992 ordered data and module-state reads/writes. Normal applicable saved
registers, stack boundaries and unchanged x87 CW/tag are checked. No point
command is permitted to modify the module state. Eleven expected memory faults
are required explicitly rather than inferred from original/C agreement.

Coverage includes64/320/640-wide contexts (including320x200 and640x480),
signed-coordinate extremes and clipping, all four inclusive edges, fractional
ULPs, accepted negative X arithmetic shifts, reversed signed limits, seeded
random points, palette extrema, unaligned packets and framebuffer/packet/
lookup overlaps. Rejected packets verify unread tails; a protected Y input
requires its read before an X rejection. Guarded framebuffer/lookup cases
check the different source-read/store order in both commands.

The same native contract passes834 paired Windows calls,417 per command.
Thirteen real access violations compare operation/address and surviving RAM.
The two extra cases cross a protected page with the mandatory Y DWORD read
before rejecting X. Fresh original-only Unicorn2.1.4 observations incorrectly
read both DWORDs and reject without a fault; real native execution faults.
These cases are kept explicitly native-only, not promoted into emulation proof.

The native host uses owned worker contexts, hardware execution breakpoints on
the authentic44F17D continuation and a vectored exception observer. No original
instruction is patched, no assembly shim is written and no replacement renderer
is installed. The original PE is HIGHLOW-relocated to30000000; the rebuilt DLL
is forced away from its preferred10000000. Original CRT heap bootstrap6AE90
and cdecl Menu_InitRasterizer wrapper2BE0/private table initializer4F070 with
real callbacks execute. The C side uses its directly compiled table initializer
and real MSVCRT. All600 generated row offsets are checked before/after every
root call, alongside the unchanged clip and frame/lookup cells. Emulation seeds
the already validated row table explicitly. The ignored experiment archive is
`build/runtime/lisa_points_native/native_points_result.zip`; original binaries
and assets remain untouched. Results are recorded only after actual execution.

The shared verifier registers this as its100th serialized contract. Full shared
completion, fidelity/export, staged checks and hooked commit remain required.
Accepted row-table indices0..599 and disjoint module state are the validated
contract. Caller packet/frame/lookup aliases are tested; arbitrary module-state
aliases, malformed out-of-table accepted Y values, concurrency, incidental
scratch outputs/fault GPR/flags/stack and original code/protection-map equality
are outside it. Original compiler identity, instruction/linked equality and
full private dispatcher integration are unestablished. This bounded command
pair does not establish scene presentation or a playable game.

### Signed clipping and packet read order in the linked renderer

The command table at VA `0x004ABE10` directs opcodes 1 and 2 to
`0x00450630` and `0x00453790`. Both handlers read X and Y from ESI,
compare them as signed DWORDs against the four inclusive clip bounds,
then shift accepted coordinates right arithmetically by eight. Both jump
to `0x0044F17D`, where EDI supplies the next list entry. The lookup-point
handler reads the lookup DWORD at packet offset 16 before reading the color
byte at offset 12. It replaces BH with that color and BL with the sampled
framebuffer byte. The dispatcher also reads the framebuffer pointer before
the lookup pointer at context offsets 4 and 12.

With the pinned compiler, ordinary signed comparisons and shifts reduce the
point handlers from 309 and 315 bytes to 94 and 102. Writing individual
bytes of the lookup address preserves the two packet reads in their original
order. Keeping the dispatcher's framebuffer temporary volatile preserves the
context reads in their original order, including the address of the first
fault when the context crosses an inaccessible page. The rebuilt dispatcher
uses four additional bytes of stack and grew from 555 to 563 bytes.

A paired probe entered both linked dispatchers through ESI with alternating
two-packet lists. All 216 cases agreed on the observed context, packet, clip,
row and pixel accesses, their order, final memory and fault details. The
cases included signed extremes, inclusive edges, negative X, overlapping
packet and framebuffer, and protected or unmapped context, packet, lookup and
framebuffer pages. Successful returns restored the caller's registers and
stack and returned zero. The preceding linked build agreed on fault and
memory outcomes in 173 cases and differed in access order throughout.
The C dispatcher still calls the point handlers and receives ordinary returns.
The original handler extents are 82 and 76 bytes, and the original dispatcher
extent is 250 bytes. All three full-function comparisons remain different.
