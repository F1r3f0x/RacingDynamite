# Windows recorded ghost motion

The authenticated target is IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The `race_ghost_motion` module owns the complete routine at RVA45940 (713 bytes),
called at VA4177EE by Game_StateDispatcher. Original source filename unknown.
Fresh program identity, complete instructions and callers are retained in
`build/ghost-motion-next-ghidra.json`. This is source reconstruction; differing
results remain unfinished and no executable layout/equality is certified.

## State and boundaries

`build/race-link-leaves-followup-next-ghidra.json` authenticates the loader at
RVA20240. Its capacity checks reject more than2000 car-mesh DWORDs and more than
520 wheel-mesh DWORDs. The four wheel iterations advance820 bytes and stop at2080.
Thus car scratch6016A0 spans8000 bytes to existing state6035E0; four wheel scratch
slots525EA0 span8320 bytes to existing setting527F20. Both complete spans are in
loader-zero data and introduce no initialized instruction or asset payload.

The loader reads wheel model pointers at552E60 plus car-ID times16 and four
successive DWORD slots. The original mesh producer at RVA1D190, inspected in
`build/ghost-wheel-table-producer-next-ghidra.json`, writes the same slots for
PLC-selected car IDs and four wheel indices. The observed11-by4 table view uses
the authenticated11-car domain (including the eleven directory records at494A70)
and ends exactly at the separately established mode backing552F10. No larger
historical declaration is claimed. Invalid IDs remain unchecked native pointer
arithmetic. The new descriptor pointer525E40 and model ID563D30 each occupy one
DWORD. All producers must reuse these canonical definitions, not duplicate backing.

Trajectory index552F54, trajectory pointer563D7C and elapsed phase5285D8 remain
race-owned; limit flag563C60 remains countdown-owned. A14-byte packed record view
uses the six observed signed16-bit position/rotation fields and the final opaque
WORD. The shared Lisa descriptor is32 bytes. Layout assertions retain these sizes.

## Behavior and hardware exception

Limit flag exactly1 returns before other accesses. Otherwise the selected record
supplies cached positions, adding25600 to x/z, and angles scaled by1/1024 and
rounded into local double storage. Car shade is49 plus native ftol of
FSIN(elapsed *1/3) *3. Wheel shade uses the fresh elapsed phase plus9 first.
Car and wheel face properties advance in five-DWORD records after their vertex
blocks. Counts and vertex counts remain live within each loop, including native
32-bit arithmetic wrapping. Wheel model pointers are cached per wheel.

The first descriptor reloads its global pointer for each published field; its
nonzero-state update branch reloads the pointer again. Subsequent wheel callbacks
use their cached descriptor argument after independently reloading the global
base for each of six stores. Move results are ignored. Nonzero update results
log the two original Swedish diagnostics and continue. No new exit or guard is added.

The two inline-assembly blocks implement actual FSIN with an extended ST(0) value
passed to the existing private ftol ABI. ISO C has no corresponding hardware
operation/operand contract; ordinary sin would impose a different argument format,
rounding and out-of-range behavior. The original performs no software range
reduction and preserves hardware C2 behavior. The intervening balanced rotation-y
expression and the original double snapshots remain explicit. All remaining logic
is C; no instruction bytes, NOP payload or private helper address is manufactured.

## Current comparison and verification

The complete original713 bytes have SHA256
`8236d03323dacbf68a9cadffac4a49ea3f41f6daaa09abf2f56fcde1d38a71ef`.
The retained complete C/FSIN unit emits708 bytes and remains **different**.
`build/ghost-motion-profile-trials-next.json` records /G3, /G4 and /GB at708 bytes,
and /G5 at714. No processor override, omitted NOP or shortened region is retained.

`build/ghost-motion-bindings-next.json` records17 verified views,13 newly bound:
five owned COMMON objects totaling16504 bytes, six original double constants
(48 bytes), two original diagnostics including NUL (78 bytes), and four existing
shared cells. Numeric constants and diagnostic bytes agree in full with their
original operands/targets, including original readonly/writable section classes.
The new COMMON spans contain no file payload and do not overlap any established
mapped object start. Final linker placement and complete data layout remain open.

`build/ghost-motion-component/7c87513661d846bbad75dfcd783ba0dc/result.json`
records552 original/compiled pairs and7652 checks. Real original and source-built
ftol instructions execute, as do both hardware FSIN operations. Cases cover six
masked x87 control words, signed record extremes, zero/negative polygon counts,
all tested limit and descriptor states, first/last car IDs, finite/nonfinite and
out-of-range phases, pointer swaps, record mutation, cached versus reloaded
callbacks, live mesh-header aliases and two partial faults. Normal coordinates,
face shades and buffer retention also have independent integer/finite-phase
oracles. Move/update/logger boundaries are modeled, with70 logged update failures;
this does not establish complete Lisa integration or whole-game behavior.

`build/ghost-motion-native/3723a2d95f9d4c9ab863e27cdada5d6e/result.json`
records486 passing native source-unit cases under Wine. The actual complete ghost
and ftol objects link without default CRT or original instruction bytes. Explicit
test models supply shared control cells and Lisa/log callbacks. Checks cover
coordinates, complete scratch buffers, three descriptor states, six control words,
normal/large/nonfinite phases and control-word retention. The driver contains a
data-only compiler `_fltused` link marker; audited code/data have no runtime
relocations to it. It has no original address claim and supplies no production
definition. The initial native diagnostic failed to link without that test marker;
its retained artifact is separate from the passing diagnostic. Production linking
must continue to report the real unresolved compiler/CRT dependencies honestly.

The material audit binds the fresh complete unit to these tested runtime bytes,
checks all76 prior complete units and806 code definitions unchanged, authenticates
the full original body/caller and loader capacity operands, and checks unique
canonical ownership. No test receipt is a relocation-aware match or exact linked
executable claim. The new definition removes the ghost-motion root from the
unresolved set; other missing code and original executable layout remain unfinished.

The later native schedule and mandatory frame/text/private-numeric checks supersede
the older differing-producer status above. See
[the native reconstruction evidence](windows_particle_ghost_hud_native.md).
Historical component receipts remain limited evidence, not current match claims.

## Windows C playback review

The [motion contract](../../tracking/behavior/0x45940.json) supersedes the
assembly schedule for playback. At 0x4177EE the dispatcher calls this void
routine before presentation. Only a trial limit of exactly one suppresses
playback inside the routine. X and Z regain 25,600 units. The car and four
wheels receive one saved pose, even when a callback replaces the descriptor
array. A zero state selects initial placement. A failed grid update logs the
car or wheel diagnostic and processing continues.

The last DWORD of each five-DWORD face receives 49 plus the truncated sine
wave scaled by three. Wheels use elapsed time plus nine before scaling by
one third. Counts are live and the signed bound uses the wrapped product
with five. Indices remain unchecked.

In [the comparison](../../tests/ghost_motion/run.py), case `127--9.0` has
roll 6711 and single-precision x87 arithmetic. Windows writes 3754. Grouping
the degree and tenths scales first gave 3755 in the initial VC4.2 trial.
Separate products preserve the Windows order. The comparison models Lisa
and logging, including failures and pointer changes. The [native caller](../../tests/ghost_motion/caller.c)
checks initial placement through the real grid code. Neither test establishes
ghost file loading, rendering or a complete time trial.
