# Windows periodic vehicle particle leaf

## Scope and original evidence

Race owns `Race_SpawnPeriodicExhaustParticles`, RVA44450,1073 contiguous original bytes at
VA00444450..00444881. The complete no-stack-argument body ends in ordinary RET,
preserving EBX/EDI/EBP; ESI is untouched. Ghidra's inferred fastcall argument is
not consumed by the original body. The only two direct callers are VA004178DE
and0044210C. Existing inventory names are retained; historical source filename
and translation-unit boundary remain unknown.

Authenticated Windows SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/vehicle-impact-particles-ghidra.json` contains identity-first metadata,
complete220-instruction disassembly, decompilation and full two-caller xrefs.
`build/periodic-particle-raw-ghidra.json` authenticates numeric/UV/pointer data
and both caller windows. The auxiliary sprite-consumer inspection is retained
in `build/impact-particle-consumer-ghidra.json`. All returned bytes and actual
caller instruction boundaries are checked against the PE, not accepted solely
from names or old behavioral annotations. Global xref pages are inspection aids,
not a claim of complete global-user coverage.

## Recovered behavior and C/hardware boundary

The leaf loads canonical elapsed time5285D8 then period3.0 into x87, calls private
`_CIfmod`6991A and `_ftol`6950C, and continues only when the low integer word is
zero. Ordinary C `fmod` under pinned VC4.2/O2 emits those same intrinsic calls
and operand order; no explicit intrinsic pragma or normal-library substitute is
needed. An earlier explicit-assembly phase gate was1227 bytes; ordinary C was
1220 with an unused private header, and the retained clean source is1222 bytes.
The header is removed rather than retained merely to perturb register selection.
Neither experimental size is promoted to an original match.

It makes two independent probability attempts. Each consumes a normalized RNG
sample, multiplies by160, then reloads active index5285C0 and camera pointer563D54
with1D0-byte records. Camera+98 is multiplied by3.6 and compared with the sample.
The native FCOMPP/TEST C0 accepts unordered as well as less-than; a captured
status word retains that behavior. Only then is the current484C-byte racer
selected and its+5A8 flag tested for equality with1. No NaN filter is added.

A successful attempt writes type1 and signed1024-scaled X/Y/Z. It consumes two
more RNG samples for X/Z velocity, combining `(sample*1024 - 512)` with the cached
X velocity or freshly selected Z velocity times921.6. The extended operation
order and private `_ftol` calls use documented hardware blocks. C double spills
or reordered threshold/noise operations would change the original x87 behavior.
C retains phase control, active-state selection, ordinary position/angle casts,
field stores and publication. No byte-emission directive, instruction array,
source-unit split or original-code fallback is introduced.

Other words retain native values: vertical velocity1024, damping1024, zero,
variant5, animation step61, size102400, frame pointer498118, initial frame4096,
growth4096, signed words-25/-50 and opposite22/-22. Racer+108,+F8,+110 are
multiplied by572.957795130822 and converted. Age is zero and lifetime50. Words23/24
are deliberately left untouched and copied by the actual25-DWORD publisher.
Active index and backing pointers are reloaded at their original points; no
model, index, pool or phase guard is added.

## Nine evidenced correspondences and semantic data

Seven readonly binary64 cells are initialized numerically,56 bytes:
47ABB0=3.0,47ABB8=160.0,47ABC0=3.6,47ABC8=1024.0,47ABD0=512.0,
47ABD8=921.6 and47ABE0=572.957795130822. The ninth correspondence is the existing
canonical camera-state pointer563D54, already defined in race.c; no second backing
is allocated. Source ownership and native pointer loads authenticate that alias.

The remaining correspondence is a mutable144-byte UV view at498118: eight64-pixel
rectangles on a4x2 grid followed by the duplicate last rectangle. Its asserted
nine-row view is expressed with integer coordinates and checked byte-for-byte
against the original. This does not infer historical C object boundaries. The
original transparent-sprite consumer indexes this pointer in16-byte records;
this producer's4096 initial frame,61 step and50 lifetime select records4..6
before removal. The whole reconstructed view, mutability and actual operands
are checked; neighboring tables and all original assets remain untouched.

## Fresh execution and strict matching limits

`build/periodic-particle-focus.json` builds13 complete production units and
installs29 actual functions for the test closure. The finite elapsed-time corpus
reaches12 entries, including real private intrinsic dispatch, remainder kernel,
zero return, CPU-adjusted remainder paths, RNG, generator, conversion and particle
publisher. No successful service model or substitute callee is used. Logging or
an OS exception boundary fails the probe. Original executable sections are zeroed
in the source engine and execution in the original address range is rejected.

`periodic-particle-paired.json` beside the fresh manifest records148 paired cases,
six protected-memory faults and125 independent-oracle cases. Coverage includes
phase boundaries and negative times, zero/random equality including signed zero,
chance thresholds, camera NaN unordered acceptance, live flags and active indices,
precision/rounding settings, both CPU feature paths, pool selection/rejection,
and active/camera/racer mutations at the actual RNG call. Ordered game-memory
and callee events, publication snapshots, final fixture bytes and normal cdecl/
saved-register behavior agree. Independent rational/LCG oracles check exact
particle contents, RNG seed consumption, signs, truncation and untouched words.

All tested x87 control/status/tag/data agree. Full general processor state differs
in148 cases; matching faulting IP/stack layout, unmasked exceptions and arbitrary
nonfinite elapsed-time policy are not certified by this corpus. The complete
source body is1222 versus1073 bytes and remains different. Existing six differing
CRT support bodies and the publisher remain different; no function or comparison
is weakened to claim this closure matched. These are useful execution checks,
not native complete-game acceptance or exact executable equality.

The full/index gates must preserve all492 established matches, all52 prior race
bodies and all prior runtime data. Production linking can supply this real missing
definition; the larger skid/integration routines remain explicit unfinished work
in [the driver research record](windows_vehicle_effects_particle_driver.md).
Rejected independent memory/file experiments are recorded in
[their compiler report](windows_pool_release_matching.md), with both sources and
all CPU settings restored. Original image layout and final release requirements
remain incomplete.
