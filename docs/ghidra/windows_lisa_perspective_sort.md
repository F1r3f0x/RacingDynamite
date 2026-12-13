# Windows perspective triangle sorting and copy

The early behavioral-validation sections below describe a retired workflow.
Current authenticated pinned-compiler evidence is recorded in the final section;
historical receipts do not establish the current function match or game acceptance.

Authentic standard Windows target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
base `0x400000`. The authentic active Ghidra program is a user-provided
assumption. Read-only Ghidra reachability passed; bounded address/decompile
queries returned no function and xrefs were empty. They do not supply this
routine's extent. Local PE instructions, FPO and the actual caller establish it.
Original compiler, source filenames and instruction/linked equality remain unknown.

## Provenance and ABI

`Lisa_SortPerspectiveTriangle` is RVA `0x512E0`, VA `0x4512E0`, 388 bytes,
106 instructions, exclusive end VA `0x451464`. Complete byte SHA256:
`fdc0e84fb20f541d61abaeaeaa17cb57f9b56fef447b6ae386bab2e62a7ba523`.
The authentic FPO tuple is `(388, 2, 1, 5134)`. The prologue reads the one
cdecl pointer argument from the stack, saves EBX/ESI/EDI/EBP, uses eight
local bytes and finishes with ordinary RET at `0x451463`. There are no calls,
indirect branches or missing CFG instructions. The verifier checks every
conditional edge, full extent/hash, FPO tuple and caller bytes at `0x45171E`.

The actual perspective wrapper at `0x4516F0` pushes its command pointer and
calls this helper, then calls the real gradient routine at `0x450F90` and
jumps into `0x451470`. It does not consume the helper's incidental EAX before
the gradient clobbers it. DEV-007 gives the helper a typed C89 void interface;
incidental EAX/flags and private fault registers/stack are outside the contract.
No gradient, row renderer, parent or dispatcher stub is introduced.

## Layout, publications and the original degenerate behavior

The input has a verified 68-byte consumed layout: opcode DWORD0, opaque
material word4, three12-byte X8.8/Y8.8/depth-word records at8, then three
8-byte U/V word pairs at44. Depth, material and UV encodings remain opaque
in this feature; the sorter copies them without interpreting or dereferencing.
Opcode21's extra lookup field is not consumed here.

The helper owns84 bytes at `0x63B580..5D3`: three20-byte X/Y/depth/U/V
records, three signed-shifted integer X words at+60 and three integer Y words
at+72. A separate20-byte current perspective vertex lives at `0x4B63D0..E3`.
Original `.data` virtual-tail zero initialization and current-record zeros are
checked independently of nonzero test fixtures. These fields will be shared
with the forthcoming real gradient/row/parent functions, not duplicated.

Raw signed Y8.8 comparisons scan vertices2/3, starting with vertex1 for both
minimum and maximum. Equal ties keep the earlier index. The middle index is
absolute index difference, except min+max==3 selects3. When all three Y words
are equal, both extrema stay1 and the middle index becomes0. The original
then reads the DWORD before the command as middle X, opcode as middle Y,
material as middle depth, and the third position's Y/depth as middle U/V.
The typed prefix view preserves these exact reads and their fault boundary.
There is no invented degenerate-triangle success guard or repair.

Publications retain the original column order, including reading/shifting
first X before reading/storing the final V word. The final current-vertex V
comes from cached first V, without rereading the working record. This ordering
and signed SAR8 conversion matter for both normal state and partial fault state.

## Validation and remaining limits

Run `uv run tools/verify_lisa_perspective_sort.py --record`. It directly compiles
the whole production C89 Lisa module with the provisional GCC i386 toolchain.
322 original/C differential roots pass, with17 access faults and17,608 ordered
RAM/shared-state events. Module-image data accesses outside the two verified
state ranges are rejected. Whole1MiB caller RAM including command/prefix and
all104 state bytes compare; state persists across successful cases. Full CFG,
all six permutations, strict/tied/all-equal Y, fractional and signed extremes,
256 deterministic random packets, arbitrary copied words, unaligned packets,
read-only input and page-boundary read faults are checked.

Native Windows passes324 original/C pairs, with19 access faults. Two extra
cross-page first DWORD reads measure the Unicorn2.1.4 protection gap separately.
Both sides execute the complete actual helper with real cdecl stack/register
checks and x87 control/tag preservation. Original PE HIGHLOW and forced rebuilt
DLL relocation execute. Header sizes/offsets, zero initialization, complete
RAM/state and fault prefixes compare; no assembly or instruction patch is used.
There are no child dependencies or CRT calls in this helper, and its validation
requires no invented initializer or renderer.

