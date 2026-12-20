# Integration, vehicle contacts and scenery response

Owner: existing complete race.c. Original source names are unknown. Complete
cdecl extents are E6B0/1388 integration, EC20/1061 pair response, F050/1693 pair
contacts, F6F0/611 scenery response and F960/1401 scenery contacts (6154 bytes).
Identity-first read-only evidence is build/race-collision-math-ghidra.json,
build/race-collision-response-ghidra.json and build/race-collision-math-data-ghidra.json.
Every full body and reported caller window is authenticated against SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Independent decoding retains398/330/452/180/374 starts and all CFG stack merges.

E6B0 receives a borrowed464-byte physics/camera record, airborne DWORD and double
gravity scale. It keeps the distinct ground, drift and airborne schedules, loads
unaligned AC/B4/BC/C4/CC doubles, preserves explicit binary64 spills alongside
extended x87 intermediates and uses original FSIN/FCOS/FPTAN/FPATAN/FSQRT behavior.
The step is the actual double0.013888888888888888; no measured72-Hz or argument-unit
claim follows from that coefficient. Quarter turn is the approximate1.570798,
not a substituted pi/2. Gravity9.81, grip1/24 and drift1/36/0.2 constants retain
original binary64 values and evaluation order. No zero-mass/inertia, trig range,
NaN, traction, velocity or angle guard is added.

EC20 receives two records and contact X/Z/angle doubles. It derives lever arms,
uses actual Menu_SignDouble for orientation/closing tests, and updates impact,
linear velocity, yaw and the quarter-unit separation nudges only on the original
sign gate. Mass/inertia/restitution arithmetic and which intermediates spill
remain unchanged. F6F0 receives one record and three doubles, scales restitution
by0.3 and bounds its spilled torque at +/-0.1 with the original unordered test.
Both routines retain signed-zero/raw zero-angle tests, NaN sign=-1, partial store
order, aliasing and unguarded denominators. Their return values are original0/1.

F050 clears both records' impact/contact fields before broad-phase rejection,
then checks four edges against four edges using actual sign calls. F960 consumes
counted32-byte segments, scales endpoints by0.04596 and checks four scaled
record edges; its failure does not clear record impact/contact fields. Their
capacity guard is EBX>=64 before committing another contact. The low Z DWORD
is written after incrementing EBX through a base-8 relocation: the actual first
write is still index0, not storage before the array. At most eight doubles are
committed to each coordinate array. Partial scratch survives failures; a ninth
accepted crossing returns0 without publishing that ninth point. Mean accumulation,
farthest-pair selection and response/point-transform calls retain all original
spills, comparisons and ignored response returns. F050 allows one contact;
F960 requires two. If no strictly positive farthest distance is selected, native
index homes remain uninitialized, potentially causing unrelated reads/faults.
No default index, deduplication, containment solver or degeneracy guard is added.
F050 publishes both contact positions; F960 does not introduce such stores.

Two semantic writable4x2 edge arrays at492AB0/492AD0 contain
{{0,1},{1,2},{2,3},{3,0}}. Original loop ends are base+32, not copied neighboring
string bytes. Four writable64-byte coordinate arrays at4C4B50/90/BD0/C10 are
loader-zero in the original .data virtual tail (raw-data end RVA BCE00, virtual
end24BF80). Ghidra's zero reads are corroborated by PE headers; there are no file
payload bytes for those arrays. The eight-contact guard and complete writer/
reader xrefs establish their consumed capacity independently of racer settings.
No leading element is fabricated for the base-8 operand. Declarations emit four
64-byte COMMON objects,256 logical zero-fill bytes, not original opcode payloads.
Twenty-three semantic const doubles add184 readonly bytes at4792C8..479388,
excluding unreferenced4792D8/479330. Data initializers and edge values must agree
with authenticated original fields; no old data owner overlaps these objects.
Borrowed record/segment views and64/120/160/72/160-byte native frames allocate
no additional global state and retain all existing assertions.

