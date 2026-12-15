# LISA left-edge right-bound clamp

The helper compares edge X1 and the right bound as signed words. X1 at or below
the bound returns without a store. The other path rereads X1 and the bound to
compute an unused distance, reloads the bound once more, and publishes that last
value to X1. The C owner retains those reads and their first-fault schedule.
[Original geometry analysis](../ghidra/windows_lisa_edge_geometry.md)

The sole discovered original direct caller is the continuation branch of the
clipped left-edge builder. It now passes its ESI edge through cdecl. Its following
instructions reload EAX/EDX and do not consume the old ECX distance. The remaining
builder is still assembly and remains open. No incoming relocated entry pointer
was found in the authenticated original.

The [comparison](../../tests/lisa_left_clamp/oracle.py) covers signed/equality
boundaries, random words, null/wrapped/truncated pointers, a read-only edge,
edge/bound aliasing and changes between repeated reads. It checks ordered shared
accesses, complete caller-data/context pages, first faults, normal stack/argument
preservation, nonvolatile registers and direction flag. The original right bound
is zero in initialized storage; the native fixture checks that value.

The [native caller](../../tests/lisa_left_clamp/caller.c) checks the clamp store,
equality and signed-minimum paths directly. It also runs thirteen textured-parent
geometries against full pixel planes renewed by the [original runner](../../tests/lisa_left_clamp/original_pixels.py).
Six original parent executions visit the real builder/clamp continuation, taking
the non-clamping return path. The wider clamp branch is covered directly, rather
than inferred from those triangles. A changed clamp store fails the native direct
check. Constant texture pixels verify the supplied edge/fill geometry; they do not
establish general UV or shading fidelity.

The native image applies the [same packet-loop symbol binding](../../tools/lisa_command_tables.py)
as production, including its checked dispatcher-label offset. This publishes a
COFF symbol without changing compiler sections or relocations. The standard
link check still binds the exact tested body and the real builder call.
[Reviewed contract](../../tracking/behavior/0x24e9da.json)

Private stack/code aliases, incidental EAX/ECX/EDX and scratch flags, exception
recovery, concurrent rendering and exhaustive geometry/assets are excluded.
The native parent cases use the ordinary valid viewport and real workspace/table
initialization. Whole-game coverage is separate from this function contract.