Arbitrary module-global aliases/concurrency, incidental/fault GPR/flags/stack,
and out-of-buffer inputs beyond the explicit fault cases remain unverified.
The original compiler and raw/instruction/linked matching are unestablished.
Perspective gradients, row rendering, commands20/21, full dispatcher and game
integration are still pending. This component proof does not establish native
whole-game startup, menus, presentation, input, audio or representative races.

## Pinned-compiler sorter

The compares at VAs `0x451302` and `0x45130D` use signed Y coordinates. The signed loop back edge at `0x45131C` stops before index four. The code at `0x451323` through `0x451328` takes the absolute index difference. The coordinate conversions use arithmetic right shifts by eight. These operations compile directly from signed 32-bit C with VC++ 4.2. Only reads and writes of shared data and the packet need volatile qualification.

The middle position and UV addresses use one-based indices. When all Y values tie, applying index zero selects the 12 bytes immediately before the positions and the eight bytes immediately before the UVs. The first position stays live across the column-by-column stores. The complete function comparison still differs in register allocation, stack layout and instruction scheduling.

## Complete native register and copy schedule

Baseline commit `69200f9c` has 989 relocation-aware source matches, 110 differences
and no blockers. The complete pinned C owner emits 387 bytes for this 388-byte
function, with different registers, frame layout and ordered reads/stores. Two
complete-TU C controls using a position-based input view, including reversed index
declarations, both emit 402 bytes. Their sources, commands and comparisons remain
in `build/perspective-sort-c-trials/results.json`. No failed control is adopted.

A fresh identity-first, discard-only Ghidra session verifies the target SHA-256
and reads the complete sorter and complete 64-byte caller. Its four responses
cover 452 bytes in `/tmp/ignition-perspective-sort-evidence.json`, SHA-256
`4d5c02795fe495d2e8eb8e12e945485c1f9b259ea6566254cd14ffb92efa096f`.
Ghidra reports no incoming xrefs; the separately decoded wrapper bytes establish
the direct CALL at `0x45171E`, followed by the real gradient call and phase jump.
The original FPO overlay independently supplies extent, locals and argument count.
The active program's identity is now checked, superseding the early assumption.

The complete symbolic assembly exception retains all 106 native instructions,
including the actual scheduler NOP at `0x451341`. It has no callees. Signed Y
comparisons keep the earliest equal extrema; the original all-equal case still
selects middle index zero and reads before the position/UV arrays. Integer X/Y
publication uses signed SAR8. The first V word remains cached in ECX through the
final current-vertex store. Input/output aliases retain every native load and
store in its original order, including the first-X read before final-V publication
and the final stores interleaved with register restores. No bounds repair,
degenerate guard, new storage, instruction array or emitter directive is added.

The private checked 32-byte frame view records four saved DWORDs, an unused local
at 16, the cached first-position end pointer at 20, return at 24 and caller argument
at 28. The initial argument load occurs before the final two saves, at ESP+20.
Enums derive packet, UV, vertex, output and current-record offsets from the
existing named types; all earlier layout assertions remain present. The retained
ADAPTED/DEV-007 annotation describes the historical typed API contract, separately
from the current whole-function comparison and native register/flag schedule.

`lisa_perspective_sort_frame.py` requires all 388 matching bytes before deriving
the frame. Its 14-byte native prologue includes the position-base ADD after the
last save. The FPO fields are two local DWORDs, one argument DWORD and packed
flags `14 | (4 << 8) | (1 << 12)`, or `0x140E`. Exact interleaved publications and
stack restores must agree with the native epilogue. Only the verified compiler
debug placeholder changes on a link-only copy; the argument count and DIR32NB
entry relocation remain intact. Both final PE overlays are checked against the
actual linked records. Negative tests reject changed frames, roots, metadata,
placeholders, partial bodies and extra stack activity.

The adjacent 847-byte gradient and 388-byte sorter add a sixth qualified placement
group, with its original one-byte INT3 gap. Pinned LINK generates the padding from
checked COFF alignment flags. The six groups cover 53 complete entries and 30,130
relative bytes, including 367 gap bytes; all five prior groups remain mandatory.
The complete-owner trial preserves all 88 previous LISA matches and adds this
sorter, leaving 16 LISA differences. Fresh production comparisons, full workflow
completion, tests, audits, exports and the normal staged gate remain required.
The phase parent, other source differences, absolute executable layout, complete
metadata, native game acceptance and byte-for-byte executable equality remain
unfinished. Historical behavior fixtures above are not reused as current receipts.
