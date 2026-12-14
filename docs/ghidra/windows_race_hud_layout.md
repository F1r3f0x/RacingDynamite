# Windows race HUD layout selector

## Reviewed C behavior

The [accepted selector](../../tracking/behavior/0x1f3a0.json) snapshots all three inputs before publishing font index 6. It reads the selector table after this publication. It writes the position pointer **before** the color for compact and standard layouts, and **after** the color for wide. An unrecognized selector still updates the color while keeping the previous position pointer.

The [comparison](../../tests/hud_layout/contract.py) executes the selector table initialization from the original scene code. The resolutions and size settings below give the pair of layouts for a single screen and split screen, in that order.

| Resolution mode | Size 0 | Size 1 | Size 2 | Size 3 |
| --- | --- | --- | --- | --- |
| 0 | Standard / compact | Compact / compact | Compact / compact | Compact / compact |
| 1 | Wide / standard | Standard / standard | Standard / standard | Standard / compact |
| 2 | Wide / standard | Standard / standard | Standard / standard | Standard / compact |

The selector uses unchecked 32-bit indexing. A fault at the table read leaves the initial font index of 6 in place. One experiment changed the settings and the selected cell during that first store. A draft that delayed the size and split reads failed the ordered comparison. The accepted C keeps the old settings and uses the new cell value.

The [native caller](../../tests/hud_layout/caller.c) enters through `Race_InitHudAssets` with the compact asset tables selected before the layout call. The sprite callback sees the new font, color and position, but the first descriptor still has the compact pitch of 123 bytes. Changing the wide comparison fails this test. The fixture substitutes the sprite handle callback. It does not verify pixel loading, actual drawing, arbitrary invalid settings or the complete scene initialization sequence.

## Binary provenance

`Race_SelectHudLayout` is at VA `0x0041F3A0` (RVA `0x1F3A0`) in the locally
fingerprinted `Ignition/Ignition/IGN_WIN.EXE` (SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`). Its
complete FPO extent is 107 bytes, digest
`23f0b13fb9523929907884c4d82af22d57528efa019f2a77cb43b88abbb1cf77`, with
FPO record `(107, 0, 0, 263)`. Ghidra names it `FUN_0041f3a0` and reports a
zero-argument `__stdcall` signature. The body has no arguments or return value;
its zero-argument stack behavior does not distinguish cdecl from stdcall, so the
source prototype is `void Race_SelectHudLayout(void)` without a stronger
calling-convention claim. It saves and restores EBX.

The user-provided operating assumption was that authentic `IGN_WIN.EXE` was
active in Ghidra. The localhost bridge responded, and its disassembly at
`0x0041F3A0` agrees with the local PE bytes. Xrefs show four calls from
`Input_ProcessRaceHotkeys` and one from `FUN_0041E990`; this record does not
claim those callers are reconstructed.

## Recovered behavior

The routine reads resolution mode (`0x00552FC0`), screen-size setting
(`0x00527F28`) and split-screen selector (`0x0055306C`). It stores `6` at
`0x00527F2C`, indexes the table at `0x00563C80` with
`(screen_size + resolution_mode * 4) * 2 + split_screen`, and stores `7` at
`0x00527F2C` when resolution mode is nonzero. It updates `0x00553770` to point to
one of three eight-integer coordinate records according to the selected table
value (`0` compact, `1` standard, `2` wide), and writes that value to
`0x0054F9D4`. For an unrecognized table value the previous coordinate pointer
is retained while `0x0054F9D4` is still updated. The order of these stores is
preserved, including the initial font-layout index store before the table read.

The instructions from `0x0041B5CE` through `0x0041B668` store 24 words of
32 bits at `0x00563C80` through `0x00563CDC`. The image starts with zeroes.
[Race_InitSceneAndCars](../../decomp/src/race_scene_init.c) populates the
three rows at runtime. An older component fixture included a fourth row
that these stores do not establish. The selector has no bounds check.
The current cases include a read immediately before the table and a fault
further away. They cover the table setup in isolation, leaving the full
scene lifecycle open for review.

The HUD routine at `0x0043F000` consumes `0x0054F9D4` as a layout/color index
and reads coordinate integers through `0x00553770`. `Race_DrawNotifications`
also uses `0x00527F2C` as an index into the eight system font handles. The
scene initializer and this selector both establish values `6`/`7`; the older
`g_SplitScreenPlayer527F2C` name and its implied `0`/`1` contract were wrong.

## Historical validation

The former `tools/verify_race.py` suite compared the initialized inputs
with an i386 GCC validation DLL. The current [reviewed contract](../../tests/hud_layout/run.py)
uses the VC4.2 production owner and the [staged workflow](../workflow.md).
