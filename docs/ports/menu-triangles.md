# How Windows menus select triangles

The [menu item group builder](../../decomp/src/menu.c) sizes item arrays from the menu mesh. For each distinct item it looks for model triangles on the same layer and within the item's coordinate bounds. It visits the catalog once to size a list and again to populate it.

## Where the mesh scans stop

[Menu_CountGroupItems](../../tracking/behavior/0x1e90.json) writes zero to the group's count, one to its current index and zero to its previous index. It resolves the active group separately for each store. When reading the group for the second store it reads the group array before the index. The [controlled lookup test](../../tests/menu_triangles/contract.py) changes the array at that index read. The current index goes to the old group and the previous index to the new group.

All three scans read the polygon count from word one and the vertex count from word zero, even when the signed polygon count is nonpositive. After the two header words and three words per vertex, the records occupy eleven words each. Only the low byte of the first word determines whether to continue. A value below 17 or equal to 20 ends the scan immediately. Values above 20 are eligible, including 255. The tests exercise all 256 byte values with nonzero upper bits.

## Which records go into the list

[Menu_TestTriangleInBounds](../../tracking/behavior/0x2170.json) checks the three coordinate pairs at words 4 through 9 in order. Each vertex has to pass both signed inclusive coordinate bounds and an exact layer comparison. The game reads the layer at word 10 again for each vertex and stops after the first failure.

[Menu_CountMatchingTriangles](../../tracking/behavior/0x20e0.json) adds four **bytes** per matching record to the incoming accumulator, with 32-bit wrap. [Menu_CollectMatchingTriangles](../../tracking/behavior/0x2050.json) writes the addresses of the records in order and returns the next output slot. The caller appends the null pointer. When the output overlaps a later record's tag, a collected address can stop the scan early.

In the [native caller test](../../tests/menu_triangles/caller.c), the builder masks the first vertex's coordinates down to a multiple of 16,384, keeps the high 16 bits of the layer and builds a list for a matching catalog entry. A triangle touching the upper corner is included, a triangle whose third vertex falls outside is rejected, and tag 20 prevents a later triangle from being collected.

## Coverage

The comparisons use the authenticated Windows scans, point test and group builder, including a repeated matching model and a duplicate menu item. They check the return value, ordered mesh and group accesses, child arguments, selected input and output faults, caller stack cleanup and preserved registers. Direct controls alter the group count, byte increment, stored address and vertex limit. The native caller checks real allocations and the terminated pointer list with each control.

The differential uses deterministic CRT allocation and models the x86 calling convention. Controlled changes during reads test ordering. They do not establish that ordinary menu assets trigger these changes. Coverage excludes arbitrary pointer corruption, changing stack arguments during a call, exception resumption and exhaustive menu navigation. See the original [group count](../ghidra/windows_menu_group_count_matching.md), [triangle selection](../ghidra/windows_menu_triangle_selection_matching.md) and [bounds](../ghidra/windows_menu_point_bounds_matching.md) notes for the historical instruction evidence.
