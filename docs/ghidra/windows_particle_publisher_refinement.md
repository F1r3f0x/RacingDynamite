# Particle publisher stack and control-flow refinement

Owner: existing complete production `race` translation unit, RVA34380,
`Race_PublishSceneryParticle`. Original IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline a7b288a has988 reconstructed functions,492 relocation-aware matches,
495 differences and one blocker. This refines one existing differing function;
it adds no reconstructed function, address correspondence or match. The complete
unit also changes scheduling in the unchanged periodic caller at RVA44450.

| RVA | Original bytes | Previous source bytes | Refined source bytes | Result |
| --- | ---: | ---: | ---: | --- |
| 34380 | 497 | 568 | 493 | different |
| 44450 | 1073 | 1222 | 1220 | different (unchanged source body) |

## Authenticated instructions and callers

`build/particle-publisher-refinement-ghidra.json` contains five successful
identity-first requests: image identity, function metadata, complete decompilation,
all166 instructions/497 bytes and65 incoming references. The original body uses
a four-byte local frame, shared distant-coordinate timer gates, CDQ/XOR/SUB
absolute-distance operations, and a replacement pass whose index finishes at200.
The local work word is at entry ESP minus4; the previous source's eight-byte
frame put it at entry ESP minus8. Saved registers are outside that work word.

The original publisher's65 direct transfers and caller instruction boundaries
were authenticated in the original
[producer evidence](windows_tire_smoke_producer.md). The caller-window bytes in
`build/particle-publication-caller-windows-ghidra.json` remain historical binary
evidence, not a current source execution receipt. Fresh caller executions below
use current complete production objects.

## Retained source change and native bugs

Share the two distant-coordinate paths at each timer gate and reuse the free-slot
index for the replacement scan. The pinned compiler's existing intrinsic `abs`
emits CDQ/XOR/SUB, preserving the native wrapped INT_MIN result. This statement
is specific to the pinned compiler and inspected generated body; it makes no
portable C overflow claim. No CPU override, assembly, filler or copied original
instructions are introduced.

Keep the volatile, potentially uninitialized work word. With a full pool whose
priorities never fall below100 and an incoming priority above100, the native
candidate remains that word. Seven nonuniform-stack cases distinguish the two
slots, including negative candidates accepted by the signed less-than200 test.
Destination arithmetic still wraps at32 bits. Do not initialize the candidate,
add type bounds or replace the forward25-DWORD copy with an overlap-safe copy.
The first view retains its override==1 timer bypass; the second view does not.
NaN timer rejection, truncating position division, low32-bit conversion results,
strict minimum and incoming-priority comparisons, earliest slot selection and
untouched record tail remain intact.

## Fresh comparisons and execution scope

Focused comparison is from
`build/matching/690a3a0f06d64f319d88828e8c6e7790/build.json`:
complete race and conversion units, publisher493/497 different and `_ftol`39-byte
relocation match. `publisher-refinement-paired.json` beside that manifest binds
actual object hashes and compares original, refined and baseline publishers,
using the actual original/compiled `_ftol` bodies rather than a service model.

All176 cases agree between original and refined code in ordered game memory
accesses, callee events, complete fixture data, return value and fault prefix;
normal returns preserve cdecl and saved registers. These include four faults,
155 independent status oracles, split-screen/time/NaN boundaries, rounding modes,
INT_MIN, priority ties, full pools, aliasing and read-only/unmapped fixtures.
Seven baseline normal executions expose the wrong stack-word behavior; one
additional baseline fault has different partial processor state and is reported
separately. Full general processor state differs in155 current cases; full x87
state differs in none. This is limited behavioral evidence, not byte equality
or fault-register identity certification.

Fresh vehicle dirt/landing closure (`build/vehicle-particle-focus.path`,
`vehicle-particle-paired.json` in that build directory) passes239 cases including
10 faults and221 independent oracles using six actual functions from four
complete units. Ordered game accesses, callee events, publication data and cdecl
agree;230 full general-state and54 full x87-state differences remain unfinished.

Fresh periodic producer closure (`build/periodic-particle-focus.path`,
`periodic-particle-paired.json` in that directory) passes148 cases including six
faults and125 independent oracles. It installs29 actual functions from13 complete
units and reaches12 entries, including the CRT remainder adjustment. Ordered
game accesses/calls, fixture data and normal cdecl agree. All148 full general
states differ, with no full x87-state differences. Source execution cannot fall
back to original executable sections and uses no successful service models.

## Rejected experiments and remaining differences

The trial reports are `build/publisher-refinement-trials.json`,
`build/publisher-abs-trials.json`, `build/publisher-processor-trials.json` and
`build/publisher-scan-trials.json`. Alternative source scheduling produced
485 through521-byte bodies without a match. Changing the complete race unit to
/G5 regressed the established transparency-table match at RVA1B400 and was
rejected; all matching settings remain unchanged. A smaller body alone does not
justify retaining a candidate: this493-byte form also recovers the native frame
and its observable uninitialized-slot behavior.

Remaining instruction differences include global-flag load/compare form,
register allocation, leader/work-word scheduling around `_ftol`, and failure
branch/epilogue placement. Do not pad four bytes or guess source/link placement.
The complete-unit audit identifies one incidental optimizer scheduling change:
the unchanged RVA44450 periodic caller shrinks from1222 to1220 bytes. The compiler
loads the camera-base global before adding the stack-held index instead of loading
the index before adding the global. Its fresh148-case closure above includes this
actual1220-byte body. Both versions remain different. All51 remaining race bodies,
all runtime data and the other98 complete units are unchanged; all492 established
matches must be preserved by the full workflow and actual-index gate.
The Lisa_DrawPerspectiveRows region blocker and14 unresolved production symbols
remain independent limitations. No complete production link, executable layout,
native whole-game acceptance or exact executable equality is established.

The subsequent [native schedule](windows_particle_publisher_schedule.md) recovers
the complete497-byte match and supersedes the historical differing-body state.
