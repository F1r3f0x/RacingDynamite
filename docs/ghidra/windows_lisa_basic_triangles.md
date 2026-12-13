# Windows flat and shaded triangle commands

Authentic target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
base `0x400000`. Local fingerprint and Ghidra reachability are checked; the
active authentic program is the user-provided assumption. Original compiler
and source filenames remain unknown.

## Complete extents

| Routine | RVA | Bytes / instructions | Exclusive end VA | SHA256 |
| --- | --- | --- | --- | --- |
| Flat command15 | `0x50693` | 2286 / 536 | `0x450F81` | `5a5eabdbc9f0e01bd96270ffe239314e377120631b9632d494826e47e1b499d5` |
| Shaded command16 | `0x52ECB` | 1760 / 430 | `0x4535AB` | `acccb0de7642399d6cd17ec3bd900971cb7e973cbaf5c4b999bb6a8cc27ab9c4` |
| Shaded row renderer | `0x535AB` | 485 / 107 | `0x453790` | `549d1a8264013c437e9dcd6d766415b152204d091be093af0dd3555d08536432` |

The two command entries are the authentic opcode15/16 targets. Both finish
through hub `0x44F17D`; the row renderer has an ordinary RET. Command15 has
no calls. Command16 has five call sites targeting the actual row renderer,
at `0x4532EB/336D/33C6/34B7/35A0`, and no substitute dependency. The verifier independently checks all direct control-flow edges, all five call
targets, dispatch entries, complete contiguous extents and original byte hashes.
DEV-007 adapts ESI command/work-packet inputs and threaded continuations to
typed C89 interfaces; private scratch GPR/flags are not C outputs.

## Packing and original behavior

Command15's input is 48 bytes: opcode, three 12-byte X8.8/Y8.8/opaque records,
color DWORD and shading DWORD. Color byte40 and shade byte45 select the palette
entry. Raw signed Y ordering precedes integer conversion. X clamps to
-32000..32000; Y span greater than15000 rejects. Flat-top/bottom/all-flat
branches retain their different setup and palette-read timing.

Command16's input is 56 bytes: opcode, three 16-byte X8.8/Y8.8/opaque/shade8.8
records, then color DWORD. Integer X/Y clamp to -16000..16000 while copying
into a distinct working packet; opcode is untouched. Integer Y ordering and
the15000 span rejection follow. Signed and partial-word arithmetic, reciprocal
index differences and the asymmetric split-shade calculation are preserved.

Each X accumulator is six packed bytes: fraction WORD, integer DWORD at+2,
overlapping a fixed16.16 DWORD at0 and extension WORD at4. WORD/DWORD writes
must retain those aliases, including zeroing the extension before row work.
Flat work is88 bytes at `0x4AFD94..EB`; shaded working packet is56 bytes at
`0x4B3CE8..3D1F`; shaded work is108 bytes at `0x4B3D20..8B`. Opaque gaps
remain untouched. Existing reciprocal-address fields at `0x4AFDEC/4B630C`
and their real producer/table, row offsets, clip/frame/palette/width are reused.
These ranges do not overlap the adjacent line state or allocation guard.

The shaded row workspace holds600 records of16 bytes at `0x4B3D8C..630B`:
relative frame delta, width difference, right shade and signed shade step.
Zero-width rows skip IDIV and retain stale step bytes. Rejected horizontal
rows can still publish shade/step before rejection. Pixel output walks right
to left, rotates shade/step by8, propagates ADC carry between pixels and uses
the low WORD counter sign. Flat output retains descending DWORD groups,
WORD tails and overlapping byte tails. No standard replacement triangle,
blend formula, success guard or bug-fix toggle is introduced.

## Validation and limits

`uv run tools/verify_lisa_basic_triangles.py --record` directly compiles the
whole C89 Lisa module and executes all three original routines against it.
Shaded/flat parents each pass494 differential roots with1,307,081/295,065
ordered data, shared-state and reciprocal-table events and four access faults.
The real row renderer passes54 roots,48,015 events, three access faults and
one signed divide overflow. Dynamic child invocation counts are compared;
the original five call sites target the actual row routine. Packet/work/table
state persists across successful cases, with separate fault recovery fixtures.

Native Windows passes497 shaded,494 flat and54 row pairs. The three additional
shaded first-read cross-page cases measure Unicorn2.1.4's protection gap without
inventing emulator passes. Hardware breakpoints observe the original parent
hub; the row routine uses its real RET. CRT heap bootstrap and actual raster
row/reciprocal initialization execute on both sides. PE HIGHLOW relocation and
forced rebuilt DLL relocation execute. Header size/offsets, whole1MiB caller
RAM and all72,296 selected state bytes compare, including fault prefixes. Only
the two checked encoded reciprocal addresses normalize to a canonical tag.
Private EDI preservation applies to parents; C ABI and x87 control/tag are checked.
The mapped caller arena and bounded rows remain fixtures.

Cases cover both long-edge choices, all six vertex permutations, tied Y/all-flat
and zero spans with stale step bytes, signed clamps and span rejection,
320x200/640x480, horizontal/vertical clipping, WORD/DWORD/overlapping byte tails,
32-bit shades/carry, RAM aliases and read/store faults. Ghidra responded to
bounded read-only requests; its row-address query returned `Function not found`
and an empty xref list, so it does not independently supply this extent.
Local PE instructions, dispatch targets and complete call/CFG evidence supply it.

Compiler identity,
raw/instruction/linked equality, private fault registers/flags/stack,
arbitrary global aliases/concurrency and whole dispatcher/game integration
remain open. Native component evidence is not native startup/menu/rendering/
input/audio/race acceptance for a playable rebuilt game.

## Pinned Windows code generation

The register arithmetic at RVAs 50693 and 52ECB uses signed comparisons
for vertex order and clipping, arithmetic shifts for fixed-point conversion,
and wrapping DWORD products and additions. The C source keeps the command,
vertex, renderer work, palette, reciprocal and frame accesses volatile.
Private arithmetic temporaries have ordinary DWORD storage. Expressing signed
comparisons and shifts directly lets VC++ 4.2 use its x86 comparison and SAR
instructions.

In full-owner production trials the flat handler shrank from 5,241 to 2,648
bytes (original 2,286), and the shaded handler from 4,531 to 1,902 bytes
(original 1,760). Fresh execution of the linked handlers against the original
covered 494 flat, 494 shaded and 54 row cases. The ordered event counts were
295,065, 1,307,081 and 48,015 respectively. Caller RAM, selected renderer
state, child calls, the first fault and the write prefix agreed. The original
parents entered through ESI and stopped at the command hub, while the
compiled C entries returned to their caller. The private entry/return ABI,
instruction schedules and complete function extents remain open.
