# Vehicle effects and skid-ring driver

This record covers the complete 9816-byte Windows root at RVA2BC80, owned by
`race_vehicle_effects`. Original source filename and translation-unit boundaries
are unknown. Its SHA256 is
027c71eb784c7e7cf7a4193fc855e128391ce502508e754bada9490ece35aad2.
The complete81-byte caller at42BC20 calls it at42BC5B without arguments when
the selected racer's354,358,35C fields are all zero, before333E0,338D0,33F90.
The caller is already sourced in the complete race translation unit.

Identity-first read-only/discard Ghidra evidence is retained in
`build/race-vehicle-effects-ghidra.json` and
`build/race-vehicle-effects-storage-ghidra.json`. The three root reads cover
4096+4096+1624 bytes. The independently authenticated complete disassembly in
`build/race-vehicle-effects-instructions.json` covers2451 instruction starts.
No Ghidra analysis or original assets were modified.

The root implements two independent skid-state paths, four possible particle
publications, a700-slot geometry ring, descriptor mesh/spatial updates, saved
wheel corners, and first-pair voice stopping, retuning and replacement. All ten
direct callees have complete production source. Counts of native call sites:
179 private _ftol,20 RNG,4 publisher,2 mesh setter,2 spatial grid,2 object move,
2 log,3 intrinsic remainder,3 voice resolver and2 spatial sound. The two paths
are intentionally asymmetric; in particular only the first uses the2F8 override,
and first activation maps sample9 to4 after the modulo10 calculation. Continuation
uses modulo9. Active racer/player/model pointers are reloaded in their original
order; callback mutations and native invalid-pointer accesses remain observable.

## Assembly exception

The complete source expresses the native schedule as symbolic VC4.2 inline
assembly. Its instructions name real C data objects and real production callees;
it contains no opcode byte arrays, _emit, object/code patches, embedded original
code bytes, synthetic callee or shortened extent. VC4.2 requires explicit ST(0)
operands for the one-operand arithmetic spelling.
Symbolic indexed operands place the C symbol before registers; the opposite
spelling compiled while dropping the index, caught before adoption by complete
disassembly and the strict comparison. No raw address substituted for a symbol.
The integer branches retain the original FNSTSW status tests, including unordered behavior. The original internal
NOP instructions remain explicit; no new alignment or fill was added.

The protected reference exposes179 private ST0-to-EDX:EAX conversions, three
private ST0/ST1 remainder boundaries and extended operands across integer loads,
state publications and calls. VC4.2 long double is eight bytes, but that fact
alone does not prove ordinary C/C++ must spill or cannot recover this function.
Complete-owner C and C++ experiments below emit the actual private conversions
and remainder calls without assembly. Their measured scheduling/frame differences
remain unfinished recovery, not proof of historical assembly. The historical
Ghidra C loses expressions and reports extraout_ST*; it is evidence to investigate,
not an authoritative source model. No new assembly exception is adopted here.
The complete ordered reference and strict comparator remain protected until a
high-level replacement passes every gate.

## Authenticated data

Eighteen immutable binary64 cells at47A058..47A0E0 are numeric C definitions:
four slip-window endpoints,8, half-pi,0.4,0.2,1024,2048,100,50,4,30,20,9,25,10.
The four endpoints and half-pi retain the observed decimal values, with all eight
compiled bytes checked against the authenticated original.

The writable numeric view at4973C0 spans57 DWORDs/228 bytes, through the last
bounded volume read at4974A0. Frequency starts at497458 (+152) and volume at
497480 (+192). Modulo9 selects0..8; modulo10 remaps9 to4, also leaving0..8.
The intervening zero DWORD before the volume base is retained as numeric data.
These access bounds establish no logical table allocation beyond that view. The signed material gate accepts0..39: indices38 and39 therefore
alias the first frequency cells10000 and12000. The intervening packed flags are
preserved numerically. No separate storage, extra bounds check or correction is
introduced. The physical view does not establish a larger allocation or impose
new input bounds. Negative, nonfinite and out-of-range arithmetic retains native
indexed accesses.

