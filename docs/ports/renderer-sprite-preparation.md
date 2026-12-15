# Windows sprite requests and transformed preparation

Submission captures the active request, publishes its position and coefficients,
then copies the selected handle's descriptor. Handle origins remain live reads
after that call. Descriptor word four supplies two byte-sized texture origins
and the upper texture-address word. Width and height produce the far texture
coordinates. The original publication order reads the near U field before
publishing the texture address; the final lookup pointer is read after those
stores. The descriptor copier fills all 16 words, including its default fallback.
[Original submission](../ghidra/windows_sprite_submit.md) ·
[Descriptor copy](../../decomp/src/graphics_resources.c)

Transformed preparation publishes six borrowed parameters before loading the
coefficient pointer. It retains bits 16 through 47 of each signed product,
wraps intermediate word arithmetic and subtracts 16 fixed-point units from the
far texture coordinates. The eight corner translations reread the input's
position fields separately. The first triangle is submitted before assembling
the second packet, which rereads shared corners and parameters after that call.
The existing scratch field names and packet mappings are preserved.
[Original preparation](../ghidra/windows_transformed_sprite.md)

The request and preparation functions are complete C. Their intervening sprite
rasterizer remains open assembly. Its single original caller now passes its
packet through a cdecl parameter; a load after its original register saves
adapts that parameter. Its transformed branch similarly passes the preparation
input as a parameter. All original direct sites and the absence of relocated
entry pointers are checked. The public draw caller still returns one.

The [request comparison](../../tests/sprite_preparation/submit.py) checks descriptor
forwarding, ordered publications, child-visible packets, aliases and first
faults. The [transform comparison](../../tests/sprite_preparation/transform.py)
checks the complete scratch and both packets, wrapped matrices, aliases and
partial faults. A first triangle callback changes shared state to verify the
second packet uses live values. Both contracts run scoped mutations and a
[native fixture](../../tests/sprite_preparation/caller.c) through the real draw
caller. Native checks cover the exact 4-by-3 ordinary pixel buffer, identity
transform corners/parameters and visible writes from real triangle rendering.

Private scratch registers and flags, exception recovery and arbitrary private
stack aliases are excluded. Child arithmetic has its own contracts where
accepted; the native closure uses the actual production bodies. The transformed
pixel check verifies drawing occurs, without asserting exhaustive pixels,
rotation/texture coverage or gameplay fidelity.
