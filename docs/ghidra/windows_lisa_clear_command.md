# Windows raster command zero: viewport clear

The [current C implementation and controls](../ports/lisa-lookup.md) restore
the six-word cursor at the packet-loop boundary. Earlier compiler and native
diagnostics below describe previous implementations.

Primary target `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA400000. Ghidra's active authentic program is the user-provided
operating assumption; local PE bytes and control flow are independent evidence.

The internal opcode-zero entry is VA454548 / RVA54548,187 bytes, SHA256
`70c1718b12a45e498355b921192db2b363d747284cd3fdc7f7917d6a2daa9620`.
It is absent from FPO and has no existing inventoried overlap. Ghidra's DATA
xref at VA4ABE10 and local table decoding identify its entry. Complete decoding
ends with JMP VA44F17D at4545FE; INT3 at454603 is excluded. All internal branches
target instructions inside this extent, except that final dispatcher continuation.
This is not an independent RET-terminated public function or a recovered source
translation-unit name. The next command entry454604 is not included in this body.

The real public cdecl wrapper438030 loads its one stack argument into ESI and
calls private dispatcher44F0E9. The32-byte context at498730 is data, not a
string: initial DWORDs0..5 are zero, followed by319 and199. The dispatcher
initializes framebuffer/lookup/bounds from it, fetches packet pointers and jumps
through the23-entry table at4ABE10. Opcode0 clears the active viewport through
the lookup table. Reset helper43E6D0 writes the first zero-valued packet and
calls this path during scene setup. The complete dispatcher and other handlers
remain unreconstructed; this feature does not replace them with success returns.

## Bounded state and private interface

| Original VA | Verified role |
| --- | --- |
| 49C9F0 | Framebuffer pointer |
| 49C9F8 | Lookup pointer |
| 49C9FC..49CA08 | Four signed integer viewport bounds: left,top,right,bottom |
| 49CA3C | Existing Lisa rasterizer width/pitch, shared rather than duplicated |
| 4B64E8..4B64F4 | Four DWORD work fields:16-pixel block count, tail count, rows, row skip |

The integer rectangle is separate original storage from the existing copied
clip bounds at49CA0C onward. New views must not alias or duplicate those cells.
The command has an opaque opcode DWORD, a color-index byte at+4 and a shading
DWORD at+8. Only the low byte at+4 is read; widening this access changes faults.

The original entry takes the packet in ESI and preserves the list cursor EDI.
Its six outputs at the final jump are packet cursor ESI, destination EAX,
packed fill word EBX, remaining count EDX, lookup-byte address ECX and unchanged
list cursor EDI. The C89 private interface uses a six-field disjoint typed cursor
under DEV-007. A normal C return replaces the jump back to the caller's dispatch
step; no assembly shim or relocated original instruction is production code.
Faulting calls compare external state/data prefixes, not partially updated cursor
storage or incidental native fault registers/stack/flags.

## Recovered behavior

Height is bottom-top+1 with32-bit wrapping and is stored first. Width is
right-left+1; row skip is pitch-width, block count width>>4 and tail width&15.
The first pixel address is framebuffer+top*pitch+left with32-bit arithmetic.
Lookup index is shading>>8 with bits8..15 replaced by the command's color byte;
it is not narrowed to16 bits. Four separate byte loads build the packed word.

Every row executes an unconditional16-pixel block loop, four DWORD stores in
order, then an optional byte tail. Destination advances by the live row skip;
the packet cursor adds that live skip twice. The live row counter is decremented
and tests its just-written result, without an extra reload. Register/cursor
outputs and all four work words are part of the private normal-return contract.

The unconditional block loop is an original bug: a width below16 gives zero
blocks, still writes one block, then wraps its counter and overruns. Zero rows
also enter the body before decrementing. No clamp, zero-success shortcut or
repair toggle is introduced; authentic behavior remains the default.

Original-only execution through438030 and the real dispatcher matches an
independent rectangle oracle for320x200, clipped640x480 and16/17-pixel widths;
one-pixel width overruns into a4KiB guard. A separate original-only native
capability probe confirms hardware observation at44F17D captures all six private
registers and256 framebuffer bytes without assembly or patched original code.
These observations establish the next validation boundary, not C/native parity.

## Production and real verification

`uv run tools/verify_lisa_clear.py --record` compiles the entire production
`decomp/src/lisa3d.c` as strict i386 C89 with the existing provisional GCC/x87
flags. It reuses the real rasterizer-width owner and links real msvcrt imports;
there is no extracted replacement renderer, child stub or original-binary
dependency in production. The six-field24-byte cursor and12/16/16-byte packet,
integer rectangle and work layouts have compile-time size/offset checks.

The actual complete187-byte original block executes to its real final jump in
Unicorn; C executes the complete new helper.204 pairs pass, including nine
expected faults. All512KiB of caller RAM,16-byte work state, six normal outputs
and120,423 ordered data-read/write/work-store events agree. Cases cover full
320x200 and640x480 clears,16-pixel blocks, byte tails, unaligned destinations,
zero widths/rows, packet/lookup overlaps, retained upper lookup-index bits,
read-only destinations and read/write protection faults. Failed memory events
are included; incidental instruction/flag/fault-stack equality is not inferred.

The native Win32 host passes205 original/C pairs, including ten actual access
violations with matching operation/address, surviving RAM and work state. Six
normal private outputs, stack/EBP and integer FP control/tag preservation are
checked. Owned worker contexts enter the original at54548 with its real private
register inputs. A hardware execution breakpoint at44F17D redirects only the
test thread's exception context to an owned stop loop after capturing the normal
boundary. Original instruction bytes are not patched and no assembly is written.
The C side uses its ordinary cursor ABI. Workers exit through the real ExitThread
API and the vectored observer is removed; no game/window/message-loop hook is
installed. The original image is HIGHLOW-relocated to30000000 and the source
DLL's preferred10000000 range is reserved to force real loader relocation.

One extra native case reads a DWORD across a no-access boundary. Unicorn2.1.4
misses that particular read-protection fault, so it is deliberately outside the
204 emulation cases; actual original/C native execution faults and matches.
The common emulation case places that entire DWORD inside the no-access page.
This distinction is a measured emulator limitation, not a change to the handler
or an emulated pass promoted into native evidence.

The ignored `build/runtime/lisa_clear_native/native_clear_result.zip` captures
the production DLL, native host, generated cases, import definition, execution
log and command/host manifest. Compilation/emulation use the focused DLL hash;
native evidence uses the complete archive hash. Results are recorded only after
the actual contracts pass; stage/fidelity labels do not generate evidence.

## Remaining limits

DEV-007's cursor is disjoint from caller RAM and module state. Frame/packet/
lookup overlaps are tested, but arbitrary cursor/module-global aliases and
concurrent mutation are not certified. Native faults compare external state
and data rather than partial private outputs, GPRs, stack layout or flags.
Original code/protection-map equivalence, original compiler identity and
byte/instruction/linked equality are unproven; GCC16.2/LLD are provisional.
No heap/application CRT initialization is needed for this integer-only path,
and the probe does not validate that startup sequence or a complete dispatcher.

The real23-way dispatcher and its remaining handlers, actual scene command
reset integration and presentation remain open. Startup, menus, complete
rendering/input/audio and representative races are still whole-game work.

## File-backed clear and lookup state

The authenticated PE stores 100 zero bytes at VA 0x4B64E8 through
0x4B654B in writable, file-backed `.data`. No base relocation crosses
this span. It contains the 16-byte clear workspace, the 56-byte lookup
triangle workspace at 0x4B64F8 and the 28-byte shaded line workspace
at 0x4B6530, in that order.

The clear handler has eleven relocated memory operands addressing the
four DWORDs at offsets 0, 4, 8 and 12. The first is at 0x454554.
The lookup triangle entry at 0x454604, its row loop at 0x4547C8 and
its two edge routines at 0x4548C0 and 0x454926 have 52 relocated
operands within the second record. The shaded line handler at 0x4549A3
addresses all seven DWORDs of the third record. Explicit zero
initializers place the three definitions in the LISA object's data
contribution.