Two writable C strings at49936C and499390 are respectively
"FEL VID LI_MOVEOBJECT SLADD OBJ 2\n" and
"FEL VID LI_MOVEOBJECT SLADD OBJ 1\n", including the terminating NUL. Neighbor
padding and the following error string are not claimed as part of these symbols.

Four canonical race definitions become exact typed extern views into the adopted
original zero region: setting552E58, cursor5532F0, descriptor pointer563CEC and
geometry5DFE70. The existing Race_InitSkidObjects producer allocates5780h descriptor
bytes and visits them at20h stride; the driver advances and wraps at700. Geometry
uses a196-byte stride (49 DWORDs). Eight XYZ vertices begin+8 and four five-DWORD
triangles begin+104; the final three DWORDs at+184 remain untouched. The existing
RaceSkidGeometryRecord[700] type, assertions and initializer behavior are retained.
The new descriptive overlay also asserts the complete size and offsets. No
additional geometry buffer or per-label zero-fill allocation is introduced.

## Historical validation at initial reconstruction

The pinned complete owner produces9816 bytes with830 relocations, a complete
relocation-aware match. All1074 previously compiled physical functions retain
identical bytes and relocation lists, and all pre-existing source function bodies,
headers, mappings, flags and ranges remain unchanged. Only four canonical race
storage declarations become extern views. The queue is642 relocation-aware
matches,430 differences and1 blocker across1073 reconstructed entries;57 inventory
entries remain unreviewed. Unique matched code increases by9816 to98484 bytes.

The paired diagnostic executes215 fixtures (206 returns and9 CPU memory faults),
reaching all2451 original root starts and2890 original starts across15 actual
source functions. It compares call traces, full game/fixture data, published
particles/meshes, faults, callee-saved registers and x87 values/control/status.
Four independent oracle fixtures check stop/force asymmetry, cursor wrap,
triangle topology/materials, overlapping material rows and untouched tail words.
The root, private conversions and remainder dispatch, RNG, publisher, mesh setter,
object move/grid update and voice resolver run as actual compiled source.
The successful service boundaries are Log_Printf and Race_PlaySpatialSound;
there is no source fallback into original executable sections. The linked
remainder descriptor is rebuilt from compiled semantic data and relocated code
references. Thirty-five source data records (1016 bytes) are authenticated.
Eleven fixtures retain caller-saved GPR differences in existing helper code;
this does not establish whole-helper instruction equality or native game behavior.

The production link diagnostic uses109 complete code objects, fresh eight import
libraries, absolute SEH and shared-zero support. The2BC80 definition resolves;
missing definitions fall from3 to2, with0 duplicates:22680 and36990 remain.
The sole comparison blocker remains Lisa_DrawPerspectiveRows' discontiguous
complete-section mapping/private ABI. Different and blocked bodies are unfinished.
Final completion, the actual-index gate, native shared-zero observer and audits
are rerun against final inputs. Native game startup/menu/input/audio/race/shutdown,
complete linking, original absolute layout and exact executable equality remain
unproven.


## Complete-owner C/C++ recovery campaign

Fresh identity-first original/caller reads are retained in
build/parallel-vehicle-effects-evidence/original.json, SHA256
ab032ca16a6f21e893555d7940131a3cc6568eb973fb3bfafc5835d1b5d115a2.
The native root has2451 instruction starts,830 relocations,219 calls, a60-byte
local frame,91 FILDs,32 FSTPs and26 existing NOPs. No source NOP, instruction
payload, padding or new callee is used in the high-level candidates.

