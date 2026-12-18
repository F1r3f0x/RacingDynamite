# Race sprite and four-point particle updates

The [race dispatcher](../../decomp/src/race.c) scans 200 particles. Its
original calls at 0x4341b3, 0x4341ce and 0x4341f2 pass a particle pointer
and slot by cdecl. Each handler writes into the slot's 800-byte geometry
record and uses a 32-byte object descriptor. The [comparisons](../../tests/race_particles/contract.py)
authenticate the original bodies and dispatcher, including the jump-table
entries. The [earlier native study](../ghidra/windows_particle_integrators_native.md)
describes the assembly versions.

| Type and review | First frame and motion | Age / lifetime offsets |
| --- | --- | --- |
| [1](../../tracking/behavior/0x2e2e0.json) | The initial vertex and orientation come from the packet. Signed division by 1024 follows **32-bit wrap** of each horizontal drag product. | 84 / 88 |
| [4](../../tracking/behavior/0x2e5a0.json) | Vertex and orientation start at zero. Horizontal drag uses x87 multiplication, scaling by 1/1024 and CRT truncation. | 60 / 64 |
| [8](../../tracking/behavior/0x2ea60.json) | Four points at X and Z of ±10 use style 2 only for variant 1. The same x87 drag applies. | 72 / 76 |

At age zero the sprites install a style 7 mesh with radius 20. Each UV
reloads the signed frame and rectangle base. The frame quotient truncates
toward zero and can select a preceding rectangle. Each coordinate shifts
left eight bits with wrap. Width and height divide both size and the
corresponding projection dimension by 32 **before** multiplying.

Type 8 captures size, growth and three angular steps before calling the
renderer. It publishes the old size on all four faces and the current
angles divided by 1024. Even on expiry it writes the grown size after
clearing the particle type.

All three publish the old position before motion. A nonzero grid update
result logs the original diagnostic and integration continues if logging
returns. Once incremented signed age reaches lifetime, the handler hides
the current descriptor before clearing type. The descriptor array can
change between stores or during callbacks.

The reviews compare shared reads, writes, calls, selected first faults,
return ABI and final state. Cases include descriptor redirection, callbacks
that change the packet, signed wrap and twelve masked x87 settings. The
[same native dispatcher fixture](../../tests/race_particles/caller.h)
checks creation, update, expiry and inactive dispatch with real grid objects.
Changing expiry to strict greater-than delays removal by a frame. These
checks cover selected inputs and renderer boundaries. They do not establish
visual fidelity, arbitrary aliasing, unmasked traps or full gameplay.

## Type 5 flying parts

The [dispatcher call at 0x4341d7](../../tests/race_flying_parts/run.py) passes
the packet and slot. At age zero, five random draws shape a triangle with
two opposite windings. Modes 0 and 1 then try to emit a type 1 child on
each tick when the next draw exceeds 0.85. Mode 0 truncates the rise to 1
and uses lifetime 19. Mode 1 scales the rise by 1024 before truncation and
uses lifetime 28. Both leave the last two scratch words intact. Only a
successful mode 1 publication takes a sound draw. Below 2/24 it requests
group 2, sample 8 at X and Z truncated to whole units.

The descriptor gets the old position and advanced angles. A single wrap
correction keeps exactly 3600 tenths of a degree. The grid error path logs
and continues. Horizontal drag multiplies before scaling by 1/1024. In the
first C trial, VC4.2 scaled first and changed the stored X velocity from
0 to 0x10000000 for maximum signed X velocity, minimum signed drag and
x87 control word 0x047f. The separate product preserves the original order.
On expiry the handler hides the object and clears the type before writing
back motion, angles and age.

The [review](../../tracking/behavior/0x2fc80.json) compares ordered memory
accesses and calls with the original RNG, conversions and publisher.
The [native dispatcher](../../tests/race_flying_parts/caller.c) exercises
mesh creation, publication into an earlier slot, grid removal and inactive
dispatch. Delaying expiry by one tick fails both controls. Sound and logging
are checked at the call boundary. These fixtures do not verify playback,
rendered output, unmasked traps or whole-race behavior.

The first scratch replay with this C body before the dynamic volume update
found two extra 32-bit reads at 0x54f984 and 0x54f980 after the timer and
threshold reads in [volume case 0](../../tests/race_doppler/run.py).
Placing the handler after that update preserves its single timer sample.
Recheck this access sequence after changes to the shared translation unit.

## Landing dust

The [vehicle dispatcher](../ghidra/windows_race_effects_dispatch.md) calls
[0x338d0](../../tracking/behavior/0x338d0.json) third. The landing word at
racer +0x278 must equal 1. The first in-range rear surface wins, even if
its byte disables dust. Only tags 1, 3, 4, 11, 13, 14, 21, 23 and 24
enable it in the original table. The gate runs once. Each puff reloads
the player and signed wheel radius, and later puffs reload the racer.

