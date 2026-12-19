# Windows lightning particle30300

The race module owns the complete1192-byte original extent VA00430300..004307A7.
The sole direct caller is gateway34190 at4341E0 (type6). Identity-first read-only
Ghidra evidence is build/palette-particle-ghidra.json and
build/palette-particle-data-ghidra.json; target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Source reuses canonical100-byte particle/scratch,32-byte descriptors, scenery
pool, weather viewport-count54F98C, reset-word5285D0 and track palette54F900.
The complete count-directed mesh at493CF0 is652 bytes: two counts17/22,
17 signed XYZ vertices, twenty primitive15 triangles with payload251, then
 two primitive20 shadow triangles with payload0. Both native handlers4B770
and4CF00 advance the polygon cursor20 bytes. The scene dispatcher indexes
these handlers through49C8E0, and starts polygons at8+vertex_count*12.
The semantic aggregate binds exactly the consumed mesh; no claim about the
following allocation boundary. Existing FX code also references this address;
its historical numeric reference is outside this batch.

Eight distinct readonly doubles at47A210..47A24F are4,1024,3,-5,15,1,50,3599.
The34-byte NUL-terminated diagnostic499444 retains native LIGHTENING spelling.
The existing palette fade output is the768-byte canonical array4CD8A8; its
native store operands establish the recovered address correspondence.

The handler snapshots input Y,Z,X,age(+14),lifetime(+18) before calls. Age0
replaces the mesh with options301,0,100,0, then emits eight type2 particles
and four type1 particles through the actual shared publisher34380, ignoring
failure. Type2 leaves scratch+38 onward stale; type1 leaves+5C/+60 stale.
The three type2 velocity draws and size draw preserve native live x87 arithmetic
and actual _ftol calls. Native X/Z spread is RNG*4-4, intentionally asymmetric.
Type1 uses RNG*3+1, frame step153, lifetime50 and canonical frames498118.
After all twelve publications, reset-word5285D0 becomes1.

Every frame publishes cached position/1024, two actual RNG/FTOL orientation
values (ranges50 and3599), zero roll and invokes real mover/grid updater.
Only viewport-count==1 runs the six age-specific palette effects: ages0/2
white factor.4, age1 white factor.8, age3 white factor0, ages4/5 RGB34,34,49
factor.5. Palette source is the current track pointer+8 and real fade output
feeds the installed graphics dispatch. Count is tested once; age remains cached.
Increment cached age with32-bit wrap; if signed age>=cached lifetime, hide,
clear type, clear reset word. Finally publish age at+14. No motion integration.

Scoped assembly preserves the original live x87 RNG return and arithmetic
without intermediate rounding. The palette-call exception builds its seven
argument words directly: the low/high pairs are the IEEE754 double values
.4, .8, zero and .5 observed in the native pushes. Ordinary VC4.2 C argument
passing introduced FLD/FSTP temporaries and .4/.8 literal cells; direct slots
preserve native x87 stack usage and require no guessed data correspondence. Complete COMDAT comparison remains strict;
behavioral evidence does not establish byte or executable equality.

## Palette dependency and validation

The actual-callee test exposed a factor-lifetime difference in the existing
45F20 source. Its174-byte old code used FMUL from the stack parameter per channel;
the278-byte original loads factor once at445F40, retains it across every FTOL
and masked skip, then pops it at446027. The old source left different physical
x87 register contents and lacked the native extra occupied stack slot. The
revised source reuses its existing locals and keeps the byte copy and three channel operations,
with a scoped live-factor exception and explicit low32-bit target subtraction.
It emits224 bytes and remains different. No assembly controls integer
register allocation, instruction padding or comparison direction.
Identity-first fresh evidence is build/palette-particle-fade-ghidra.json.

`/tmp/probe-palette-particle.py` tests491 paired cases using eleven actual source
functions across seven complete units: handler, mesh replacement, mover, grid,
hide, FTOL, publisher, unit/CRT RNG, palette fade and graphics dispatch. The
source engine erases original executable sections and authenticates semantic
compiled data. The installed palette callback is an explicit simulated-return
boundary recording its pointer and768 output bytes; logger entry stops without
simulated return. This does not exercise a real graphics backend or certify
native game acceptance.

The suite includes396 independent integer/palette oracles,32 fault cases,
three logger prefixes,76 cases entering the actual publisher and219 palette
callback cases. It covers all flash ages/viewports, cached callback inputs,
descriptor-base reloads, scratch aliasing, full/distant pool rejection, signed
wrap, control words and near-full x87 stacks. Ninety-four direct palette cases
were extended with overlap, invalid masks and depth6/7, including all/alternate
masks, INT_MIN/MAX targets, negative/zero/NaN/infinite/large factors. Ordered
observed writes, callees/arguments, faults, final data and full physical x87
state agree;461 full GPR/flags snapshots differ. These are component results,
not byte matches or whole-executable equality.

Pinned VC4.2 emits1170 bytes for the1192-byte handler and224 for the278-byte
palette routine. An intermediate version added two locals and perturbed VC4.2 register allocation
in unrelated functions; reusing the existing locals restores every other prior
race body byte for byte. The preservation audit protects all495 established matches,
69 other race bodies and98 other runtime units, previous headers/data and all
750 new semantic initialized bytes (652 mutable mesh,98 readonly constants/error).
No existing assertion, complete extent or strict comparison is weakened.

## Windows C review at RVA 0x30300

The [C handler](../../decomp/src/race.c) still calls the palette service at
age 3 with factor zero. A failed grid update logs the error and continues
through the flash and expiry checks. Expiry hides the descriptor before
clearing type and reset state, then stores the incremented age even when
the particle is inactive.

The [review](../../tracking/behavior/0x30300.json) covers 414 comparisons.
The [replay](../../tests/lightning/run.py) checks ordered writes, all twelve
publication snapshots on creation, retail RNG and CRT truncation, service
arguments, scratch aliasing and signed age wrap. Changing the expiry test
from `>=` to `>` fails 171 cases and the [native dispatcher](../../tests/lightning/caller.c)
on its second tick. The native test uses two viewports and a real grid.
The replay models publication, rendering, palette and logging calls.
It does not verify displayed colors, gameplay or saturated x87 stacks.
The earlier instruction counts and probe results above describe the
historical implementation.
