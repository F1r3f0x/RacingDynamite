# Windows sprite copies and named resources

## Sprite descriptors

`Gfx_CopySpriteDescriptor` (RVA `0x612E0`) uses a live record only for a positive signed ID below capacity with a non-null table entry. It copies 16 words in ascending order. With a destination one word above the source, the first word propagates through the copy. The live path then clears words 6 and 7 in order and returns zero. The fallback copies the default descriptor including both words and returns the supplied ID, even for negative or missing IDs. The native dispatch wrapper returns 1 after either path.

[Original caller and descriptor layout](../ghidra/windows_sprite_descriptors.md) · [Native copy and handle initialization](../../tests/resource_lookup/sprite.c) · [Verdict](../../tracking/behavior/0x612e0.json)

## Name lookup

`Gfx_FindNamePair` (RVA `0x637E0`) starts at the masked key and scans up to a cached signed capacity. It then reloads storage and scans from zero without another capacity check. A full table with no matching key can read beyond the declared capacity. A matching key with zero ID still publishes the index. A different key with zero ID ends the search without changing the output.

On a hit, the function stores the index before reloading storage and reading the ID. When the output aliases the ID word, the returned value is the just-written index. When it aliases the storage pointer, the next read can fault. The name wrapper hashes signed bytes and returns the raw ID. The native fixture uses a high-bit byte whose hash starts the scan in the final slot.

[Original pair control and callers](../ghidra/windows_named_resource_lookup.md) · [Native lookup](../../tests/resource_lookup/pair.c) · [Verdict](../../tracking/behavior/0x637e0.json)

## Coverage

[Direct and caller comparisons](../../tests/resource_lookup/contract.py) check the production C against the authenticated Windows original, including ordered memory effects, results, cdecl state, overlaps and selected faults. Reversing the two ownership stores preserves the final descriptor but fails the order check. Reading the ID early fails the alias tests. The fixtures assume forward copying with a clear direction flag. They exclude arbitrary corrupt tables, fault-time scratch registers, exception resumption, actual resource loading and rendered output. [Production owner](../../decomp/src/graphics_resources.c)
