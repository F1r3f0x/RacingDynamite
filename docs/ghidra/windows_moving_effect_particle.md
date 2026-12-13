# Moving obstacle particle2ED60

Race owns complete3861-byte extent VA0042ED60..0042FC74. The original target
SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first read-only evidence is build/moving-effect-current-ghidra.json;
independent full instructions are build/moving-effect-original.txt.

All racer/config/player/object/road/PLC/MSH pointers reuse existing owners and
verified mappings. New numeric data is24 distinct doubles47A100..47A1BF plus
fifteen consumed animation rectangles4981A8 (240 bytes). Step614, age0..25 and
read-before-advance consumer2E5A0 require rows0..14, without an allocation-end
claim or overlap with canonical frames498118 or4982A8.

The complete handler snapshots particle positions,index,age,lifetime,branch.
It resets racer health bits, hides existing car/wheels/shadow/model7 objects,
snapshots racer position/yaw DWORDs and suppresses voices on initial age0.
Voice lookup uses the affected racer but flag clearing uses the active racer
index; the original bug remains. It emits the full native particle bursts via
the actual shared scratch/publisher, retaining stale fields, and calls spatial
sound with original nine-word arguments. Odd ages<=20 include negative odds.
RNG/probability/config writes retain original x87 operand order and unordered
comparison predicates.

Final40-frame motion uses canonical road24-byte forward/reverse pairs, including
signed negative-index fallback on sentinel10000 and reverse sentinel-2 skipping.
PLC records have20-byte stride but consume the z word at+20 from the next record.
Mesh counts/12-byte vertices and44-byte polygons determine the centroid; indices,
accepted high16 opcode criterion, wrapped sums and division remain unchecked.
Zero accepted vertices retain the native divide fault. The matched real lookup
358E0 runs twice, with live extended interpolation and explicit rounded phase
and angle stores. Racer-base caching/reloads follow original call boundaries.

Expiration scans all other racers without early break, including native NaN
comparison behavior, and defers for proximity/state. Object visibility restoration
retains the distinct car/wheel/shadow/model7 suppression rules. Tail writes cached
Y,X,Z,age in original order. Scoped assembly preserves live x87 values/flags and
native double/sound call slots; no opcode blobs, register-forcing matching trick,
trimmed extent or weakened comparison is used.


## Evidence, compiler ordering and validation

The sole direct caller is4341C5 in gateway34190 (type3). Identity-first data
and gateway reads are build/moving-effect-data-ghidra.json. All24 compiled
constants and240 frame bytes authenticate exactly against the original.
No existing backing or shared header is replaced or enlarged.

The native wheel hide/restore paths have four explicit descriptor checks; source
retains those individual calls. Initial loop and unrolled trials emitted3793
and3921 bytes respectively. The final3944-byte function remains **different**
from3861 original. Native FCOM precedes the section-word read and its angle
spill follows that read. The mesh base is read between PLC y and z. A normal
pointer local let VC4.2 delay this global read past the z access; the failure is
retained in build/moving-effect-volatile-order-failure.log (guarded case339).
A volatile mesh local preserves the native access order without changing compiler
flags, inserting a fault guard or adding integer opcode-forcing assembly.

`/tmp/probe-moving-effect.py` runs nine actual functions from seven complete
production units: this handler, mover, hide, voice resolver, publisher, unit RNG,
CRT RNG, FTOL and the matched358E0 lookup. Source execution has original executable
sections erased. The only service model is the nine-word spatial-sound boundary
with explicit simulated return; no real audio/native game acceptance is claimed.
Each fresh artifact binds object and probe hashes.

All357 pairs agree on observed ordered writes, callee order/arguments/publication
records, final data and memory/divide faults. Checked x87 state includes the
control/status/tag words and all eight physical registers. All357 GPR/flags
snapshots differ, so this is not complete processor or byte equality. Coverage
includes44 faults,241 independent cached-state/publication/voice-bug checks and
149 exact-rational integer-centroid/extended-interpolation checks. There are86
sound-call cases and121 cases entering the actual publisher. Tests cover active
versus affected racer indices, reverse10000/-2 sentinels, INT_MIN indices, NaNs,
signed overflow, full pool, proximity deferral, page boundaries, callback mutation,
six control words and nonempty x87 stacks. Zero/rejected polygons retain the
native divide exception. Adjacent lookup memory outside the declared sample
view is not a recovered final allocation/layout claim.

The final audit preserves72 prior race bodies,98 other runtime units and all496
established matches, checks previous headers/data plus432 semantic new data bytes,
and leaves executable equality/layout and production linking unfinished.
