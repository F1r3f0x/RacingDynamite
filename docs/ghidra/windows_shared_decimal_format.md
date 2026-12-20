# Shared decimal format in the pause menu

The original pause menu reads the same writable three-byte format as the HUD,
results screen, debug menu and text mesh loader. The standard Windows target
has SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
At RVA `0x93C78` its file-backed `.data` contains `25 64 00` (`%d` plus NUL).
Six HIGHLOW relocations in the original image refer to that address. Each
belongs to the immediate operand of a PUSH.

| Original instruction RVA | Consumer |
| --- | --- |
| 0x14B6C | Menu_DrawDebugInt |
| 0x38728 | Race_DrawPauseMenu |
| 0x3A23F, 0x3A351 | Race_UpdateResultsUi, race results |
| 0x3F49D | Race_DrawPlayerHud, player HUD |
| 0x61ED3 | Gfx_TextMeshLoad |

The identity-first Ghidra capture covers the complete 1,228-byte pause menu,
the format bytes, both dispatcher callers and their call windows. Its data
xref query reports five sites. Independent traversal of the PE base
relocations supplies the sixth at RVA 0x3F49D, also confirmed by a fresh
Ghidra memory read. The production COFF objects account for all six arguments.

The preceding complete link placed the HUD array at VA 0x49BD68 and a separate
compiler-pooled format at VA 0x49B3C4. Only the pause menu used the latter.
It now passes the existing `char g_hudPositionFormat[3]` to the same sprintf.
The CD mode branches, current track number, unbounded formatting operation
and subsequent font calls retain their original source behavior.

## Complete race owner

Pinned VC4.2 controls used the entire race translation unit. Declaring the
shared array beside the older logging declaration changed the machine code
of Race_RecalculateStandings. File scope beside the pause menu and block scope
inside that routine both preserved all 104 complete function instruction
payloads and every emitted frame. The file-scope declaration keeps the
routine readable. The sole runtime data removed from race.obj is the separate
three-byte writable compiler contribution. The HUD still owns and initializes
the shared array. The pause routine measures 1,017 rebuilt bytes against 1,228 original bytes.
An unchanged-source /TP control stops at incompatible C++ linkage declarations
for math functions. This diagnoses the reconstructed unit and leaves its
historical source language unresolved.

The changed format reference renumbers seven compiler-private constants and
one local jump label. The unchanged 3,588-byte readonly contribution, the
individual symbol types, storage classes, eight-byte payloads, live consumers
and original values authenticate the updated names. The local jump label
resolves to its previous offset in identical code. The other 64 production
owners use none of these seven old or new private names. The existing numeric
extent, value and operand checks continue to apply.

| Current private name | Offset in readonly contribution | Original VA |
| --- | ---: | --- |
| $T30200 | 3520 | 0x47A950 |
| $T30202 | 3528 | 0x47A958 |
| $T30251 | 3536 | 0x47A9B8 |
| $T30291 | 3544 | 0x47A848 |
| $T30292 | 3552 | 0x47A850 |
| $T30293 | 3560 | 0x47A858 |
| $T30357 | 3568 | 0x47A860 |

The production link checks the writable format on both sides, the six exact
original PUSH sites and six relocated arguments to the rebuilt HUD definition.
The retained controls, object comparisons and Ghidra captures are under
`build/shared-decimal-format`. The live map audit is under
`build/original-data-correspondence`. The absolute placement of the shared cell remains open.
