# Windows memory pools

## Zero-filled allocations

[Mem_Calloc](../../tracking/behavior/0x5afb0.json) takes a pool number and a byte count. It asks [Mem_Alloc](../../decomp/src/mem.c) for that exact size, including zero. A null result is returned immediately. For a successful request, the function clears four bytes at a time and then clears any remaining bytes individually. The [comparison](../../tests/memory_pools/contract.py) checks store sizes, addresses, values and order. It includes unaligned destinations and faults partway through a clear.

The [native track caller](../../tests/memory_pools/calloc.c) builds two 12-byte segment records. It checks which pool owns the allocation, the registered byte count, the unpacked fields and the modified placement words. Changing the allocation to use pool zero fails the test. The emulator also changes the placement count during allocation so that the caller leaves the second zero-filled record untouched.

The [original assembly analysis](../ghidra/windows_memory_file_matching.md) records a flag save around the zeroing instructions. The reviewed C assumes the usual clear direction flag at Windows C call boundaries. In the inspected direct calls the game sets arithmetic flags again before consuming them. The comparison checks the returned pointer, stack, direction flag and preserved registers. It excludes arithmetic flags and entry with the direction flag set.

## Pool destruction

[Mem_DestroyPool](../../tracking/behavior/0x5b080.json) walks up to 64 pages per pool, 64 blocks per page and 16 allocation records per block. Missing pages and blocks are skipped. Only a nonzero size triggers a payload release. This matters because a [freed record](../../decomp/include/mem.h) can retain a stale pointer. A nonzero size with a null pointer still results in a call to the runtime.

Records are visited in order. The game releases each block after its payloads and each page after its blocks. It frees the pool, clears the root slot last and returns one. There is no guard against an empty root slot. The [native menu test](../../tests/memory_pools/destroy.c) checks that destroying a two-block menu pool leaves the default pool in place and makes the menu slot available for reuse. Clearing the wrong slot fails the test.

The differential tests use controlled allocation and release services. They observe cached parent pointers, changes to later records, boundary indices and a fault after earlier releases. The native cases use the linked heap. Neither set proves general heap behavior, safe recovery from damaged pools, concurrent operation or memory exhaustion handling in a full race.
