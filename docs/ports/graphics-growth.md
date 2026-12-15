# Windows graphics table growth

## Pointer records

`Gfx_GrowPointerTable` (RVA `0x5F560`) allocates room for 1,000 more pointers using 32-bit arithmetic. It saves the old base and publishes the new one immediately. During forward copying and clearing it repeatedly reads the live capacity and destination. After updating capacity it frees the saved base. If allocation fails, the null pointer is still published and subsequent accesses can fault. [Original storage and instructions](../ghidra/windows_gfx_pointer_growth_matching.md) · [C implementation](../../decomp/src/graphics_resources.c)

On exhaustion, `Gfx_AllocTrackedBytes` calls the grower and allocates the requested block without inserting the block into the table. A three-slot fixture reaches capacity 1,003 with cursor 3 and all new entries empty. This verifies the caller's growth path. Whether the game reaches that allocator remains open. [Differential and fault cases](../../tests/table_growth/contract.py) · [Native heap caller](../../tests/table_growth/caller.c) · [Review](../../tracking/behavior/0x5f560.json)

## Name pairs

See [removal and expiry](named-resources.md) for the collision and shrinking behavior after deletion.

`Gfx_InsertNamePair` (RVA `0x63950`) probes under a captured mask until it finds a zero resource ID. It can insert the same key twice. It writes the key, reloads the storage pointer and writes the ID. Even a zero ID increments the count. Growth begins when the doubled count exceeds capacity using a signed 32-bit comparison. [Insertion review](../../tracking/behavior/0x63950.json)

`Gfx_GrowNamePairs` (RVA `0x639A0`) publishes the new storage before clearing it. It doubles the live capacity, updates the mask and inserts each occupied old pair in slot order. The count carries over. Each reinsertion increments it again and can trigger another growth before the first table is released. [Growth review](../../tracking/behavior/0x639a0.json)

In the [native fixture](../../tests/name_rehash/caller.c), keys 7 and 3 occupy two of four slots. Adding key 11 grows the table to eight slots. Reinserting the second occupied entry raises the count to five and triggers another growth. The final table holds three keys in 16 slots with a count of eight. The intermediate table is freed before the original table. Resetting the count changes this result.

[Recursive call comparisons](../../tests/name_rehash/contract.py) replace one function at a time, including callbacks from the other original function. The tests compare ordered reads, writes, heap requests, release order and final state. The differential uses a model of malloc and free. Native runs use the CRT heap. The tests cover selected faults and changes to table fields. They exclude nonterminating probes, arbitrary concurrency, exception resumption and whole-game resource registration. [Original registration notes](../ghidra/windows_named_resource_registration.md) · [Lookup behavior](resource-lookup.md)

The [reviewed tracked allocator](resource-scene.md) compares the previously unreviewed insertion and cursor publication paths, with a native CRT allocation fixture.