The first pair uses X/Z at +0x68/+0x70 and the second at +0x48/+0x50.
Each pair adds then subtracts the rotated radius. Each type 1 packet uses
four draws and keeps the last two scratch words. A rejected publication
still consumes the draws and leaves the next attempt enabled.

The [paired cases](../../tests/race_landing_dust/run.py) compare shared
accesses, conversions, publication order, RNG and pool state, including
four first faults. Using the first center for puff three fails both the
comparison and the [native dispatcher](../../tests/race_landing_dust/caller.c).
An initial loop spilled the angle and products to binary64. The C paths
now keep the angle extended through X and Y before computing the sine.
With heading 3 × 2⁻⁵⁵, radius 1 and X = 1 + 2⁻⁴⁸, the linked native caller
gets 1023 at 64-bit precision and 1024 at 53 bits. Unicorn gives 1024
for both images at both settings, so those paired cases alone cannot
verify native trigonometric precision. The tests exclude unmasked traps,
fault recovery, rendered appearance and full gameplay.

As with type 5, placing this C body before the volume update introduced
two extra timer reads. Keeping it after the update restored the single
sample. Recheck the [volume replay](../../tests/race_doppler/run.py)
when changing the owner.

## Environmental emitters

The [particle gateway](../ghidra/windows_race_particle_gateway.md) calls
[0x2acb0](../../tracking/behavior/0x2acb0.json) for a positive source count.
Each eligible 12-byte row increments its wrapping timer before drawing a
random fraction R. Emission requires a timer strictly above the threshold.
The comparison reloads the source pointer. Publication resets the timer
through another reload, even if the pool rejects the packet.

| Initial kind | Additional gate | Threshold | Lifetime |
| --- | --- | --- | --- |
| 0, 1 | Setting 563BE0 equals 1 | 3R + 2 | 50 |
| 6, −46 | Both 563BE0 and 553084 equal 1 | 3R + 2 | 50 |
| 3 | Outside mode 2 or POS[index] equals −1 | 4R + 3 | 100 |
| 8 | None | 10R + 10 | 150 |
| 9 | None | 15R + 15 | 150 |

Only a change from 0 or 1 to −46 at the live kind read triggers three
extra draws. X uses the cached descriptor value. Y and Z reload their
descriptor base separately. A later 1 still overrides the variant. An
unrecognized replacement can reuse the preceding variant or the word at
entry ESP−12. Grouping the original variant, slot and Y locals preserves
that word on VC4.2. A separate local initially read ESP−4 instead.

The [comparisons](../../tests/race_environment/run.py) also caught kind 9
X differences for INT_MIN at 24-bit precision with directed rounding.
The C code now stores the coordinate sum before subtracting 75 and scaling.
The [native gateway](../../tests/race_environment/caller.c) checks a mixed
list, five packets and the subsequent CRT draw. Changing the kind 8 word
at +0x2c from 53 to 52 fails both controls. Scripted pointer changes and
first faults are emulator tests. The review excludes portable uninitialized
behavior, empty x87 register contents, concurrency and rendered appearance.

## Type 3 racer relocation

The [type 3 handler](../../tracking/behavior/0x2ed60.json) takes the racer
index, age and lifetime from the three velocity fields. At age zero it saves
the racer's position and yaw, hides objects, publishes a flare and 15 pieces
of debris, and requests sound. It resolves voices on the affected racer but
clears the flags on the **active** racer, even for a stale handle. With
exactly 20 ticks left and drag equal to one it publishes ten type 11 records
and requests a second sound.

Motion starts when age exceeds lifetime minus 40. Reverse section 10000
falls back to a forward lookup using the signed node. A −2 section advances
the reverse cursor and selects the corresponding forward entry. Placement
Z overlaps the next 20-byte row. Faces below opcode 40 contribute three
vertices each, including repeats. No contributing faces cause integer
division by zero. X and Z use separate easing lookups. Y moves linearly toward
the mean height plus 250 and yaw takes the closer of two angles one turn
apart. On expiry a nearby eligible racer can defer restoration by one tick.
All three coordinate differences must be below 120 in magnitude, with
unordered comparisons also passing. A difference of exactly 120 fails.

The [comparison](../../tests/race_moving/run.py) checks ordered accesses,
packets, sound arguments, first faults and saved state against Windows.
The [native gateway](../../tests/race_moving/caller.c) exercises deferral
and release in slot 199 and detects a one-unit height change. These checks
cover synthetic geometry and masked x87 arithmetic. Sound playback, actual
track coverage and gameplay remain separate. See the [earlier hybrid
analysis](../ghidra/windows_moving_effect_particle.md) for the data layout.
