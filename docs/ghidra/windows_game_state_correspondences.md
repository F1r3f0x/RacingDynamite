# Game state dispatcher data correspondences

Owner: `game_state`, complete production translation unit `decomp/src/game_state.c`.
Affected code: Game_StateDispatcher, RVA `0x172B0`, original complete extent 2664
bytes. Its caller Game_ProcessFrame, RVA `0x12230`, remains a separate, unchanged
154-byte matched function in `platform.c`. This batch qualifies data and operand
identities; the dispatcher remains different.

## Authenticated evidence

Both inspections called Ghidra `get_program_info` first in the separate disposable
Windows analysis project, then read the complete dispatcher/caller and queried
callers, callees and the three state cells. Every returned byte was independently
checked against the SHA-256-bound original. No project changes were saved.

Original dispatcher SHA-256:
`cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2`.
Caller SHA-256:
`4c50ba4401d440b7c1caa09ce8d55047f8d9eb38b235b81ebe5edbfcfae8153f`.
The original call is at VA `0x412284`. Inspection artifacts are
`/tmp/ignition-game-state-evidence.json` and
`/tmp/ignition-game-state-data-evidence.json`; reproducible guards authenticate
against the target directly, rather than trusting these scratch files.

## Readonly numeric span

Ghidra read all 48 bytes at VA `0x4797D0`; SHA-256 is
`f8f800fb08d14d0fcf8500310364e536b81f0421cd541c926478cd4e8f5d91ca`.
The ordinary read-only, non-code, file-backed storage has no base relocations.

| Offset | Recovered value | Original instruction VA and operand |
| --- | --- | --- |
| 0 | double 1800.0 | `0x417698`, FCOMP m64 |
| 8 | eight opaque zero bytes | no direct HIGHLOW reference |
| 16 | double -1.0 | `0x4177CE`, FCOMP m64 |
| 24 | double 0.036 | `0x41795B`, `0x4179BF`, FMUL m64 |
| 32 | double 0.45 | `0x417B05`, FMUL m64 |
| 40 | double 0.5 | `0x417B2A`, FMUL m64 |

A whole-image HIGHLOW census finds exactly these six references into the span;
there are no interior references or references into the opaque zeros. No type or
purpose is asserted for those eight bytes. In particular, they are not a double
1.0. The original and source use FLD1 for the positive-one expressions.

One C aggregate supplies the five semantic double initializers and an explicit
zero-initialized `uint8_t[8]`. Compile-time size/offset assertions retain every
relative position. `const volatile` member reads retain two distinct tick-scale
accesses instead of the previous cached automatic double. The current differing
source schedule uses FLD for the sentinel and second tick-scale read, versus
native FCOMP and FMUL respectively. The guard checks this distinction explicitly;
it does not normalize opcodes or turn data validation into a function match.

The complete owner emits a 64-byte ordinary readonly contribution. Only the first
48 bytes are qualified against this original span; the compiler's additional
private constants are not assigned speculative original adjacency. Production
linking uses the source-owned public aggregate symbol to locate and verify the
entire compiled contribution, then checks all six actual linked code operands.
No extra runtime object, original instruction bytes, assembler, or COFF rewriting
is involved.

## State cells

| Source name | Original VA | Original instruction VAs | Storage decision |
| --- | --- | --- | --- |
| g_raceActiveFlag | `0x54F9C8` | writes at `0x417374`, `0x417CCA`, `0x417CF2` | exact typed extern into existing shared virtual zero backing |
| g_raceLoadCompleted | `0x4949B8` | write at `0x41739B` | retain existing initialized int32 zero definition |
| g_cdCheckLastTime | `0x4949A0` | read at `0x417A12`, write at `0x417A29` | retain existing initialized int32 zero definition |

Ghidra xrefs and a whole-image relocation census agree on all six operand sites.
The two initialized cells are writable, file-backed original zero dwords; their
separate source storage remains pending original absolute layout. The virtual
cell is within the authenticated zero-fill region. Its exact original-relative
position enters the existing backing recipe, without inferring a buffer capacity
or duplicating its storage. Existing typed names and volatility are retained.

## Pooled strings