Complete-TU C candidates emit1300/996/1518/586/1219 bytes. The documented symbolic
native schedules emit1388/1061/1693/611/1401. Six actual scheduling NOPs remain at
40F14E,40F1D3,40F22A,40F62D,40FA2C,40FA80; these are authenticated interior
instructions, not extent padding. Calls, branches and DIR32/REL32 addends are
emitted by pinned VC4.2. A rejected missing-OFFSET spelling and its complete
sources/logs are retained under rejected-offset-spelling. Symbol-first array
operands retain register indexing. No _emit, instruction blob, guessed ALIGN,
extra frame local, unit split, removed assertion or weakened comparison is used.
The historical reason for the particular native schedule/flags remains unknown.

The new group is closed through existing actual Menu_SignDouble and177-byte
four-point transform; no unsourced response stub is added. The collision
coordinator22680 remains unsourced, with its direct unsourced children reduced
from8 to5. Projection/wheel/shadow allocation bounds, full parent source, other
physics roots, LISA region mapping, production linking, native integration and
original executable layout/equality remain unfinished. A relocation-aware match
for these functions is not exact executable equality.

The expanded fresh paired receipt has513 cases:500 returns and13 processor
faults. Every1734 new-root and84 existing-helper instruction start executes in
both lanes (1818 total, none uncovered). All11314 sign and309 point-transform
entries use actual complete pinned production objects. There are no boundary
models or original-code fallback. The513 cases retain full per-step GPR/EIP/
EFLAGS/x87 physical state, ordered memory/fault traces, complete fixtures, global
scratch, stack, return and nested-call equality. Six masked x87 profiles, drift/
airborne/slope and restitution variations, zero/negative masses and inertias,
NaNs/infinities/large angles, aliases, malformed edge indices, pointer/readonly
faults, arbitrary geometry, ninth-contact overflow and degenerate frame seeds
are explicit. Coverage does not certify native hardware exception delivery.

Independent checks cover four stationary integration fixtures, two stationary
response fixtures and eleven exact-rational rectangle contact/scratch/mean/call
outcomes. Rectangle zeros additionally derive their IEEE sign through exact
dyadic floating operations; no sign mask or tolerance is used. The original
negative-zero intersection differs from an unsigned rational zero and remains
bit-exact in both producer and execution comparisons. A507-case earlier receipt
is retained separately; the extra focused cases cover drift drag saturation,
broad-phase rejection and coincident scenery selection without a production fix.

The complete object adds68 .data bytes (64 declared edge bytes and4 compiler
alignment bytes),184 semantic .rdata bytes before unchanged private literals and
four64-byte COMMON symbols. Every previous .data/.rdata byte, relocation and
COMMON owner remains unchanged. These object offsets are not an original-layout
recipe. Full workflow,171 tests, fidelity, data/ownership/provenance/history/export
audits and the normal actual-index gate protect618 previous matches. SQLite, SQL,
inventory and both dashboards record actual fresh results. Production linking
and exact executable equality remain unfinished.

## Pure C port (race-reflection-v1, race-collision-pair-v1)

Both `Race_ReflectVelocityOnNormal` (`0x2a8d0`) and `Race_ResolveVehiclePairResponse` (`0xec20`) in
`decomp/src/race.c` are now ported to readable, assembly-free pure C:

- `Race_ReflectVelocityOnNormal` preserves the yaw/pitch reflection across a surface normal
  (using `atan2(nz, nx)` and `atan2(ny, nx * cos(-yaw) - nz * sin(-yaw))`),
  early return when `perp > 0.0`, and inverse rotation back to world velocity.
  Contract `race-reflection-v1` (`tests/race_collision_math_batch/run_reflection.py`)
  verifies 8 cases, 4 mutation detections, and the native caller.
- `Race_ResolveVehiclePairResponse` preserves the zero-offset angle guard, `Menu_SignDouble` gate
  (`dx_a * sin_n - dz_a * cos_n` vs `(vax - vbx) * sin_n - (vaz - vbz) * cos_n`),
  `fabs(rel)` impact publication at `+0x1b8`, angular velocity updates without
  redundant `mass * 2` division, linear velocity updates, and unit-normal
  position nudges scaled by `g_raceCollisionPairNegativeNudge` /
  `g_raceCollisionPairPositiveNudge`. Contract `race-collision-pair-v1`
  (`tests/race_collision_math_batch/run_pair.py`) verifies 5 cases, 2 mutation
  detections, and the native caller.
- Limits: full-game integration and `Race_SolveCollisionImpulse` (deferred after a `5e-8`
  floating-point angular velocity difference) remain tracked separately.
