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