The original PUSH operands identify these exact null-terminated source payloads.
The current compiler's complete string symbols enter `matching.json` with the
addresses below; no encoding, spelling or localization is corrected.

| Original instruction VA | Original string VA | Payload before NUL |
| --- | --- | --- |
| `0x417A93` | `0x4987DC` | WAITING FOR OTHER PLAYERS |
| `0x417AA4` | `0x4987C0` | WARTE AUF WEITERE SPIELER |
| `0x417AB5` | `0x4987A0` | IN ATTESA DI ALTRI GIOCATORI |
| `0x417AC6` | `0x498784` | ESPERANDO A OTROS JUGADORES |
| `0x417AD7` | `0x49876C` | VbNTAR Pa ANDRA SPELARE |
| `0x417AE8` | `0x498750` | ATTENTE DES AUTRES JOUEURS |
| `0x41774D` | `0x4987F8` | FEL VID LI_HIDEOBJECT HANDLE CAR NAME followed by LF |

All seven compiled initializers and their actual original PUSH destinations were
checked. The surrounding 208-byte original span read by Ghidra has SHA-256
`71ae9bb7208d0cd8e5409fb78195c1c6d08dcf53c0efefd1d53698de434adb5d`.
This does not establish the final string pool placement in the source-built EXE.

## Validation and remaining differences

Focused complete-owner trials under the pinned default processor, `/G3`, `/G4`
and `/G5` produced old-source extents 2612, 2612, 2612 and 2699, respectively.
No processor override is adopted. Numeric member trials produce 2609 default
and 2696 with `/G5`; the current default remains in force. Separate scalar-view
trials would require new alias metadata and offer no matching result; none is
adopted. Trial objects and commands remain under `build/game-state-*-trials/`.

The adopted complete C owner is 2609 bytes against 2664 original. The dispatcher
still has scheduling/control-flow differences and the pre-existing unresolved
inactive-menu stack-dependent selection. Its `ADAPTED` annotation remains honest.
Eleven new global correspondences and the numeric/zero backing are data progress,
not a new relocation-aware function match. Completion, staged index checks and
production linking require the numeric guard. All established function matches
remain protected by the full comparison gate. Native whole-game acceptance,
original absolute layout and exact executable equality remain unfinished.

## Waiting-message call and complete-unit processor calibration

In the original dispatcher at RVA 0x172B0, the network waiting branch reads the language word at VA 0x639933 separately for each comparison. Six instructions push the addresses of the English, German, Italian, Spanish, Swedish and French messages. At VA 0x417AF2 the caller passes the selected message as the format and the address of its stack buffer as the destination to the runtime sprintf. The caller releases eight argument bytes. An out-of-range language bypasses the formatter and continues drawing the existing buffer. The 43 HIGHLOW references that address the shared percent-s string at VA 0x4920E8 all belong to other functions.

The previous reconstruction passed three arguments and introduced an extra percent-s reference. Writing the six calls with their respective literal formats lets the pinned compiler merge their call sequence. The early initialization failure and the menu exit share the native-stage exit store. The existing zero fallback for the unresolved inactive-menu selection is confined to that path. Original VA 0x41732F reads an unwritten word at incoming ESP minus 0x64. Separate complete-unit trials with ordinary scratch storage produced other physical slots. DEV-016 remains open. The source retains its previous buffer extent.

Complete C translation units tested the default processor, /G3, /G4 and /G5, retaining /O2, /Gy and /Z7. The direct-language /G5 build matches the entire 112-byte original interval from VA 0x417A8A through the stack cleanup ending at 0x417AFA. The other three processor settings do not. A second interval of 194 bytes, starting at VA 0x417B2A, also matches across multiple calls. Across all equally occurring direct call targets, exact contiguous runs of complete instructions cover 1,195 distinct original bytes with /G5 and 698 with the default, /G3 or /G4. Each site uses its authenticated target and the addresses encoded by the complete object. Overlapping intervals are counted once. These component comparisons support a processor setting for this translation unit. They do not change the whole-function comparison.

The complete C body is 2,671 bytes against 2,664 original. Its frame descriptor retains 23 local words and flags 0x1410. The original has 28 local words with the same flags. The default C++ and explicit game C-linkage controls with /G5 both produce 2,681 bytes. This is evidence for the reconstructed compiler conditions. The original language remains unresolved. All other functions reside in separate complete units. The runtime supplies sprintf and receives no game reconstruction credit.

