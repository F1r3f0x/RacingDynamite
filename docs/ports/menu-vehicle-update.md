# Vehicle preview update

`Menu_UpdateVehiclePreview` (RVA `0x109D0`, 287 original bytes) updates the
selected item, advances the preview and processes menu input. Its complete C
body remains in [menu.c](../../decomp/src/menu.c), with the existing cdecl
`int32_t(void)` declaration and shared storage. The
[behavioral record](../../tracking/behavior/0x109d0.json) binds its independent
[replay](../../tests/menu_vehicle_update/run.py) and retained evidence.
Qualified progress comes from `python tools/port_status.py`.

The current page's selection is captured before reading the clock. The returned
binary64 time is published before clearing the page-change flag on a nonfirst
frame. The loop includes step zero and the truncated last step. The locked
CRT converts to signed 64 bits; this caller consumes the signed low 32 bits.
Thus negative, exceptional and overflowing times must retain the original
conversion behavior. The live time is captured before publishing the initial
index or increment, then converted. A small ordinary C return helper preserves
that capture under the pinned VC4.2 `/TC /G5` build.

Full steps publish binary64 one as two words, without floating arithmetic.
The last step publishes live time minus the current index. Positive view
distance loses 25 per step; otherwise the real controls function runs. Distance
is reread and negative values are clamped to zero afterward. Controlled child
effects verify that time, index and distance remain live across that call.

The exit flag is tested after stepping. An exit clears that flag and returns
minus one, preserving the first-frame flag and skipping audio, snapshots and
the page callback. Normal execution polls audio, captures the callback, saves
state before a nonnull callback, invokes it, saves state again and clears the
first-frame flag before returning one. A null callback still gets the final
snapshot. Original clock arithmetic can produce a value slightly different
from a nominal fixture time; the controls derive loop expectations from the
actual published time.

The [oracle](../../tests/menu_vehicle_update/oracle.py) repeats the authenticated
original on identical inputs, then compares complete mapped memory, ordered
shared accesses/calls, result, stack guards, saved registers and defined x87
state against the actual complete-owner C object. Its 223 cases include 221
returns and two deliberately bounded execution prefixes ending after 17 step
stores. Those prefixes establish matching state/order only, without asserting
termination of enormous loops. All 24 masked precision/rounding/live-stack
profiles are included. Controls/audio/callback services are modeled; clock,
snapshot and locked conversion execute their original bodies.

The [native fixture](../../tests/menu_vehicle_update/caller.c) runs 3,600
original/repeated-original/C scenarios through both actual `Menu_Tick` CALLs.
At the first site it also executes the actual minus-one comparison/branch and
the real distance transition, then cuts before the caller's epilogue or normal
page routing. The second site stops at its continuation. Every temporary patch
is restored. Provider bodies and relocations are authenticated; real clock,
snapshot, audio poll, controls, input consumption and distance helpers run with
empty control flags and a synthetic page callback. A function-scoped mutation
changes distance subtraction from 25 to 24 and must fail both comparisons and
native execution after both full original phases.

This does not accept the unfinished Tick/controls parents, arbitrary callback
stack/code aliases, native exception recovery, unmasked traps, every time value
or complete menus/gameplay. x87 instruction/data address metadata are excluded.
Whole-game observations in [game smoke](../game_smoke.md) precede this port;
they establish no new timing, pixel or audio fidelity.
