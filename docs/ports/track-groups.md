# Track placement groups on Windows

[Race_InitTrackModelGroups](../../decomp/src/track_placements.c) clears existing groups even when there are no placements. It passes the mesh for each placement of type 250 to [Menu_AddItemGroup](../../tracking/behavior/0x1a50.json) with a filter of zero. The [native test](../../tests/menu_groups/caller.c) skips a different type, follows an offset of two words into a mesh, registers a group and then clears it through a second track initialization.

## Building lists

The builder replaces the outer array, copies old pointers, registers the new 24-byte group and frees the old array. It sizes three arrays using the [polygon prefix count](menu-triangles.md). They hold one list pointer, two coordinates and a layer per item. Each item uses the first vertex rounded down to a multiple of 16,384 on each axis and the high 16 bits of the layer word.

The game checks each item against **all** earlier items for a matching cell and layer. For a unique item, it scans the model catalog for entries with a mesh and the requested filter. The scan stops at a pointer of −1 or 100,000 entries. The first pass counts four bytes per matching triangle. It allocates that many bytes plus eight and then repeats the duplicate check and catalog scan. A duplicate still gets eight bytes with a null first pointer. The caller writes a null after the last collected pointer.

The [Windows comparisons](../../tests/menu_groups/contract.py) exercise repeated catalog entries, duplicates, negative coordinates, signed bound wrap, changed data between passes, empty groups and partial faults on failed allocations. In `catalog-change` the count pass finds two records and the game requests 16 bytes. Replacing the catalog head with the end marker during that allocation leaves the new list empty. The change is injected to distinguish the two passes.

## Cleanup and retained allocations

[Menu_ClearItemGroups](../../tracking/behavior/0x1850.json) frees non-null triangle lists, then the coordinates, layers and group, followed by the outer array. **It skips the intermediate array of list pointers.** The native test saves that array and releases it after observing the game cleanup. The original also leaves the outer pointer alone when the group count is zero. An empty mesh can allocate a group without incrementing the count, so later cleanup can miss the allocation entirely.

The [production owner](../../decomp/src/menu.c) retains these behaviors, the unchecked allocations and the repeated reads of active group state. The differential compares reads, stores, arguments, free order, caller cleanup, preserved registers and selected fault addresses with modeled CRT services. The native caller uses the real CRT heap. These tests exclude arbitrary corrupt inputs, all asset loading and rendered animation. The [separate race-teardown cleanup](../ghidra/windows_menu_clear_item_groups_alt.md#reviewed-c-cleanup) has its own comparison and native caller. See the historical instruction notes for the [track caller](../ghidra/windows_race_model_groups.md), [group builder](../ghidra/windows_menu_add_item_group.md) and [cleanup](../ghidra/windows_menu_clear_item_groups.md).

## Moving the triangles during a race

The [race scenery update](../../decomp/src/race.c) also uses this menu code during play. With the other scenery systems idle, the timer increases by one per call. The observed track periods for indices zero through six are 6, 20, 2, 4, 12, 9 and 12. The caller invokes [Menu_UpdateItemGroups](../../tracking/behavior/0x1f00.json) once when the timer reaches the period. If the timer reaches three periods in one call, it subtracts all three periods but still moves the groups only once.

For each item, the group update adds the item number to each of the previous and current indices using 32-bit wrap and takes the signed remainder by the item count. The two resulting positions determine the change in layer and coordinates. The game adds the layer change first, moves all three x coordinates and then all three y coordinates. It rereads the triangle address between these writes. After the last item it copies the current index to the previous one and increments the current index, even in an empty group.

The [comparison cases](../../tests/menu_animation/contract.py) check all seven periods just below the threshold, at the threshold and at three periods. They also exercise negative indices, wrap, two items sharing a triangle, changing group slots and selected partial faults. One synthetic list overlaps a triangle's layer word. Its first update changes the pointer used by subsequent stores, eventually causing a fault. This test verifies the reload order and does not establish that real tracks contain this alias.

The [native scenery caller](../../tests/menu_animation/caller.c) checks forward and reverse movement and timer reset on track index zero. Reversing the x delta fails that run. These results cover the selected timer and geometry state. They exclude changing the divisor to zero during a scan, unrelated scenery effects, rendering, and animation timing on a particular machine.