A complete ordinary C owner replaces the entire root in experiments, retaining
all18 doubles, both strings, the full57-word writable view and all existing types.
It expresses both independent state paths, all four particle publications, the
700-record ring, descriptor/geometry updates and voice behavior. An independent
x87 stack trace first checks every assembly mnemonic against authenticated native
instructions; it is analysis only, never an executable producer. The first four
corner conversions are C,S,-C,-S; both later pairs use the original symmetric
negative bases. C3/unordered sound behavior and the unequal path gates remain.

Version2 uses one actually consumed60-byte packed workspace for the native
phase lifetimes, explicit binary64 particle product stores before RNG, and final
scale stores after the random multiply/add.
These are observed original stores, not compiler frame padding. Native ESP+18
holds integer conversion data; a preliminary pointer interpretation was corrected
before compilation. The current compiler still adds other homes outside the
workspace; a60-byte record does not establish a60-byte generated frame.

| Complete candidate | Actual code bytes | Compiler local bytes |
| --- | --- | --- |
| C v1, default profile | 10207 | 108 |
| C v1, /G4 | 10207 | 108 |
| C v1, /G5 | 10291 | 108 |
| C workspace v2, default | 10209 | 76 |
| C workspace v2, /G5 | 10295 | See retained frame receipt |
| C++ workspace v2, qualified runtime declarations | 10363 | See retained frame receipt |
| Protected original/reference | 9816 | Native60; raw naked compiler placeholder differs |

Default has no explicit processor option. The /G4 candidate's complete code and
references equal default; /G5 changes integer-load scheduling but neither emits
the26 native NOPs. This does not authenticate the historical processor setting.
C v1 and workspace v2 each emit179 _ftol, three intrinsic remainder calls and all
219 original call sites; they also emit12 FCOS,20 FSIN, two FSQRT and four FPATAN.
C workspace v2 still has78 FILDs and38 FSTPs versus91/32 native. Its first frame
allocation is76 rather than60 bytes, and the pre-RNG FSIN/multiply/store ordering
also differs. These concrete mismatches reject adoption; no range is trimmed.

C++ preloads SDK declarations outside an explicit game C-linkage block and makes
actual initialized const definitions explicitly external. The unchanged assembly
control with that same wrapper retains the whole9816-byte match and storage,
publics and raw frame. Earlier C++ trials failed the mandatory runtime ABI unit;
[the narrow declaration correction](windows_runtime_memory_io_c_linkage.md) lets
the complete C++ candidate reach comparison, where it still differs. Neither
frontend result establishes the historical source language or owner boundary.

All13 common-runner trials, baseline/candidate hashes, controls, real exit states
and preservation findings are indexed in
build/runtime-memory-io-linkage/vehicle-trials.json. Five controls validate, six
candidates differ and two early runs fail ABI compilation. No candidate is adopted.
The largest per-hypothesis count is four; earlier failures remain charged. Six
reachable source trees under refs/reconstruction-candidates/20261128-vehicle-effects
retain both C proposals and both pre/post-guard C++ contexts; candidate-trees.json
binds their exact inputs. No duplicate production source archive is added.

The root rotates after the measured expression, CPU, used-storage and frontend
hypotheses. Failed trials do not prove original assembly. Continue independent
recovery until new source/compiler evidence justifies returning. Current canonical
preservation, fresh calibration/tests/link and staged acceptance are retained under
build/runtime-memory-io-linkage, separately from the historical receipts above.
This campaign adds no source match or recovered C/C++ byte. Complete executable
layout, literal equality, clean target-identical builds and native smoke checks
remain unfinished.


## Four numeric read views after33874788

Three further common-runner trials in build/vehicle-particle-read-views retain
an unchanged9816-byte assembly control, a complete10209-byte workspace C control,
and a complete10177-byte four-read candidate. The C control has identical raw
code/references, storage/publics and frames to the earlier qualified v2 despite
whole-object debug differences. Production is restored; neither C body is adopted.

