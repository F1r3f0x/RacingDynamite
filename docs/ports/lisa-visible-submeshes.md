# LISA visible submesh traversal

[Lisa_RenderVisibleSubmeshes](../../tracking/behavior/0x4c1f0.json) is a
zero-argument cdecl function in `lisa3d.c`. The authenticated 239-byte retail
entry at VA `0x44c1f0` returns zero. `Lisa_RenderScene` calls it at
`0x446749` when camera pass option 6 is set. It selects polygon handlers
before loading the command buffer and writing its first packet pointer.

The camera supplies a signed visible count. Each visible object has an
eight-byte mesh and projected-vertex binding. The object word at +8 indexes
the texture-sheet table on this path. A mesh's polygon stream starts after
its eight-byte header and its 12-byte vertices. The iterator publishes the
object, mip binding, polygon cursor, projected vertices, and polygon count in
that order. Each opcode is read as a signed byte and indexes the dispatch
table without a bounds check. The selected handler may advance the polygon
cursor and alter the global remaining count. The iterator reloads and
decrements that count with 32-bit wrap. It reloads the camera and its visible
count between bindings, and fetches the object and binding roots again for
each new binding.

The depth count is the signed, wrapped byte difference from command-buffer
base to cursor divided by eight, rounded toward zero. The count goes to the
current camera before the iterator reloads the cursor and writes one zero
DWORD. It leaves the word after that terminator intact. The reload also
preserves the observed behavior when the count destination aliases the
cursor.

The [differential fixture](../../tests/lisa_visible_submeshes/oracle.py)
compares original and VC4.2 `/TC` candidate reads, writes, calls, mapped memory
and cdecl return state. Its 67 cases include changes made by modeled handlers,
signed indices and counts, wrapped offsets, aliasing, and ten first-fault
prefixes. Dividing by four instead of eight changes the final state in 46
of the 67 cases. The
[native fixture](../../tests/lisa_scene/caller.c) enters through
`Menu_DrawCarModel`, which calls the actual linked `Lisa_RenderScene` and
submesh iterator. It exercises real point emission, depth sorting, bucket
drain and raster output over supplied projected vertices. The native
division control changes the camera depth-count check.

Eleven existing emitter reviews were refreshed because their native caller
checks depended on the retail iterator's instruction layout. Their
[shared link check](../../tests/lisa_visible_submeshes/dispatch.py) authenticates
the retail entry and verifies the linked caller body, direct selector edge,
signed-byte indirect call and all 24 initialized polygon-handler slots. Each
review retains its own original comparison, mutation and native outcome.

Signed indices outside the initialized dispatch table use synthetic callable
slots in the emulator. The review covers neither adjacent production table
semantics nor arbitrary corrupt pointers, concurrent changes, private stack
aliases, unobserved polygons, or whole-game image, timing and audio fidelity.
