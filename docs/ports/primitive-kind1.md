# Windows kind 1 primitive parameters

[Gfx_CopyPrimitiveKind1Parameters](../../decomp/src/graphics_resources.c) at RVA `0x604D0` writes a null pointer for a null source. Otherwise it publishes the result of a 36-byte allocation and copies nine words forward before duplicating the arrays. Allocations are unchecked. A failed allocation can leave a partially updated output. [Original instructions and fields](../ghidra/windows_primitive_kind1_copy_matching.md) · [Behavioral review](../../tracking/behavior/0x604d0.json)

| Byte offsets in the parameter block | Behavior |
| --- | --- |
| 0 and 4 | Vertex count and optional array. Each vertex occupies three words. The copier requests 12 bytes per vertex, with 32-bit wrap, and only copies a positive signed count. |
| 8 and 24 | Nonzero auxiliary pointers are cleared in the copy. |
| 12 and 16 | Record count and optional packed data. Each record begins with the number of following words. The copier measures the entire array, including one header per record, then copies it word by word. |
| 20 | Pairs of words, one per packed data word excluding headers. The copier duplicates these only when both pointers at offsets 16 and 20 are present. If the packed array is absent the original pair pointer survives the header copy. |
| 28 | Array of IDs. The allocation uses the saved record count. Missing IDs become zero entries. |
| 32 | First [chain slot](parameter-chains.md). A nonempty chain can write beyond the requested 36 bytes. |

## When the record count changes

The copier saves the count for measuring packed data and allocating IDs. For the pairs it reads the count again before requesting memory and before each iteration. In the [comparison cases](../../tests/primitive_kind1/contract.py), two records occupy five words. The original requests 24 bytes for three pairs. Changing the record count to four during allocation leaves only one pair to copy. The ID request is still eight bytes for two IDs. Substituting the saved count in the pair loop fails this comparison.

The two words in a pair can even use different source or destination addresses. In a controlled example the first store changes the source pointer. The first word is 10 from the old array, the second is 82 from the new array. These controlled changes verify when fields are read. They do not establish that assets change them during normal play.

## Coverage

The [native caller](../../tests/primitive_kind1/caller.c) selects ID 8 through the game's primitive descriptor dispatcher, checks the six ownership pointers and releases the copies through the game's cleanup routine. It runs with present and missing IDs. Filling missing IDs with ones fails the test.

The differential replays the original allocation and chain wrappers with modeled CRT allocation. It compares ordered reads, writes, arguments, partial faults, output, caller stack cleanup and preserved registers. The dispatcher reloads EAX from the output slot immediately after the call. The evidence excludes incidental volatile registers, arbitrary overlaps and concurrent edits, native heap behavior after an overrun, and complete mesh loading and rendering.
