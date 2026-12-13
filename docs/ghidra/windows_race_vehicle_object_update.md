# Windows vehicle-object update3D540

Race owns complete2398-byte extent VA0043D540..0043DE9D. The original image
SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only Ghidra evidence is build/race-vehicle-object-ghidra.json
and build/race-vehicle-object-data-ghidra.json; independent full instructions are
build/racer-reset-original.txt. The ABI is cdecl void(int32 racer index).

All existing racer/player/descriptor/model/offset cells reuse canonical owners.
The car-name cell553788 already has game_state backing; its original operand
binds the recovered correspondence. Wheel scratch5537D0 and shadow scratch603710
are declared as incomplete external byte arrays. No storage, initializer, count
or allocation end is invented. Native strides820 per wheel,2080 per racer and78
per shadow are asserted independently of total array extents. This deliberately
leaves two real storage definitions unresolved for production linking. The old
body-only unresolved symbol can be replaced without manufacturing those buffers.
The prior data-prerequisite note remains valid for final linking/layout.
The executable has no COFF symbols; its NB10 debug directory names a PDB but does
not embed the missing globals, and no PDB/MAP was found under original assets.

Body position/orientation converts live racer doubles with real FTOL, reloading
canonical bases at native call boundaries. Ground delta caches racerY-ground120
before the first conversion. Suppression gates body/model7/shadow grid updates;
four wheel descriptors always update. Normal geometry rotates only wheel0/1 X/Z,
retaining Y, live duplicate x87 operands and count/model reloads. Articulated mode
updates four wheels: X+offsetX, sourceZ as outputY, sourceY+1.5*offsetZ as outputZ.
Both modes still execute native FSIN/FCOS. Counts and indices remain unchecked.

Shadow placement uses cached delta and later ground120, not racerY. Negative or
strictly-above50000 X/Z use28000, preserving equality and native unordered tests.
Ground outside inclusive[-2500,2500] or unordered zeros only shadowX. Eight shadow
vertex words are converted in native order; Y/header/polygon words remain stale.
Name descriptors update only for device2 and index!=0, with state1 selecting the
grid updater and other states selecting mover. Native diagnostics and early
return paths are retained. Scoped assembly preserves x87 lifetimes, status tests
and native transcendental operations, not integer code encodings or padding.

Nine distinct double operands and five diagnostics produce258 semantic readonly
bytes. Unreferenced adjacent0/28000 cells are not assigned guessed aliases. Pinned VC4.2 builds the complete race translation unit: this function is2560
bytes versus2398 original, so it remains different. No established match is
intentionally changed. The expected production diagnostic replaces the missing
function with two explicitly undefined scratch data symbols (ten unresolved
symbols become eleven); this does not complete production linking.

The paired component proof executes four actual source functions from three
complete units, with original executable sections erased in the source engine.
All167 cases agree on ordered writes, calls/arguments, faults, final data, x87
registers, control/status/tag. Fourteen cases fault; five stop at Log_Printf entry
without a simulated return. Independent wheel and shadow oracles cover112 and121
cases. General-register snapshots differ in155 cases, and full-processor identity
is not claimed. No service models are installed. Scratch buffers are synthetic
fixtures only, not source-built storage or proof of allocation ends.

Coverage includes wheel modes/counts/models, suppression, name routes, bounds,
unordered values, transcendental limits, six x87 control words, nonempty x87,
guards and callback-time base mutations. Cached racer/ground and fresh player
reads are tested separately. Artifacts are race-vehicle-object-paired.json and
race-vehicle-object-audit.json in each retained build directory. The probe binds
its own hash and all participating object hashes. These component cases do not
establish native game acceptance, source-built buffer ownership, complete layout
or whole-executable equality.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.
