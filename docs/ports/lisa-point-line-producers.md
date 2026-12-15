# LISA point and line packet producers in C

Five complete C handlers remain in `decomp/src/lisa3d.c`, using the original
zero-argument cdecl dispatch interface and shared storage. The real
`Lisa_RenderVisibleSubmeshes` caller reads a signed opcode byte and calls through
the original 24-entry table. Its remaining-count loop consumes each handler's
polygon advance and terminates the emitted command list.

| RVA | Original dispatch slot | Polygon advance | Emitted packet | Review |
| --- | ---: | ---: | ---: | --- |
| `0x4B5E0` | 1 | 12 bytes | 24 bytes | [Point](../../tracking/behavior/0x4b5e0.json) |
| `0x4DBB0` | 2 | 12 bytes | 20 bytes | [Point with shade pointer](../../tracking/behavior/0x4dbb0.json) |
| `0x4D3A0` | 11 | 16 bytes | 36 bytes | [Line](../../tracking/behavior/0x4d3a0.json) |
| `0x4B690` | 12 | 16 bytes | 40 bytes | [Line with two zero words](../../tracking/behavior/0x4b690.json) |
| `0x4D470` | 13 | 24 bytes | 40 bytes | [Line with three payload words](../../tracking/behavior/0x4d470.json) |

Points emit only when signed vertex depth is greater than 200. Lines test
whether the wrapped signed sum of two vertex depths is greater than 400.
Rejected polygons still advance. Points cache their depth and later multiply
it by three with 32-bit wrap. Lines reread depths while building the packet
and use the wrapped value `z0 + 2*z1`.

Depth selection uses arithmetic shift right by four. A signed object word at
offset 30 of at least 100 subtracts 92, then clamps negative values to zero.
The unbiased branch deliberately has no lower clamp. Both branches clamp
values at or above 6000 to 5999. For example, point depth `0x55555555` and
material zero address bucket `-1`; an overflowing line depth can address
unmapped storage below the buckets. The C preserves these evidenced outcomes.
The [direct comparison](../../tests/lisa_primitives/oracle.py) checks their
state changes or first fault prefixes. Native controls use valid bucket indices.

Packet words not written by the original remain untouched. Slot 1 preserves
packet offset 12; slot 2 stores opcode 2 and the live shade-table pointer.
Line slots preserve offsets 12 and 24. Slot 11 clears offset 32, slot 12 clears
32 and 36, and slot 13 copies three payload words into 28, 32 and 36.
These observations do not assign unproved rendering meanings to payload words.
The shade pointer retains its original loader-owned storage and initialization.

Publication and input order matter when storage aliases. The next command's
packet pointer is stored before the bucket-global read. The command cursor is
published before reading the old bucket head, then the previous-link word and
bucket head are stored. Slot 1 reads the material word before writing its
payload. Slots 11 and 12 reread `z0` before storing the second Y and reread
`z1` after material; slot 13 rereads `z1` between payload operations and `z0`
after material. Local captures and volatile accesses preserve these schedules.

Each [contract](../../tests/lisa_primitives/run_common.py) compares 304 original/C
cases, covering signed boundaries, arbitrary words, overflow, packet/input/global
aliases, index wrap, protected writes and invalid pointers. It checks the whole
supplied PE/RAM image, ordered shared reads/writes, first faults and normal-return
stack, nonvolatile registers, direction flag and FP control/tag words.

For each handler, 210 [native controls](../../tests/lisa_primitives/caller.c) run
the real submesh caller with one to three mixed visible/culled polygons, signed
material boundaries and lower/upper depth cases. The
[expected data generator](../../tests/lisa_primitives/original_controls.py)
executes the authenticated whole original caller. The native checks compare all
176 supplied packet bytes, every bucket, emitted and untouched command words,
polygon/cursor advances, counters and list termination, with pointers normalized
to the native fixture storage. A function-specific X-store mutation fails both
the original/C comparison and native packet checks.

The [native link checker](../../tests/lisa_primitives/native_calls.py) binds each
tested body and all relocations to the native image, verifies the complete real
caller, its signed-opcode indirect call and all 24 original table identities.
The complete production owner is compiled with measured pinned VC4.2 `/TC`.
[Retained original hashes and decoded instructions](../../build/lisa-primitive-next/original-inspection.json)
and [sibling review](../../build/lisa-primitive-next/sibling-review.json) support
the recovery. Two unchanged C siblings have different generated instructions;
their existing contracts are replayed during full qualification.

Private code/stack aliases, incidental flags and volatile-register values,
exception recovery, concurrent mutation and all possible aliases are excluded.
Fault prefixes and negative bucket indices are emulated; native cases return
normally. The shade fixture token is stored without dereferencing it. The real
shade loader, raster consumers, payload interpretation, pixels, timing and
whole-game visual/audio fidelity are outside these contracts. See the separate
[game smoke checkpoints](../game_smoke.md). Live progress is reported by
`python tools/port_status.py`.
