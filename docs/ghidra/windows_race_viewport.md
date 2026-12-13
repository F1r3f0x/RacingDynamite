# Complete viewport/render coordinator

Direct owner `race_viewport` contains the entire contiguous 5784-byte root at
RVA `0x36990`. Identity-first, read-only Ghidra transcripts are retained in
`build/race-viewport-ghidra.json` and `build/race-viewport-data-ghidra.json`.
Both sessions discard analysis changes. Independent authenticated PE/Capstone
inspection accounts for all 1459 instruction starts and twelve direct callees.
Original code SHA256 is
`0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f`.
The two calls at `0x4179CB` and `0x417C00` in the complete game dispatcher pass
one binary64 delta on the stack and ignore the return. Original source filename,
language and historical translation-unit boundaries remain unknown.

## Native frame and assembly exception

The consumed frame is exactly 132 bytes, below four saved registers. Its views
are temporary double at 0, primary/secondary headings at 8/16, primary X/Z/Y/tilt
at 24/32/40/48, secondary X/Z/tilt at 56/64/72, border point at 80, untouched word
at 88, secondary Y at 92 and four flyby scratch doubles at 100. All 1459 starts
are reachable in the original CFG; a stack-depth propagation checks consistent
depth at every merge and identifies the argument at frame-relative 136.
The public header asserts the complete consumed layout and binary64 C long double.

This is a documented original-evidence symbolic assembly exception for the full
native frame, access/flag order and private x87 schedule. Extended FSIN/FCOS,
unrounded loop accumulators and ST(0) inputs to the actual `_ftol` cannot be
expressed as ordinary binary64 C value calls. Original ordered half-double
publications, failure contexts and inherited direction flag are also retained.
The pinned compiler limitations for this class of frame/access/private-x87 work
are measured in `windows_race_player_hud.md`; no C implementation or C match of
this root is claimed. Source uses actual C data and production callee symbols.
It has no copied opcode arrays, emits, invented padding, trimming or guards.
Original scheduled NOP instructions remain explicit. The complete owner is
compiled by the pinned compiler; the historical compiler flags are unknown.
The corrected complete source emits5786 bytes under the default profile and5784
under `/G5`: count-one SAR at4376F5/437FEF uses the native short encoding only
in the latter experiment. The full5784-byte isolated COMDAT and436 verified
references match, without changing old owner profiles or comparator rules.

## Behavior and shared storage

The routine clears paused pixels, applies track-specific projection intervals
and sky strips, selects normal/alternate/orbit/flyby/debug cameras, advances shake
and finish timers, renders one or two viewports, dispatches HUD/results/debug and
borders, and subtracts delta from trial volume before ghost-save/exit2.
Track2 bypasses projection-mode reset. Track6/unknown indices also bypass that
reset. Orbit normalization retains unordered x87 outcomes: NaN and both infinities
can remain in its original normalization loops. Six paired cases are observed for
30000 instructions without return; production gets no timeout or guard.
The secondary viewport retains its distinct visibility and HUD gates.
Debug tracking saves all three angle words from camera+0x70; its collision fallback
loads all three coordinates from the first frozen integer. These native bugs stay.
No allocation bounds or modern safety checks are inferred from observed views.

Wave/orbit flags at 54F92C/54F934 use offsets12/20 of the existing canonical
`g_gameStateArray54F920[10]`. The existing flyby/raster/shake/border-handle objects
likewise supply interior operands through real offsets, without duplicate storage.
Six existing volatile double camera definitions and the exact existing sprite-table
pointer definition become typed externs backed by the adopted whole shared-zero
region. The sixth angle, unused here, is independently stored by the original
vehicle-config initializer at RVA1E740. New zero-backed observed views are three
frozen coordinates at54F9D8, three frozen angle words at553098, debug flags563BEC,
mode563C14, three tracking offset doubles563C40 (Y/X/Z order) and racer index563C5C.
All existing source function bodies and old alias declarations remain intact.

Sixteen new binary64 numeric constants, one binary32 180-degree factor and the
seven DWORD track palette entries are semantic C initializers: 160 bytes total.
The 47A5D8 operand is explicitly a float, not a tiny double spanning its neighbor.
The unused neighboring 150.0 constant at47A590 and palette trailing word are not
claimed. All constants and initialized data must authenticate as complete typed
compiled records. There are 31 new address correspondences and13 new zero labels.

## Validation status

212 paired fixtures pass:195 returns,11 guarded faults and6 bounded nonreturns.
All1459 parent and16 private-FTOL instruction starts are observed. Two actual
source functions run with11 explicit service boundary models; the source lane
clears original executable pages and has no original-code fallback. Leader,
raster/scene, HUD/results, debug, transition, object and graphics boundaries are
modeled here; their existing independent reconstruction status is not upgraded.
19 typed compiled-data records totaling580 bytes authenticate, including all420
bytes of the existing canonical flyby array. There are1243 independent oracles
for call/viewport counts, raster pointers, cdecl preservation, HUD/results gates,
projection intervals, camera equations, debug bugs, borders and trial fade.
Memory, event order, GPR/flags/ESP, x87 state and normalized failure PCs agree.
Live callback mutations, inherited DF, null/read-only faults, negative and wrapped
road indices, alternate cameras, split modes and six x87 control words are covered.

Full completion, existing-function preservation, shared-data native observer,
exports and actual-index regression gate remain required for committing this batch.
Blocked/different results remain unfinished. No complete production link, absolute
layout, exact executable equality or native full-game acceptance is claimed.
