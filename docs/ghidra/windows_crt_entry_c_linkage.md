# Retained runtime entry C linkage

## Scope and evidence

Only function declarations in crt_float_to_integer.h, crt_fmod_entry.h,
crt_inverse_trig_entry.h and crt_fmod.h receive guarded extern "C" blocks.
Types, assertions, default-library provenance, calling conventions, data and game
function linkage remain unchanged. The transitive scope is 30 complete owners and
294 source functions, enumerated with all affected RVAs in
build/crt-entry-c-linkage-controls/scope.json. These include race 383B0 and 3DEA0;
font, graphics_sprite, input, math3d, menu, platform, race, 21 race dependency
owners, track_spline_load and weather_init. Runtime implementations stay external,
with their authenticated ranges/ABIs in decomp/runtime_providers.json; they grant
no source reconstruction credit.

The pinned VC4.2 MATH.H declares acos, asin, atan, atan2 and fmod inside its C
linkage block (lines35 and184–194). The locked LIBC archive independently exports
those five C symbols, the five _CI entries and _ftol. The actual archive metadata,
member offsets and hashes are retained in vendor-symbols.json. No archive code
is extracted, replaced or compiled. The library SHA-256 is
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Existing authenticated instruction/caller evidence remains in the runtime
provider inventory and the race snapshot/resolution records. No address or
original-language inference is introduced.

## Controlled complete-unit experiments

build/crt-entry-c-linkage-controls records five complete race-owner attempts,
all with unchanged source, pinned flags and production include roots. A fresh
C control using production headers retains all102 raw bodies/references and
frames. Moving four unchanged headers into the experiment's include context
changes ten bodies and frames; initialized/zero storage and publics remain.
The selected copied headers exactly preserve that unchanged copied-header
control. This context effect is explicitly separated from the linkage fix;
production adoption uses canonical header paths and requires all67 owners.

Natural C++ with the old headers fails with five C2732 conflicts against MATH.H.
The guarded headers remove those conflicts; the complete owner still fails
C2202 for Race_ConfigureScreenResolution's naked non-void return analysis.
That routine contains manual returns. This diagnostic does not prove a runtime
fallthrough, justify changing its type or establish the historical game language.

Four data-only C++ ABI contract translation units test both SDK include orders.
Old declarations-first fails with the same five C2732 diagnostics. Old SDK-first
compiles but emits six C++-decorated intrinsic references. Both selected orders
compile and emit exactly11 canonical C DIR32 references with zero runtime code
bytes: _acos, _asin, _atan, _atan2, _fmod, __CIacos, __CIasin, __CIatan,
__CIatan2, __CIfmod and __ftol. Probes take addresses, never call register-only
entries as ordinary C APIs. All header layout assertions remain intact.
controls.py, actual compile logs/objects, owner-report.json, contract-report.json,
conclusion.json and independent audit-exit.json retain successful and negative
results. No production source/frontend/profile, game interface or calibration
case changes.

## Production qualification and limits

build/crt-entry-c-linkage-adoption contains fresh canonical owner, focused and
full preservation results, calibration, tests, audits/exports, production link,
actual-index verification, clean reproduction and normal commit receipts.
Adoption requires unchanged804 physical code/reference bodies,791 frames,
425706 code bytes,1909 public identities, full storage and every established
match/layout assertion. This header fix does not resolve a source byte difference
or add source match credit. Historical game language remains unknown. Literal
original executable equality and the70 differing functions remain unfinished.
