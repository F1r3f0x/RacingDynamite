# Vehicle transition parent

## Ownership and original evidence

Race owns complete RVA42EC0,1119 bytes at VA00442EC0..0044331E. The function
updates energy and camera impulses and calls actual children43320/43640. Its
original source filename is unknown. Existing race.c stays whole; a new opt-in
race_vehicle_transition_parent.h follows all established definitions. Preflights
cover42EC0, the child43640 dependency note and the changed source/metadata/docs.

build/transition-parent-ghidra.json records identity-first inspection of the
separate Ghidra project, authenticated by target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
All299 instructions cover the full1119 bytes with no trimming. Function xrefs
and two64-byte original windows cover direct calls4178C2 and4420F0. An independent
executable-section E8/E9 scan and inventoried instruction-boundary check verify
those callers. Read-only analysis sessions discard unsaved changes.

## Shared state and numeric views

Nine new correspondences retain original operand identity:

| VA | Source meaning | Storage |
| --- | --- | --- |
| 47AAD0 | Energy decay2.5 | readonly double |
| 47AAE0 | Camera speed limit20 | readonly double |
| 47AAE8 | Camera correction scale10000 | readonly double |
| 47AAF0 | Camera correction floor0 | readonly float |
| 47AAF8 | State2 forward force20000 | readonly double |
| 47AB00 | State2 lateral scale0.01 | readonly double |
| 47AB08 | Energy limit100 | readonly double |
| 4923E8 | Twelve signed integer force coefficients | mutable48-byte view |
| 492508 | Twelve binary64 recovery coefficients | mutable96-byte view |

The force values are110,250,125,280,220,210,370,200,190,375,380,145.
The AI path at443117 uses FILD DWORD492414: canonical integer element11, not
the decompiler's floating interpretation or a separate overlapping definition.
The48-byte view ends at the already established model-speed table492418.
Recovery values are0.55,0.4,0.6,0.4,0.45,0.4,0.4,0.5,0.55,0.4,0.4,0.4.
Its start follows the existing twelve camera-divisor records; twelve doubles
end at492568, independently referenced as mesh data by original41D57A. These
are consumed model coefficient views, not inferred whole asset allocations.
All144 mutable and52 named readonly compiled bytes are authenticated. Indexing
remains unchecked and uses unsigned32 address arithmetic. No missing mesh arena,
unused47AAD8 value or native gap bytes are invented. Size assertions remain.

## Native behavior and floating-point lifetime

Flag550==1 calls actual43320, optionally clears the resolved voice frequency,
plays sample0 through the spatial sound boundary, stores its handle through the
cached racer and clears the flag through freshly loaded globals. State0 energy
below100 or unordered takes the original recovery path. Above100, eligible
local/split-screen players play sample2 before energy is clamped by two ordered
DWORD stores through a freshly selected racer. Equal energy stays untouched.

Nonzero state subtracts2.5, then rereads live racer state; ordered nonpositive
energy clears the two energy words, state and counter with original reloads.
The camera correction compares the live extended product against binary32 zero
before using its narrowed float. Negative and unordered corrections become zero.
State1 uses the signed model force or canonical integer AI override. State2
uses the forward scale and native FCOS/FSIN lateral terms. VC4.2 emits those two
instructions directly from C cos/sin. Final state>0 calls actual43640. No new
helpers, guessed expression, NaN sanitization or replacement callee is added.

The small sound-conversion assembly preserves native live X while converted Z
is narrowed, then consumes X through the existing private _ftol ABI. The rest
of the parent is C. A reproducible whole-unit plain-C trial builds to1084 bytes
in build/matching/48d5d49e64324ece95303756fc315e90/build.json. Its game traces
agree in208 cases, but a guarded X read after valid Z conversion leaves a live
x87 value where the original stack is empty. The guard case records differing
status/tag/physical state. The retained conversion has identical full x87 state
at that fault. The smaller C trial is rejected rather than accepted for its
closer extent. No original instruction blobs or manufactured padding are used.

## Complete-unit and component results

Focused build/matching/dcafd21eecd1480d847f9cad654e3663/build.json compiles14
whole production units and compares32 functions:22 relocation matches and ten
differences. Parent1177/1119, child43320/851/790, child43640/3451/3586 and
publisher493/497 remain different. The component receipt binds all14 actual
object hashes; source execution cannot fall back into original instructions.

208 paired cases agree in ordered game memory accesses, real callee events,
all particle publications, fault prefixes and complete fixture data. Seven
cases fault. Normal returns balance cdecl and preserve saved registers.107
cases also independently verify energy, state, counter, forward camera impulse
and spatial-sound arguments using exact rational arithmetic with explicit
extended64-bit-significand and binary32/binary64 rounding.

Coverage includes all12 coefficient indices, AI override, zero/negative/equal/
above-limit/NaN/infinite energy, states0/1/2/3/-1, active players0/1/2, split
eligibility, flag-driven transitions, valid/stale/disabled voices, masked FP
controls, correction values around20, full/last/replacement pools, guarded
coefficients/racer/player/camera/X reads, read-only scratch/pool and sound-boundary
mutations of active index, model and racer base. Spatial sound is one explicit
nine-argument component boundary fixture. Actual resolver, both children,
publication, RNG, conversion and remainder closure execute. This is not native
audio/game acceptance or an unmasked exception proof.161 full general processor
states and six full physical x87 states differ; reconstruction remains unfinished.

## Preservation and remaining work

Readonly data grows5280 to5340 bytes:52 named numeric bytes, four compiler
alignment bytes and one private four-byte zero. The prior240 private numeric
bytes move intact from5040 to5096. Writable data grows3064 to3208 by exactly
the144 new coefficient bytes. Audit all57 prior race instruction bodies and
existing data/COMMON/directives against the previous actual-index build; private
numeric references follow their proven record offsets. Production comparisons
remain strict. All other98 complete units must retain identical runtime material.

Required completion is a fresh99-unit workflow,163 tests, fidelity/DB/export
checks, the material/data/caller/component audit, fresh production linking and
the normal actual-index staged gate. Expected totals are995 reconstructed,
494 relocation matches,500 differences and the unchanged Lisa perspective-region
blocker. This real parent should reduce unresolved production symbols14 to13;
that diagnostic, complete executable layout, native game acceptance and exact
source-built executable equality remain unfinished.
