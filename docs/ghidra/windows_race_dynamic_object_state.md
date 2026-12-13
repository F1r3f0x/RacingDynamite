# Windows vehicle-object shared state

Authenticated original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner race: existing complete race.c and dedicated race_object_state.h. Original
translation-unit names and mesh scratch allocation sizes remain unknown.
Baseline0EECC59 has364 relocation-aware matches,451 different,2 blockers,
817 reconstructed functions and26 unresolved production-link symbols. This
batch reconstructs six evidenced cells, not the remaining vehicle-object body.

## Evidence and data ownership

Read AGENTS/workflow and preflight producer RVAs1B470/1D190 and consumer3D540,
source, auxiliary header, ownership, mappings and this evidence. Original FPO
extents remain6396,5552 and2398 bytes. Ghidra's body unions are smaller for the
producers; no strict comparison extent is trimmed to those unions.

Fresh read-only program identity precedes inspection in race-d540-next-ghidra,
race-d540-storage-next-ghidra and race-object-cell-xrefs-next-ghidra JSON files
under build/. All21 requests succeed. The consumer's complete600 instructions
are fetched as500+100; all four caller xrefs are present. Complete pointer/flag
xref lists contain28,41,23,23,77,24 references for the cells below. The racer-count
list is explicitly paged100+100+20. Raw full FPO instructions and caller contexts
are independently decoded from the authenticated PE in each batch audit.
Semantic Ghidra labels/comments and retired DOS-source annotations are not proof.

| Original cell | Source backing | Native producer / use |
| --- | --- | --- |
| 5DB02C | g_pRaceCarDescriptors5DB02C | 41C2BD stores allocation of32*NumRacers bytes; body descriptors |
| 552FBC | g_pRaceWheelDescriptors552FBC | 41C344 stores allocation of128*NumRacers bytes; four descriptors/racer |
| 552F70 | g_pRaceModel7Descriptors552F70 | 41C386 stores allocation of32*NumRacers; model7 descriptors |
| 552F20 | g_pRaceShadowDescriptors552F20 | 41C3C8 stores allocation of32*NumRacers; shadow descriptors |
| 563DA4 | g_pRaceWheelModelGeometry563DA4 | 41D204 stores allocation of210h bytes;44 records of12 bytes |
| 54F930 | g_raceObjectUpdateSuppression54F930 | Live reads gate body/model7/shadow spatial updates; wheels still update |

Each is exactly one source-built4-byte zero initializer,24 bytes in total,
matching the authenticated loader-initialized original image. All six VAs come
from actual absolute memory operands, not equality-of-value address guesses.
No previous correspondence changes. There is one definition per cell. Future
scene, mesh and vehicle-object reconstruction must use this backing; do not emit
new aliases as independent storage. Existing game-state-owned car-name pointer
553788 and ghost-owned model/offset tables552E60/553300/5533B0 remain unchanged.

Four pointer types reuse the established32-byte LisaObjectDescriptor. The fifth
uses a named12-byte record with vertex_count at0 and opaque DWORDs at4/8;
producer41D4C0/41D4D2/41D4F2 writes all three. Assert all offsets, pointer/flag
width and descriptor size. Do not identify the opaque fields from a legacy name.
The producer allocates528 bytes but accounts NumRacers*48 in the memory counter;
this discrepancy is an original bug to preserve when that function is recovered.
The suppression flag's initial zero is established, but its complete lifecycle
is not inferred merely from the inventoried reads.

## Compiler and current-build preservation

Initially placing these declarations in race.h perturbs allocation in several
unmatched race routines. That experiment is discarded. A dedicated auxiliary
header included after the existing definitions retains all46 existing race
function instruction bytes. Eleven functions reference renumbered private $T
numeric symbols; each still targets the identical readonly section bytes and
actual offset. The audit proves that identity source-to-source; production
function comparisons remain strict and unchanged.

The compiler exchanges the ordinary .data/.rdata COFF section order. Existing
4880 readonly bytes,2324 writable bytes, all their relocations, all other data
COMDATs, COMMON extents and established symbol positions remain unchanged by
semantic section identity. The writable section adds precisely the24 zero bytes
for these cells. No padding or executable bytes are copied, and no metadata/
section order is treated as proof of original linked placement. Full and actual-
index builds must preserve runtime material in all78 other complete units,
818 existing physical function definitions overall and every364 prior match.

## Concrete remaining reconstruction

sub_0043D540 is a one-argument cdecl dynamic-object update, not a chase camera.
Its four callers are Game_StateDispatcher, the overview routine35910 and wreck/
crash routines307B0/32040. Its only direct callees are the already source-built
ftol, Lisa_UpdateObjectSpatialGrid, Lisa_MoveDynamicObject and Log_Printf. Fresh
instructions recover all inputs omitted by the decompiler's private ftol calls.
Shadow Y and its height bounds use racer+120 ground height, not racer Y; X/Z
bounds are strictly below0/above50000, retaining equality. Articulated-wheel Z
scales the wheel offset by1.5, not the model vertex. Normal mode changes only
wheel0/1 X/Z vertices but still updates four wheel descriptors.

Complete source implementation is deferred for an explicit data prerequisite:
mesh scratch begins5537D0 with820h bytes per wheel,2080h per racer; shadow mesh
scratch begins603710 with78h per racer. The producers iterate the live racer
count, without establishing the static allocation end. Default racer counts,
neighbouring globals or a convenient eight-slot guess do not prove those extents.
Do not emit undersized or guessed arrays merely to remove a link root. Tracking
records these three functions as analyzed, not reconstructed or matching.

Independent file condition/range and requested-size-local trials are retained in
build/file-read-condition-trials-next.json and file-requested-local-trials-next.json.
They do not recover the one-byte read or seven-byte write differences; file.c is
restored byte-for-byte to HEAD. Those functions remain different and unfinished.

The six compiled initializers and shared-state correspondences are data progress
only. Full completion,163 tests, fidelity/provenance/export checks and the normal
actual-index gate remain required. Production-link diagnostics remain unresolved;
no function match, complete non-code layout, native game behavior or byte-identical
executable claim follows from this batch.

## Vehicle-object body follow-up

The complete3D540 body is now reconstructed independently of the missing storage
extents; see windows_race_vehicle_object_update.md. Incomplete external scratch
arrays leave both buffer definitions unresolved, with no guessed capacity or
initializer. The earlier body deferral is historical; the data prerequisite
remains active for production linking and original layout.307B0/32040 remain
analyzed, unsourced callers.
