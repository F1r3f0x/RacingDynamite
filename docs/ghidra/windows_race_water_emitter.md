# Windows water-contact emitter32F20

Race owns complete1215-byte extent VA00432F20..004333DE, cdecl void(void).
Identity-first read-only Ghidra evidence is build/race-water-emitter-ghidra.json
and race-water-emitter-data-ghidra.json; the full instruction listing is
build/race-water-emitter-original.txt. The caller is frame35350 at004354C2.

Current wheel material tags5D8..5E4 include water5A. Any water tag, speed strictly
above100 and disabled270==0 resets timer33C to6 and copies all four current tags
to recent5E8..5F4, reloading canonical bases between copies. Positive timer emits
even when contact is no longer water. One real RNG/FTOL jitter sample in[0,20)
is reused by every wet wheel. Later matching wheels overwrite earlier position;
no matching recent wheel leaves initially-zero position. Even and odd wheels use
distinct live duplicate x87 operands; rear wheels subtract jitter. Coordinates
use racerX/Z plus yaw-rotated wheel offsets.

The unsigned device test emits twice only for device0, once for every other
32-bit device value. Fixed X/Z are cached once; each emission samples two velocity
noises, reloads racer base/yaw/speed, converts fresh Y and scaled velocities,
discards the native unused x87 noise operand, samples size and publishes the
canonical100-byte shared scratch through the actual publisher. Unwritten tail
words remain stale. The final timer decrement reloads current racer/index, which
may have changed across real calls. Scoped assembly preserves live precision,
transcendentals and operand/status lifetimes, not original integer encodings.

Eight distinct consumed doubles47A340..378 contribute64 readonly bytes; all
mutable state reuses canonical owners and existing layout assertions remain.
Pinned VC4.2 builds this body as1248 bytes versus1215 native, so it remains
different. A temporary local-reuse trial produced1264 bytes and failed paired
case6 (lost X coordinate); it is discarded. Its complete objects and failure log
remain in build/matching/6c1746f6d87145328f70c1525a354ea1 and
build/race-water-emitter-local-reuse-paired.log. No comparisons were weakened.

The paired component executes all five actual functions from four complete
translation units: emitter, Random_GetUnitFloat, Crt_Random, FTOL and publisher.
Original executable sections are erased in the source engine; no service models
or simulated returns are installed.434 cases agree on ordered writes, calls,
publisher snapshots, faults, final data and all eight physical x87 registers plus
control/status/tag. Ten guarded cases fault;416 nonfault cases reach publication.404
independent contact/RNG/timer checks and325 position/velocity/scratch checks pass.
All434 GPR snapshots differ; FIP/FDP and full-processor equality are not claimed.

Coverage includes all16 current masks and four recent-tag patterns, absent contacts with stale
positive timers, speed/disabled bounds, device/index variants, random streams,
six x87 control words, live x87 depth, transcendental/NaN/Inf values, full/far pools,
protected buffers and base/index/device/timer mutations at real calls. Independent
position arithmetic covers finite yaw0 with default precision; other trig cases
are paired observations, not independent hardware transcendental oracles. Masked
x87 only; native game behavior and unmasked exceptions remain unproved. The probe
and object hashes are bound in race-water-emitter-paired.json; preservation is
checked separately in race-water-emitter-audit.json for each retained build.

The new body removes one real unresolved production function without adding a
new callee or storage definition (twelve link symbols become eleven). Full
production linking, original layout and executable equality remain unfinished.
