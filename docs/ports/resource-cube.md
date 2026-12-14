# Windows resource color cube

The resource builder makes a 32 × 32 × 32 lookup table. Red changes slowest and blue changes fastest. Each coordinate takes the values 0, 8, …, 248. The builder stores the low byte of each palette search result and advances by one byte. [Production functions](../../decomp/src/graphics_resources.c) · [Original instructions and shared data](../ghidra/windows_resource_palette_helpers.md)

## Squared differences

`Gfx_InitResourceSquares` (RVA `0x63B70`) publishes the center pointer before writing entries. For each distance from 0 through 299 it stores the square, reloads the pointer, reads the positive entry and mirrors that read value through the reloaded pointer. This writes the center twice. The observed span covers 599 words. Its size does not establish the original allocation bounds.

If the pointer already equals the center, initialization skips every store, even if an entry is corrupt. A controlled change to entry 17 between the store and readback also changes the negative entry. A version that recomputes the square fails this check. [Initializer verdict](../../tracking/behavior/0x63b70.json)

## Palette search

`Gfx_FindNearestResourceColor` (RVA `0x63BC0`) scans 256 RGB triples. It rejects a candidate when the red or red-plus-green distance reaches the best distance. Only a strictly smaller total wins. The first equal match survives. Table addresses and sums wrap at 32 bits, and the partial comparisons are signed. The search never writes through its third argument. The cube builder owns the store.

The threshold starts at `0x7F000000`. If no candidate beats it, the original returns the previous contents of a stack slot 12 bytes below the entry stack pointer. The scan reuses this slot for its palette cursor. Two successive calls at the same stack depth with a table full of threshold values return the seeded word and then the address of the last palette triple. This is an x86 VC4.2 stack-layout dependency. The test seeds two different values and detects a zero fallback. Ordinary squared differences for cube colors admit a winner. [Search verdict](../../tracking/behavior/0x63bc0.json)

## Evidence and limits

[Original and C differential tests](../../tests/resource_cube/contract.py) compare direct memory access order, selected invalid reads, cdecl state and results. Each helper runs in the authenticated cube caller with the other original helper. The initializer run checks ascending grayscale and the search run checks an all-black palette. Each checks the order and values of all 32,768 byte stores. [Native caller](../../tests/resource_cube/caller.c) runs both production helpers together with both palettes and checks that a changed endpoint survives the second call.

The initializer has a void interface. Its caller overwrites EAX before use. These checks exclude incidental temporary registers, direction flags set on entry, asynchronous stack changes, exception resumption, general concurrency, lightmap baking and displayed pixels.