Three already matched assembly-free C routines supplied new compiler evidence for
a bounded return after rotation: explicit ordinary/const signed integer reads can
emit direct-memory FILD where a volatile lvalue produced MOV/stack/FILD. The
candidate changes only four unclassified_08 geometry numeric read views; stores,
global captures, workspace, expressions, declarations and flags remain unchanged.
Its source SHA256 is
713b22ed0d08b528398705f20d833cde5e84e276a742ca2580cf29d94caae098.
Two reachable trees under refs/reconstruction-candidates/20261128-particle-read-views
retain the exact current-context control and candidate; candidate-trees.json binds
them. The earlier13 trials/receipts are unchanged, not reset or relabeled.

The candidate emits four direct FILDs and74 stack FILDs, versus0/78 in its C
control and68/23 native. All219 call identities/counts and complete data/publics
remain. Both C bodies still allocate76 local bytes rather than60, and retain38
FSTPs rather than32. The four candidate reads precede FCOS; native reads follow
FCOS and precede FSIN and the cosine product. Candidate FSIN follows that product.
Both offset stores precede RNG; final scale rounding follows random multiply/add.
Thus the32-byte reduction demonstrates instruction selection only. It preserves
neither the accepted full match nor the native FP/read schedule; no fault, alias,
nonfinite-value or callback-equivalence claim follows. No extent is shortened,
comparison weakened, padding added or source match credited. Continue independent
recovery while retaining these concrete exclusions.

## Pure C behavioral port (0x2bc80)

`Race_UpdateVehicleEffects` in `decomp/src/race_vehicle_effects.c` has been ported from
inline x86 assembly to pure assembly-free C compiled under pinned VC4.2 `/TC
/O2 /Gy /Z7 /G5`.

Preserved behaviors and layout constraints:
- All 7 ordered operand reads into `g_skidMaterialAudioData` at offsets
  `(0, 152, 152, 192, 152, 192, 0)` required by
  `tools/race_surface_voice_layout.py`, plus the `.RTEXT$V0` data segment
  placement.
- Both independent wheel-pair paths (pair 1 with force gate `+0x2f8`, speed
  threshold `8.0`, voice start/update/stop; pair 2 with speed threshold `10.0`,
  no force gate, no voice stop).
- `fmod(mat, 9.0)` compared against `fmod(*(int32_t *)(racer + 0x168), 9.0)`
  (caught during differential testing — NOT `+0x15c`!) for voice continuation vs
  replacement, and `fmod(mat, 10.0)` with `9 -> 4` remapping for initial sound
  playback.
- `volatile double p_drag` prevents VC4.2 from factoring
  `Random_GetUnitFloat() * g_skidParticleDrag + g_skidParticleDrag` into a
  `$T` temporary constant relocation, leaving zero compiler-generated temp
  relocations.
- Explicit IEEE-754 NaN bit checks (`SKID_GT`, `SKID_LT_OR_UNORD`,
  `SKID_EQ_OR_UNORD`), `atan2(dz, dx) + g_skidHalfPi` quad orientation, 8-vertex
  / 4-triangle mesh publication with descriptor cursor wrapping at `700`,
  spatial-grid error logging (`g_skidFirstMoveError` / `g_skidSecondMoveError`),
  and saved corner history.

Verified under contract `race-vehicle-effects-v1`
(`tests/race_vehicle_effects/{caller.c,run.py}`,
`tracking/contracts/race_vehicle_effects.json`,
`tracking/behavior/0x2bc80.json`): 12/12 differential cases passed against
`0x42bc80`, 9/12 detected the `*(int32_t *)(racer + 0x29c) = 2` mutation, and
the native caller passed (candidate exit `0`, negative exit `86`).
Evidence:
`build/race-vehicle-effects/2643f986b1dd4fdbb60f02dfaf40c437/result.json`
linked against
`build/production-link/0c66458b91c745098cb2e8dc6271ffe3/result.json`.

Exclusions: end-to-end gameplay rendering/audio and unmasked x87 exception traps.
