# Race pause-menu drawing

`Race_DrawPauseMenu` (RVA `0x383B0`, 1,228 original bytes) builds the pause
panel in [race.c](../../decomp/src/race.c). Its two authenticated original callers are
in `Game_StateDispatcher`, at `0x417C1B` and `0x417C6D`. The [behavioral record](../../tracking/behavior/0x383b0.json) binds the
[replay](../../tests/race_pause_menu/run.py), complete C definition and proof. Live counts
come from `python tools/port_status.py`.

The function configures the scratch surface, publishes the color lookup and
clears 32,000 bytes. The clear inherits DF; the reverse-direction path writes
backward from the starting address. Four localized widths and four background
nodes precede the first background draw/clear. A separate width and backdrop
use the CD-track value. Four option labels, formatted CD value and optional
championship credits follow; the result is shade-blitted to the main surface,
then the main dispatch and shade lookup are restored. Six languages, four
selections and CD default/random/numeric modes retain their original values.
Restart uses one captured multiplayer mode and the other live gate reads.

Two observable sequencing differences in the former unreviewed C are corrected.
For CD width, the original reads the selected font before the localized string's
live language read. A controlled change at that read makes original pass font 3
while the old C passed font 5. For credits, the original tests the positive
count once, draws its first icon, then reloads the count. A controlled count
change before the reload leaves one original draw where the old C drew none.
These supplied effects establish ordering in the model; they do not claim that
native concurrent mutation occurs. The private evidence and first differences
are retained in [font-read evidence](../../build/next-worklist-research/pause-observable-read-order-v1.json)
and [credit-reload evidence](../../build/next-worklist-research/pause-observable-credit-order-v1.json).

The scoped model repeats the authenticated original on identical inputs and
compares the complete mapped data, ordered shared reads/writes and controlled
child calls to the complete-owner C. It checks six languages, selections,
CD modes, restart gates, two controlled read effects, four controlled child
changes, 24 masked FP profiles, both DF paths, wrapping font index and selected
unmapped/protected faults. It compares first fault address/width and partial
state; native exception PC, private frames and recovery remain excluded. The
modeled formatter emits a fixed bounded string, not a reproduction of the CRT.
The deliberately mutated credit icon Y coordinate is detected by a controlled
backend recording each draw position separately.

[Independent original controls](../../tests/race_pause_menu/original_controls.py) verify the 8,000 DWORD clear addresses and
values, both background passes, localized width/font arguments, restart gates,
format branch, icon positions, shade/restore order and selected fault prefixes.
The [native caller fixture](../../tests/race_pause_menu/caller.c) separately executes both actual dispatcher CALLs,
cutting before their continuations. It runs six languages, four selections,
three CD modes and 24 masked floating-point profiles with DF clear, bounded
generated tiles/glyphs and controlled configure/draw callbacks. It compares
scratch/main pixels, font state, dispatch callback arguments, stack guards,
nonvolatile registers and defined x87 state. Both complete original phases
finish before C and the deliberately failing mutation. Full original body data
relocations and direct calls are independently authenticated, as are current
linked target/caller/provider bodies and the pinned `sprintf` member against
both original and linked images.

This reviews the pause routine only; the dispatcher parent remains unreviewed.
Native DF1, protected faults, arbitrary aliases, unmasked traps, complete game
pause/input navigation and all authentic assets remain outside these fixtures.
The synthetic rendering callbacks and model services are explicit boundaries.
No timing, audio or pixel-fidelity claim follows from the bounded component
checks. Whole-game coverage is recorded separately in [game smoke coverage](../game_smoke.md).
