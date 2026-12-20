# Complete road-reset and camera/state publication root

Existing race owner, Race_ResetVehicleToRoad RVA35910/4210. Original source/TU names remain
unknown. Fresh identity-first read-only evidence is in build/race-overview-ghidra.json
and race-overview-storage-ghidra.json; all original bytes and actual dispatcher
calls4176a5/417904 are inspected. Original SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
FPO independently records52 local bytes, four saved registers and no arguments.
Complete decoding gives1125 instruction starts, including one internal alignment
NOP. No code range is changed, truncated or padded to accommodate output.

The saved Ghidra Camera_UpdateOverview name understates the native operation.
The routine chooses road geometry, averages selected polygon vertices, publishes
camera/region state, queries ground twice with the original X-minus20 retry,
replaces a body mesh when requested, rebuilds four wheel vertex streams, then
resets racer/configuration/camera motion and calls the actual vehicle-object updater.
The original sub_ name is retained. It is not implemented as a camera shortcut.

## Types, data and missing dependencies

The borrowed52-byte frame uses measured unions for reused scratch, wheel/placement
state and raw binary64 coordinates. Six new assertion groups cover the actual
home offsets, scalar widths and the consumed64-byte ground-result window. The
window is a reader view, not a guessed allocation extent or new result storage.
The native nested copy restarts its source index for every row: the same sixteen
DWORDs are repeated four times into the256-byte racer packet. This original quirk
is preserved, rather than replacing it with a consecutive64-DWORD copy.
Every native stack reference is checked through a whole-CFG ESP-depth computation;
all1125 instruction starts are reachable and every merge agrees, with entry ESP
at RET. Saved-register and outgoing-argument adjustments remain explicit.

Reuse every canonical racer/player/configuration/road/PLC/MSH/descriptor/model/
offset/lookup/camera cell. The existing incomplete g_raceWheelGeometryScratch
address is used with its real+8 addend; no wheel allocation/capacity is invented.
Lisa-owned g_lisaVisibilityRegion already has one real source definition. Its
missing correspondence63c5d8 follows the native root write, all13 xrefs and the
original culler/visibility reads. No duplicate region state is defined.

Six consumed binary64 constants at47a540/548/550/560/568/570 are numeric C
initializers (48 bytes). The unused47a558 neighbor is excluded. Preserve the
historical quarter/full-turn approximations, degrees scale57.295779513082195,
angle units10 and camera scale0.04596. Two writable C diagnostics reproduce their
whole31/54-byte original strings, including Latin1 byte344 octal, newline and NUL.
The exact source strings are verified against original bytes; no assets change.
There are nine new verified bindings: six coefficients, two strings and the
already existing Lisa region cell. No old binding changes.

Two newly reached production dependencies remain unsourced: track-triangle query
27dc0/2406 (five DWORD arguments, returned pointer) and orthographic culler48c30/572
(no arguments, native zero return). Their complete original instructions, callers
and decompilations are retained in the storage evidence. Calls remain actual
external functions; no success, empty-query or culling stub is introduced.
Existing Lisa_SetDynamicObjectMesh217/source213 and vehicle updater3d540/2398,
source2560 remain different. FTOL uses the real source-built39-byte private ABI.
A source root can expose these deeper link dependencies; linking is unfinished.

## Native precision and ordering exception

Symbolic x87/IDIV/ST0-call-frame assembly preserves hardware trig, live extended
intermediates, mixed binary64/raw-word publication, integer divide traps, exact
signed/wrapped centroid arithmetic, and repeated active-index/pointer reloads.
It preserves the original20-byte PLC stride with the actual+20 read, unchecked
mesh counts/indexing, gap scans, zero-sample divisor, retry/log behavior and low-word
ADD AX option. There is no new validation or bug repair. The neighboring earlier
C/x87 witnesses document lost precision/read order; no new complete ordinary-C
root candidate or exhaustive C-lowering impossibility is claimed.

The first complete syntax trial compiled4204 bytes but lost scaled array indices;
those forms are rejected. Explicit indexed C-array syntax restores every index.
Plain ALIGN4 stretches an earlier LEA instead of emitting the original NOP.
An ordinary C label at the existing polygon-count load limits that compiler block,
so ALIGN4 reproduces the real setup alignment and the entire4210-byte COMDAT.
Other anchor/size/global-optimization trials are retained and rejected. The accepted
source uses the unchanged pinned profile, actual typed views and named targets;
there is no emit directive, original opcode payload, extra NOP/prefix, comparison
exception, original-library code or final-image patch.

## Focused results

Complete race and FTOL units compile; all4210 root bytes and39 FTOL bytes match
with strict verified-reference comparison. /tmp/probe-race-road-reset.py executes
287 original/source pairs:221 returns,48 deliberately guarded memory faults and18
native integer-divide faults. All1125 root and16 real FTOL instruction starts
execute, including239 real FTOL entries. Full per-instruction GPR/flags, ordered
accesses, final stack/input/global data, faults and physical x87 agree. The source
lane has no original-code fallback. Cull/query/mesh/log/final-update are five
explicit controlled boundaries, not claims about their real implementations.

There are170 independent root geometry/state/packet/call oracles and704 wheel
vertex oracles. Fixtures cover forward/reverse/marker/gap/fallback roads, both
query retries, body flags/player options, zero/nonzero wheel streams, eleven-slot
model endpoints, wrapped active index, live active/camera/query-pointer mutations,
filtered/empty polygon divide faults, protected frame/road/mesh/camera/packet/wheel/
region/return accesses and five extra x87 control words. A protected page directly
after the64-byte query window verifies that four row copies repeatedly read the
same sixteen words. Downward rounding preserves a negative-zero heading after
quarter-turn cancellation; the oracle retains its actual sign. The full receipt
is race-road-reset-paired.json in each corresponding build directory.

All89 older race instruction arrays remain intact in the accepted complete-unit
candidate. Generated private constant/label spellings and actual data definitions
still require full preservation audits. Original whole-section placement, missing
callee behavior and arbitrary unmasked floating traps remain outside this proof.

## Validation boundary

Focused/full comparisons, compiled-data/preservation/provenance audits, required
tests, current SQLite/both dashboards and the normal actual-index gate are mandatory.
Controlled root probes use explicit cull/query/mesh/log/final-updater boundaries and
real FTOL. Such evidence does not certify those missing/differing implementations,
full collision/game execution, original linked layout or exact executable equality.
