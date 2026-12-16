# Indexed automatic gear selection

The selector now has a readable assembly-free C behavioral review in
[the current port](../ports/race-gear-selection.md). The source/assembly and
machine-code classifications below describe historical studies. The new review
retains the original data/ABI, compares 5,208 original/C cases and 4,320 native
keyboard-caller pairs, and rejects a counter mutation; its explicit limits are
in [the acceptance record](../../tracking/behavior/0x44e20.json). Use
`python tools/port_status.py` for current qualified progress.

## Ownership and authenticated evidence

Race owns RVA44E20, the complete378-byte function VA00444E20..00444F99. Its
three original callers pass a player index:42226D in21BC0,423513 in22680 and
441A64 in41390. Those parents were unsourced in the initial study; current
function states are recorded in the inventory. race.c remains whole; opt-in
race_gear_selection.h follows all established definitions and is self-contained.

build/control-leaf-ghidra.json records identity-first read-only Ghidra metadata,
full108 instructions, decompilation and caller references. It additionally
inspects full790-byte44FA0 and1778-byte42670 dependencies without promoting
incomplete formulas into source. build/control-leaf-data-ghidra.json authenticates
four numeric operands, both complete consumed curve views, three64-byte caller
windows and original curve-producer references. All evidence binds target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
An independent executable E8/E9 scan and inventoried boundary check verify the
three direct calls. Read-only sessions discard unsaved changes.

## State ownership and original behavior

Four distinct readonly doubles are reconstructed numerically:3.6 at47AC68,
-1.5707963267949 at47AC70,1.5707963267949 at47AC78 and4.7123889803847 at47AC80.
All32 compiled bytes must agree with the authenticated target. Original operands
identify each coefficient; equal values elsewhere do not substitute for identity.

The selector clamps the signed absolute converted speed only above199 and reads
signed WORDs from54FD10 before54FB80. Two200-short COMMON views cover exactly
400 bytes each,54FB80..54FD0F and54FD10..54FE9F. Original loader zeros and mesh
producer references1D593/1D634 and1D5C5/1D67C authenticate their mutable backing.
These are consumed model0/gear1 and model0/gear2 rows, not a guessed whole torque
allocation. No leading row, other model capacity or intervening arena is invented.
The later [torque storage recovery](windows_race_torque_storage.md) unifies these
row views with the complete producer-consumed eleven-slot view, retaining their
addresses through C array offsets. The original six-correspondence batch remains
historical; the two standalone row symbols are now one canonical base.
Existing camera/player/racer backing is reused.
The existing and new layout assertions remain active.

The original abs(INT_MIN) remains negative. The scale2 unsigned32 address then
wraps to element0. Finite conversions whose low DWORD is INT_MIN retain this
quirk; masked NaN/infinite integer-indefinite conversions retain their native low
DWORD. The C uses explicit modulo32 arithmetic rather than a signed-overflow fix
or wider/clamped index. Upper/middle/lower angle checks preserve native unordered
branches and repeated reads. The selector uses its explicit player argument,
independent of the globally active vehicle.

Equal gear resets the player's counter; unequal gear increments modulo32 bits.
The live player pointer is reloaded before signed counter/limit comparison.
A passed threshold optionally plays group4/sample2 at volumeD000/frequency22000
for a changed non-AI gear, then publishes the chosen gear through a freshly
loaded racer base. Sound-boundary pointer changes therefore affect that final
store. Original global reloads and ordinary aliases are retained.

The initial small sound-conversion assembly expressed the native live-X/converted-Z
private _ftol contract documented by the parent's rejected C fault trial in
[the transition evidence](windows_vehicle_transition_parent.md). The selector's
original444F3D..444F5B sequence has that exact lifetime. That initial version
used no instruction blobs, whole-function assembly, fake callee or padding.

## Complete-unit comparison and fresh component checks

Focused build/matching/7b5afd935f514473957ee910df2ab607/build.json compiles the
complete race and conversion units. The selector is382 versus378 original bytes
and remains different; the full39-byte _ftol remains a relocation match. The
initial381-byte version fails ordered player/racer and count/limit reads. Eight
whole-unit control-flow trials retain the smallest candidate that passes the
strict event/data probe, with no weakening of the original comparator.

