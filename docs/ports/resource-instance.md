# Windows per-instance resource drawing

The resource scene passes a 96-byte instance record, a 44-byte camera
descriptor and a 32-bit draw argument by value. The draw entry negates
the camera phases with unsigned wraparound, rotates the instance's
position relative to the camera and rounds the three translations to
binary32. It builds the combined instance/camera rotation and copies both
primitive descriptors. For a kind-one mesh it captures the shared draw
cursor before projection and gives the queue the same address even after
projection advances the cursor. It reloads the descriptor parameters before
queuing and releases the mesh descriptor before the camera descriptor.

The [differential comparison](../../tests/resource_instance/instance.py)
runs the authenticated rotation routines with identical sine-table inputs.
It compares matrix and translation values at the calls, dispatch and
release order, cursor changes and the x86 cdecl return under masked x87 modes.
Descriptor copying, projection and queue submission are controlled at
their boundaries in this comparison.
[Original argument layout](../ghidra/windows_draw_resource_instance.md) ·
[Reviewed behavior record](../../tracking/behavior/0x5e880.json)

The [native fixture](../../tests/resource_instance/caller.c) inserts one mesh
into the table reached by the existing queue-reset alias. The real scene caller
reaches the instance, projects one vertex using its real descriptor and projection
helpers, and takes the expected fault at a subsequent deliberately invalid slot.
It checks the projected values and cursor advance before exiting. The mesh has
no faces, so the fixture does not verify packet emission or display output.

## Vertex projection

The vertex loop loads the camera projection fields and vertex-storage address
before checking the signed count. It applies ordered matrix products and
translation, then scales before dividing each screen coordinate by the
unchecked depth. It uses the pinned CRT conversion for all three outputs
and adds the two screen centers with DWORD wrap. Every coordinate reloads and
advances the shared draw cursor. The unused output argument never receives a
write.

The [projection comparison](../../tests/resource_instance/projection.py)
checks ordered vertex and matrix reads, the conversion results, fault addresses
and partial writes, including when output aliases the matrix, vertex storage or
draw cursor. Its conversion helper is checked against the locked VC4.2 library.
The native fixture exercises projection through the real instance caller. The
terminal invalid slot is supplied by the fixture after a single valid instance.
Unmasked x87 traps, private frame aliases and full scene rendering remain
outside this review.
[Reviewed behavior record](../../tracking/behavior/0x5eea0.json)

The [triangle submission fixture](resource-triangle-queue.md) extends the supplied scenario to three projected points and one queued face.
