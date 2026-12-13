# Complete setup prerequisites: torque rows and AI assignment

Baseline09f1d5b:640 relocation-aware matches,425 differences,one LISA mapping
blocker among1066 reconstructed rows; five unsourced production-link roots.
Owners race_torque_builder (RVA11DC0,734 bytes) and race_ai_setup (196A0,547).
Both are direct prerequisites of unsourced setup root1D190/5552. Original source
filenames/TU boundaries are unknown. Existing units, assertions and extents are
not split or relaxed. The full parent remains an explicit unsourced prerequisite.

Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly sessions build/vehicle-setup-chain-ghidra.json/log and
build/vehicle-setup-child-data-ghidra.json/log retain complete instructions,
untruncated decompilations, caller windows, bounded original bytes and initialized
operands. Independent full instruction listings are vehicle-setup-0x11dc0-original
and -0x196a0-original.json under build. No Ghidra analysis change is saved.

## Torque builder interface and arithmetic

The builder takes nine DWORD argument slots: x0,y0,x1,y1,x2,y2,x3,y3,output.
The last Y argument is read as a full signed DWORD for the final slope, although
only its low WORD is stored as the endpoint. A narrow formal parameter would
silently change high-bit arithmetic; the decompiler's undefined2 type is not the
physical incoming interface. The pointer targets shorts, with no added capacity.

Three signed lengths are wrapped x1-x0,x2-x1,x3-x2. Squared/cubed lengths and the
integer doubled/tripled Y differences retain original low32 arithmetic. Central
slopes use (y2-y0)/(x2-x0) and (y3-y1)/(x3-x1), stored as binary32. Original
lead-slope constants at4793C8/CC are1.2f/2.4f, not idealized1/2;4793D0 is2.0f.
The three cubic coefficient sets are rounded to binary32 before Horner evaluation
and the real compiler-private _ftol conversion. Each positive-length segment
writes one WORD per step. Nonpositive lengths still participate in coefficient
arithmetic but add no samples; one final low-WORD y3 is always published. No
zero-divisor, count, overflow, finite-value or output guard is introduced.

The33 normal source parameter rows are established independently at492568 plus
model*96+row*32 and the alternate492988 group, as recorded in
windows_race_torque_storage.md. They terminate at index199 inclusive. Generic
entry behavior remains unchecked and is not restricted to those normal rows.
Numeric C initializers reproduce all12 original immutable coefficient bytes.
Initial complete C emission is665 bytes versus734; this remains a full-extent
difference and is not a match or an excuse to omit the original interior NOP.

## AI selection, naming and live tuning

The first pass collects models only for player kinds0 and2 into the original
observed eight-slot stack view. Kind1 is AI. Preferred candidates come from four
observed ten-index style rows at4997E0; fallback starts at slot5, restarts scanning
on a reserved hit and has no exhaustion guard. The algorithm does not add newly
assigned AI models to the reserved set. Primary/fallback counters advance exactly
on their native paths; no deduplication or bounds repair is introduced.

Kind1 names are sprintf(dst=player+60,canonical log "%s",model code). Codes are
ELEVEN contiguous FOUR-byte names at497200: COO,BAN,VAC,ENF,RED,BUS,MON,BUG,SMO,
VEG,IGN. The following LIGHT/etc asset names are not part of this view. Existing
log format and player/racer pointers are reused without a duplicate definition.

Rank publication at racer+524 uses the11-element model permutation499A90 and
four11-value integer correction rows499880. The logical table views follow the
four observed style cases and eleven model domain, with actual numeric bytes
authenticated independently. No declaration claims an original allocation end;
style/model/fallback indexing remains unchecked. Complete initialized-data
placement and out-of-view aliasing still require the full image-layout recipe.

AI then updates the EXISTING mutable g_trackSplineModelTuning[model].values[5]
at493988+model*72 with style*0.19+0.4. This writer confirms why the prior spline
loader's numeric table must remain writable and canonical. Readonly scales
479830/38 are source numeric doubles; no second tuning table is created. The
rank/name/candidate/permutation numeric/name views supply424 initialized bytes,
and the scales supply16, all validated from the authentic image. No new zero
backing, file assets, heap helper or production fallback is introduced.

The initial full C body emits533 versus547 bytes and remains different. The
normal completion/index gates must preserve all640 previous matches and all prior
compiled code/reference/runtime-data tuples. Component execution is separately
scoped; a complete C body alone is not behavioral or whole-image certification.
The setup parent, other missing roots, differing routines, Lisa mapping, absolute
initialized-data placement, native full-game acceptance and exact EXE equality
remain unfinished.

## Validated emission and remaining limits

The retained torque source adds a meaningful cached Y2 read before any other
argument access. VC4.2 emits MOV ECX,[ESP+24] first, matching the original protected-
argument behavior. The665-byte initial candidate fails that case (it first reads
ESP+12) in build/vehicle-setup-children-paired-c.log. The669-byte cached C body
passes it without assembly, artificial padding, an unused local or a new guard.
It remains different from734 bytes. AI stays533 versus547. Thirty-two natural
loop/boolean forms and eight processor-target experiments yield no full match;
none is adopted. Recipes/flags/extents/comparisons remain unchanged.

The paired component corpus has257 cases (79 torque,178 AI),10 faults and all401
original helper instruction starts, plus every real _ftol instruction. It compares
all data/fixture-heap bytes, formatting arguments, cdecl stack/nonvolatile registers
and final x87 control/status/tag state on returns. Real original/source _ftol
executes; AI sprintf is an explicit common environment fixture. Source execution
cannot fall back to original code. Endpoint, preferred-model/rank/name and exact-
rational nearest coefficient oracles supplement the full state comparisons.
The corpus includes all36 normal/alternate parameter sets, wrapped powers and
argument differences, full high y3 bits, zero/decreasing intervals, six x87 control
profiles, output/input protection, all four styles and mixed player kinds, reserved
fallbacks, callback changes to live pointers/style/count, and randomized layouts.
It does not certify unchecked stack overflow beyond the original eight-slot view,
out-of-view initialized-table aliasing, unmasked x87 delivery or exact fault frames.

Native SOURCE execution under Wine additionally passes75 normal torque cases,
307650 output/ABI/control checks and four validated access violations. It links
the actual complete torque/_ftol objects with pinned CL/LINK, Kernel32 and
/NODEFAULTLIB. An explicitly unreferenced numeric _fltused fixture supplies only
the compiler link marker; there is no runtime relocation to it, helper replacement
or change to its canonical production startup ownership. The expected WORD arrays
come from separate authenticated-original emulation; all4096 surrounding WORDs
are compared per normal case. This is source-native validation, not original-native
differential execution or native AI/whole-game execution.

Original-native attempts are retained: Wine maps the readonly original SEC_IMAGE
at7A0000 without relocating its absolute constant operands, and reservation of the
original constant range fails with Windows error487. No original code is patched,
copied into a source function or counted as a native comparison pass. Native
original/AI/whole-game validation remains open. Current receipts are in the
vehicle-setup-children-paired and vehicle-torque-source-native logs under build.

Full workflow/index completion must preserve all640 established matches and all
1068 prior compiled function tuples. The new rows remain different; production
linking still has five unsourced roots, including1D190, whose two callees are now
source-built. No game or executable-equality completion is inferred.
