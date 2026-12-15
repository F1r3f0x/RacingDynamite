# Windows texture spans

The six public span adapters now call six complete C kernels using cdecl
arguments. The authenticated executable has one direct call to each register
kernel, from its matching public adapter, and no relocated entry-address
pointer. The original adapter interfaces remain the game callers' boundary.
[Call and pointer checks](../../tests/raster_spans/oracle.py)

Setup negates the gradients with DWORD wrap, retains the upper bytes of the
byte-step word and publishes the texture and packed coordinate steps. The
composite workspace additionally publishes its lookup pointer first.

Ordinary spans sample the left texture byte before testing the count.
Both pixel loops walk right to left and carry the packed-coordinate addition
into the texture U byte. The composite ordinary path reads destination before
texture, while the clipped path reads texture first. Lookup and texture
addresses replace the low 16 bits of their base words. Count zero on an
ordinary span still writes its left endpoint. The workspace A loops publish
groups of four pixels with one DWORD store, followed by byte writes and the
ordinary left endpoint.
[Original composite spans](../ghidra/windows_texture_spans.md) ·
[Original workspace A spans](../ghidra/windows_workspace_a_spans.md)

The differential tests run the authenticated register kernels and the complete
C kernels with equivalent arguments, and compare the adapter forwarding
separately. They compare ordered shared reads and writes, all supplied
buffers, partial faults, wrapped counts and aliases between texture,
destination, lookup, edge records and shared state. A native fixture calls
each public adapter and compares the resulting buffer with independent byte
address arithmetic. Each contract has a function-scoped failing mutation.
[Native fixture](../../tests/raster_spans/caller.c) ·
[Replay](../../tests/raster_spans/replay.py)

Private register values and flags inside the retired register interface,
arbitrary private stack aliases and completed triangle rendering remain
outside this review. The four remaining triangle parents continue to use the
original public adapters. Full-game fidelity depends on the larger renderer
and game paths.
