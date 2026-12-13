# Complete four-wheel contact and event consumer

Direct owner `race_vehicle_contacts` covers the complete4645-byte function at
RVA26B40, SHA256
`5461b57d37fe8ae31cc33da4f7dd32d3208085f21d12030a2a94fc5470dc93dd`.
The authenticated original has1066 instruction starts and eight direct callees,
all with existing production sources. Its sole caller42274B in the remaining
collision coordinator passes a signed racer index and contact event. Identity-
first read-only/discard Ghidra transcripts are retained in
`build/race-vehicle-contacts-ghidra.json` and
`build/race-vehicle-contacts-data-ghidra.json`. Decompiler historical names and
old annotations are not source-language or fidelity evidence. Original filename,
translation-unit boundaries and implementation language remain unknown.

## Observed frame and extended arithmetic exception

The native frame is364 bytes: racer offset0, reused scalar/integer work4,
racer-word cursor12, packet cursor16, untouched word20, wheel/racer offset24,
negative-height sum28, side sums36/44, diagonal sums52/60, wheel X68,
four heights76..108 and four64-byte packets108..364. Packet0 is later reused
for temporary integer conversions and wheel pointers. A packed typed frame and
layout assertions document these physical aliases without clearing additional
bytes. The original initializes all five accumulators and selected cursor words;
it leaves the rest untouched until native writes. Stack-depth propagation agrees
at all1066 starts. Physical outgoing float slots lie outside the local frame.

The source uses an original-evidence whole-frame/access/flags/private-x87 symbolic
assembly exception. Extended FCOS/FSIN intermediates and the triangle-plane
operand schedule feed private FTOL without intermediate binary64 spills. Pinned
C long double is binary64 (asserted), and ordinary C value arguments cannot
express that extended operand schedule. Existing measured whole-C frame/fault
counterexamples in `windows_race_collision_leaf.md` and
`windows_race_player_hud.md` constrain the same borrowed-frame and repeated-read
behavior. No whole-C candidate or C match is claimed for this function. Actual
symbolic instructions name typed offsets, real production callees and canonical
C data; no original instruction-byte arrays, emits, invented padding, trimming,
stubs or extra guards are introduced. Scheduled native NOPs remain instructions.

## Behavior and shared data

Four rotated wheel contacts publish previous/live material tags and full ray
packets. First-wheel special ground may replace the caller's physical event
argument with1. Lap/checkpoint crossings, finish/position/timer publication,
triangle-plane calculations, tracking-quarter states, grip calculations and
particle/mesh/audio transitions retain original order and repeated live reads.
The REP packet copy retains incoming DF. Unbounded mesh counts retain native
signed/wrapping and memory-fault behavior; no buffer capacity is inferred.

All writable state reuses existing canonical definitions: racer/player/camera
pointers, particle scratch639330, model/material/AI grip arrays, packed style-
score span492A08, mesh scratch603AE0, wheel scratch5537D0 and transformation
sound cooldown619300. Interior operands use base+verified offset, including
style3/score overlap, AI model factor492358+88, mesh vertices603AE0+8, and
wheel vertices5537D0+8. No new zero-fill labels or writable storage are needed.

Seventeen separate readonly binary64 cells479D80..479E00 are semantic numeric
C initializers:50,20,0.25,1024,4,2,3,100,1.2,0.2,1.6,6,25,10,0.5,1,150.
Their complete136 bytes are authenticated against the original PE and Ghidra
reads. The new correspondences do not alias numerically equal older constants;
original distinct operand addresses are preserved. Existing error string499248
and smoke-frame pointer497FF8 reuse their existing owners.

## Validation scope

The default pinned profile emits the complete4645-byte isolated COMDAT with299
verified references; strict focused comparison passes without an owner override.

Paired checks use264 fixtures:252 returns,11 memory faults and one bounded
nonreturn for the original million-vertex mesh walk. All1066 parent instruction
starts, all16 FTOL starts and all12 CRT RNG starts are observed. Normalized RNG
observes17 of20 starts; its fatal diagnostic tail is not exercised. Four actual
source functions (parent, FTOL, normalized RNG and CRT RNG) run at separate
addresses with original executable pages zeroed in the source execution. Six
explicit service models cover raycast, special ground, particle publication,
spatial audio, mesh publication and logging. No private CRT math model is used.
Complete compared writable data, heap, normalized stack, events, GPR/flags/ESP
and x87 state agree within those service boundaries. There are836 independent
return/height/grip/cooldown/finish oracles. Twenty-four typed data records total
958 authenticated bytes, including all136 new constant bytes.

The shared score-storage gate adds this fourth complete owner: all15 native
DIR32 consumers/addends now require fresh manifest-bound verification. No old
source/header or writable initializer changes. Full-queue preservation,
native shared-zero observation, database/export audits
and actual-index verification are recorded with the batch. Relocation-aware
function equality does not establish original code/data placement, a complete
production link, full native game acceptance or exact executable equality.