gear-selection-paired.json binds both actual object hashes.305 paired cases
agree in ordered game reads/writes, real _ftol calls, all sound arguments,
fault prefixes and complete fixture data. Eight cases fault. All normal returns
balance cdecl and preserve saved registers.278 cases independently verify index
arithmetic, gear, counter and sound arguments using rational extended arithmetic
and an independent state oracle. Full x87 state agrees in all305 cases; all305
full general processor states differ and remain unfinished byte reconstruction.

Coverage includes all three player arguments, signed curve ordering and extreme
WORD values, upper speed clamp, negative speed, INT_MIN low-word wrap, NaN/infinite
conversion, exact/adjacent angle boundaries, NaN angle, old gears0/1/2/3, signed
counter overflow and thresholds, AI gating, six masked FP controls, guarded
camera/racer/player/curve/coefficient/X reads, read-only player/racer and pointer
alias/mutation fixtures. Spatial sound is one explicit nine-argument component
boundary; it does not execute native audio. Source execution cannot fall back
into original instructions. Unmasked exceptions and native game acceptance are
not established by this component scope.

## Preservation and remaining work

Readonly data grows5340 to5372 by32 numeric bytes before the existing244 private
numeric bytes. All prior private values, writable data, COMMON extents and
instructions are retained; only the two exact400-byte COMMON views are added.
The material audit checks all58 prior race bodies and other98 complete units.
Private numeric references follow verified record offsets; production matching
still compares complete original extents and every resolved instruction byte.

[The small-leaf investigation](windows_small_leaf_matching.md) records new archive
identity evidence and rejected CRT declaration trials. Calendar, integer-convert,
renderer and their headers are restored exactly; no trial code is retained.

Required completion is a fresh99-unit workflow,163 tests, fidelity/DB/export
checks, material/data/caller/component audits, production linking and the normal
actual-index gate. Expected counts are996 reconstructed,494 relocation matches,
501 differences and the unchanged Lisa perspective-region blocker. No existing
function blocker is resolved, and production linking should remain13 unresolved
symbols because all three callers of this new leaf still need complete source.
Full torque production, the inspected powertrain/surface-voice functions, final
link/layout, native game behavior and exact executable equality remain unfinished.


## Complete source-built automatic-gear schedule

The complete pinned VC++ 4.2 race owner previously emitted 405 bytes. Its C
register/stack schedule differed from the original 378-byte body. The symbolic
assembly exception retains all original typed local declarations and the
existing torque-curve layout assertions. It emits the native signed word
comparisons, upper-only index clamp, angle/status tests, repeated state reloads,
wrapping debounce update and private live-X/converted-Z sound schedule. No code
bytes are copied, no instruction gaps are manufactured and no callee is modeled.

Fresh identity-first discard-only Ghidra inspection is retained in
`build/gear-schedule-trial/ghidra-evidence.json`. All 602 requested bytes agree
independently with the authenticated PE: the complete body, four double cells
and three 64-byte caller windows. The direct calls at 42226D, 423513 and 441A64
still target 444E20. The two real callee entries are _ftol at 46950C and
Race_PlaySpatialSound at 43E710. The latter remains different; this match does
not promote that dependency or certify native game execution.

`build/gear-schedule-trial/results.json` retains the complete-unit trial and
compiler command. The original body hash is
2dee373a5a28032be942c56e496d14b09f5cd7ee5d4cf30b17f927fd665af414.
Completion and the actual-index rebuild verify the entire function, its native
17-byte prologue, sole epilogue and FPO fields `(378, 1, 1, 5137)`. Production
binds this row in the existing source linker-input copy and verifies six INT3
bytes before the following entry at 44FA0.

Both gates now check the complete 32-byte read-only numeric span at 47AC68,
all four individual field definitions/offsets and the same labels in the actual
linked PE. The existing ordinary numeric definitions are unchanged. The two
curve references use the canonical typed torque backing with real DIR32
addends 400 and 800, preserving the existing 400/1200/13200-byte assertions.
No backing allocation or capacity is inferred. The lap formatter's current
$T30062/$T30064 identities stay unchanged in this complete owner. Every prior
function match remains protected by full-queue and staged comparisons.

This is complete relocation-aware function identity and bounded relative frame/
numeric placement. Original absolute image layout, the differing spatial-sound
child, native complete-game acceptance and executable equality remain unfinished.
