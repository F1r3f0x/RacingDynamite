# Windows resource lightmap baking

The baker creates a one-pixel fallback image, collects light IDs, and makes
a second pass over the live secondary table to replace eligible mesh
textures and material IDs. A disabled bake or a camera descriptor of the
wrong kind exits before fallback registration.

The lighting quad uses fractions rounded to binary32 after choosing the
grid step and dimensions. The subsequent vertex UV projection multiplies
the directional dot product by the vertex length before dividing by the
edge length. That order matters under the tested 24-bit x87 precision
mode. The UV clamp leaves exact zero and one intact and substitutes the
observed small inward constants for out-of-range values.
[Original resource bake evidence](../ghidra/windows_resource_scene_lightmap.md)

The [differential comparison](../../tests/resource_manager/bake.py) runs
the authenticated original vector arithmetic, conversion and power code.
It supplies geometry, texture and registration data at controlled child
boundaries and compares the call order, geometry passed to lighting and
sampling, dimensions, UV words and final resource publication. The
[power entry check](../../tests/resource_manager/power.py) verifies the
linked CRT entry and its two dispatch operands.
[Reviewed behavior record](../../tracking/behavior/0x63cd0.json)

The [native scene fixture](../../tests/resource_manager/bake_caller.c)
uses a one-triangle mesh with the real resource, lightmap and palette
helpers. It verifies the fallback pixel, a registered baked image and
replacement mesh and material IDs. The fixture takes a supplied
invalid-slot fault after renderer setup. Pixel fidelity, arbitrary overlapping scratch state and a completed
render of the baked scene remain outside this fixture.