Twenty-four normal and 138 guarded paired executions checked all six language choices, out-of-range values and changes between live reads with both direction-flag values. The harness checked the two stack arguments and return site at the external formatter, every general register, flags, ordered memory accesses, the entire caller stack page and the faulting instruction. The formatter body was modeled as a return for this component test. The identity-first Ghidra read set covering the original dispatcher, its callers and shared string consumers has SHA-256 `69d520be27bfdac021ce1ed298ef9d5e033b27defa1ec4998198b20e78d853fc`.

## Dispatcher stack, race clocks and driver loops

The original at RVA 0x172B0 has a 2,664-byte body and an FPO record with 28 local words, zero parameter words and flags 0x1410. It reserves 112 bytes and saves EBX, ESI, EDI and EBP. The inactive-menu branch at RVA 0x1732F reads a DWORD at ESP + 0x1C, 100 bytes below the caller's incoming ESP. On the other path Menu_Tick supplies the selection. The six waiting languages give sprintf that same stack address. Font_DrawText receives it for both supported and out-of-range IDs. For an unsupported ID its actual SCASB reads all 100 bytes when the final byte before incoming ESP is the first zero. The C union models this shared lifetime. Neither its declaration nor the original local's source type survives in the executable. The uninitialized read intentionally retains the original game's dependence on incoming stack contents under the pinned compiler.

Each return clears EAX. App_FrameTick calls the dispatcher and then overwrites EAX with 1. A 32-bit Windows return value expresses the observed register contract. Its source spelling is unknown. The separate DOS implementation keeps its existing prototype.

The native race-loading checks independently read stages 3, 2 and 1. The racing path reads the elapsed time before publishing the captured delta (high DWORD first), then consumes the global delta again after the countdown call. It reloads the racer/player pointers and current driver across callbacks. The finish scan captures its count and root once, steps 0x484C bytes per iteration, and reads finish and state fields at offsets 0x528 and 0x4844. The original reads updated millisecond counters after the camera callback loop. Its first accumulator uses strict greater-than and its camera accumulator includes equality. For both loops the comparison precedes the rounded binary64 store. RVA 0x17804, 0x17931, 0x1796F and 0x1798F are the four relocated qword comparison operands targeting VA 0x4797C8 (binary64 1.0). The rebuild uses the private double at offset 48 in the unchanged 64-byte readonly contribution. Both images have exactly four base relocations to their respective cell. The signed screen-height counter is captured once for row clearing. The code tests signed width before clearing and samples it again for the next row's stride.

Pinned VC4.2 complete-owner controls include C and C++ with default and explicit game linkage. The chosen C source uses the existing /O2 /G5 rule. It produces 2,690 bytes, the original frame allocation and 2,146 distinct original bytes in contiguous whole-instruction runs anchored at corresponding calls. The preceding C emitted 2,671 bytes with 23 local words and covered 1,195 bytes by that same diagnostic. A 2,660-byte trial emitted direct integer-to-x87 memory operands but discarded volatile qualification. The selected source uses typed reads throughout. Remaining differences include integer loads spilling before FILD, loop register allocation, branch scheduling, and the reversed operands of the timer sentinel comparison. The production comparator uses the complete function extent. The dispatcher remains ADAPTED. These experiments support the Windows reconstruction settings. The original NB10 reference supplies no source-language declaration for this function.

Paired x86 executions start at the original or rebuilt dispatcher's entry. The 121 menu/text cases include all six languages, invalid IDs, selected-word values 0/2/3, three string terminator depths, menu initialization failure and a null player-field fault. The formatter, font scanning instructions and floating-to-integer conversion execute from the respective image. The 63 timer cases cover x87 precision and rounding, exact one, fractional increments, NaN, wrapped millisecond differences and callback-driven resampling. Another 60 vehicle cases vary table roots, callback-modified indices and aliasing of the two DWORDs of a time snapshot. Forty clear-surface cases compare every write and signed size read, including inputs changing between a row's clear and its stride. Other calls are modeled in these fixtures. Reachability of all seeded states during ordinary gameplay is unverified.
