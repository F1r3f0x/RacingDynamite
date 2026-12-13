# Windows race HUD layout selector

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
`0x00527F2C` when resolution mode is nonzero. It then points `0x00553770` to
one of three eight-integer coordinate records according to the selected table
value (`0` compact, `1` standard, `2` wide), and writes that value to
`0x0054F9D4`. For an unrecognized table value the previous coordinate pointer
is retained while `0x0054F9D4` is still updated. The order of these stores is
preserved, including the initial font-layout index store before the table read.

HUD lifecycle integration independently executes VA41B5CE..41B668 in the local
original image: it populates exactly24 DWORDs at563C80..563CDC and leaves the
following32 bytes untouched. EAX=1, EDX=0 and ECX=2 supply the stores. The
earlier32-entry C view and test fixture included an unsupported fourth row;
that row is removed. The coordinates are separately recovered data.
Ghidra's `Race_InitSceneAndCars` at `0x0041B470` contains these stores and the
same font-layout index writes (`6`, then `7` for nonzero resolution mode).
The complete scene initializer is not reconstructed. The C table remains a
preinitialized24-entry component view, so this routine is now explicitly
ADAPTED under DEV-010. Actual initialization timing, mutable-table behavior
and out-of-window/neighboring-state reads remain unvalidated. No new bounds
check or invented default row is added.

The HUD routine at `0x0043F000` consumes `0x0054F9D4` as a layout/color index
and reads coordinate integers through `0x00553770`. `Race_DrawNotifications`
also uses `0x00527F2C` as an index into the eight system font handles. The
scene initializer and this selector both establish values `6`/`7`; the older
`g_SplitScreenPlayer527F2C` name and its implied `0`/`1` contract were wrong.

## Reconstruction and validation

The C89 implementation is in `decomp/src/race.c`, owned by the `race` module.
Its contract in `tools/verify_race.py` compares the authentic PE body and the
production-source validation DLL for the24 initialized selector inputs (three
resolution modes, four screen-size settings and two split-screen values). The
race suite also exercises notification drawing with the authentic font-layout
indices `6` and `7`.

Run `uv run python tools/verify_race.py` for the focused suite. This uses
GCC i386/x87 and LLD as a provisional behavioral-validation
toolchain and Unicorn for original-versus-C emulation. Passing differential
trials establish only the covered component state and memory results. They do
not establish raw or linked instruction equality, the original compiler, the
scene initializer, a native HUD frame, or a playable game.
