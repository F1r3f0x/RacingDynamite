# Windows flat palette line command

Authentic target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x400000`. Ghidra reachability is checked; active target identity
is the user-provided assumption, not an automated fingerprint confirmation.

## Complete provenance

Opcode 11 enters RVA `0x51747`, VA `0x451747`, and rejoins hub `0x44F17D`.
Following all direct branches and every distinct nonzero computed-table target
recovers exactly 542 instructions and 2,242 contiguous bytes, ending exclusively
at `0x452009`. SHA256:
`5160e5a26e88da31cf6b1d7271d71dbc27efab46d68b01c2922d1c90f71df3e2`.
The earlier 1,249-byte graph stopped at computed jumps and was incomplete.
There are no calls or ordinary RETs in the full command. Original source
filename and compiler remain unknown.

Four tables start at `0x4AFE06`, `0x4B077A`, `0x4B1D6E`, `0x4B26E2`.
Index 0 is a null instruction target, indices 1..4 select specialized paths;
5..604 (steep) or 5..1404 (shallow) select each table's generic path. The next
word is zero. Every distinct path is part of the recovered body. DEV-009
encodes these address choices as two shared read-only semantic selector arrays;
direction remains explicit. Indexed reads remain unchecked, and zero/foreign
selectors remain instruction targets rather than invented success/error returns.
Arbitrary out-of-table/module aliases require separate validation.

## Inputs and state

The private input is ESI, pointing to a 36-byte packet. It contains opcode,
two 12-byte endpoint records (X, Y, opaque third word), color word at 28 and
shading word at 32. Only color byte 0 and shading byte 1 are read. Palette
lookup and color publication happen before endpoint reads. Coordinates are
arithmetic-shifted by 8; clipping then uses the integer rectangle. EDI remains
the dispatcher list cursor. DEV-007 adapts the packet to a C argument and
normal return; incidental scratch GPR/flags are not C outputs.

Lisa owns 20-byte clip work at `0x4AFDF0..4AFE03` (four coordinates and Q31
ratio), color byte `0x4AFE04`, and three WORDs at `0x4B3CDE..E3` (fraction,
minor count, quotient). All are initially zero. Width-step A already owns
the separate `width+1` and `1-width` DWORDs at `0x4B3CD6/DA`; they must be
reused. The allocation guard at `0x4B3CE4` is distinct. Frame/palette,
integer clip, raster width and 600 row offsets use existing shared backing.

Clipping retains the original inclusive increments, unsigned paired-word
division, signed doubled-delta high products, endpoint publication and exact
branch/reload order. The slope setup uses DX:AX / CX or BX, not 32-bit input
division. Remaining counts wrap as WORDs. Initial error is `0x7FFF`.
Generic and specialized paths have distinct width reloads and output stores;
four-pixel optimized groups use two WORD writes, not one DWORD write.
No conventional replacement line algorithm, guard or blend formula is used.

## Validation

Twenty original-only emulator observations cover all directions, a point,
clipping/rejection and hub/EDI observation with explicit valid viewport,
row-table, width-step and palette fixtures. These are not C/native parity.
`uv run tools/verify_lisa_flat_line.py` compiles the complete Lisa module as
strict 32-bit C89. 517 differential roots pass 54,313 ordered data/state/selector
accesses, nine memory faults and two integer faults. All20 computed path
entries and six clipping entries are asserted covered. Tests include each
optimized quotient/carry/direction, table upper valid entries, subpixel and
signed input extremes, palette/input/frame aliases, aligned/odd WORD stores,
persistent scratch and exact rejected/fault prefixes. Only verified table code
labels map to C roles; arbitrary pointers/data are not normalized.

518 paired native roots pass ten access violations and two divide faults.
The extra cross-page WORD store measures Unicorn2.1.4's protection gap separately.
Actual original CRT, raster/row/width-step initialization and relocated original
instructions execute. The production DLL is forced away from its preferred
base; hardware execution breakpoints observe the authentic hub without patches
or assembly. Full1MiB caller RAM and all2463 selected state bytes compare;
normal original EDI/EBP/stack, C saved registers and unchanged x87 control/tag
are checked. All rebuilt selector entries and original/C zero work initializers
are checked. Private fault GPR/flags/stack equality, arbitrary module aliases,
foreign/out-of-table targets and whole dispatcher integration remain outside
this proof. Shared completion runs the registered suite and authoritative
fidelity/export gates; its immutable reports and snapshot are integration proof.
Native whole-game startup, menus,
presentation, input, audio and races, original compiler identity and
raw/instruction/linked equality remain open.
