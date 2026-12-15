# Windows resource scene, draw queue and color conversion

`Gfx_DrawResourceScene` publishes the bake palette and cube when
initialization is requested. It captures the camera's parameter pointer
before baking, clears the initialization flag, and sends the resulting
width and height to the 8-bit renderer. It traverses secondary resources
from index one, reloading the table and its signed capacity. Occupied
slots pass the 96-byte object and 44-byte camera records by value. The
authentic queue reset writes through shared storage and can replace
the secondary table root and capacity. In the reproduced case, the
first populated slot resolves to address one and faults on a four-byte
read before queue flush. The fixture deliberately seeds that slot.
[Scene cases and native caller](../../tracking/behavior/0x5e760.json)

`Gfx_FlushResourceDrawQueue` walks buckets from 1023 down to zero.
A link whose next word is zero is the sentinel, so its packet is
skipped. Each real link publishes four words and reloads the source
index before each one. An output store can affect later source
reads. The routine appends a zero even for an empty queue and
dispatches only after copying a packet. The command header points to
a private coordinate area with an initialized first word. The
native fixture uses a supplied queue and captures the dispatched
stream. [Queue cases](../../tracking/behavior/0x5f3e0.json)

`Gfx_AllocTrackedBytes` rejects size zero. At a full cursor it
grows the table and allocates an untracked block. At a vacant slot
it can move the earlier cursor, calls the heap, publishes the raw
pointer and advances the insertion cursor across occupied slots.
It reads back the original slot from the table base sampled just
before cursor publication. [Tracked allocation cases](../../tracking/behavior/0x5f4c0.json)

`Gfx_ConvertRgb24To565` reads RGB bytes in order and writes a
little-endian 16-bit pixel. Both row pitches are byte counts and
can be signed. A positive height with a nonpositive width still
advances the live destination argument slot. The forward pixel order
preserves the observed overlap behavior and partial writes.
[Pixel conversion cases](../../tracking/behavior/0x63c60.json)

The differential fixture compares original and candidate calls,
shared reads and writes, and selected first faults. It uses controlled
graphics callbacks and also executes the authentic queue reset in the
overlapping-table case. The native allocation uses the CRT heap.
The native scene fixture reaches the tested fault after renderer
configuration. The queue and pixel fixtures exercise the output
through native calls. No incoming direct stock call was located for
the scene coordinator, tracked allocator or converter. These
tests cover the supplied data and fault prefix. Display output,
other resource configurations and recovery after a fault remain open.

[Comparisons](../../tests/resource_scene/leaves.py) ·
[Scene comparison](../../tests/resource_scene/scene.py) ·
[Native caller](../../tests/resource_scene/caller.c)

A [separate native scene fixture](resource-instance.md) stages one valid instance under the reset alias and checks projected output before the later fault.
