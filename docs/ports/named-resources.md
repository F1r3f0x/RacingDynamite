# Named graphics resources in the Windows game

The [C implementation](../../decomp/src/graphics_resources.c) uses a 77-byte packed record. Resource IDs select entries in a pointer table. A separate table indexes the records by name hash. [Original registration and index operations](../ghidra/windows_named_resource_registration.md) · [Lookup behavior](resource-lookup.md)

## Registration and expiry

With a descriptor and ID zero, [registration](../../tracking/behavior/0x60de0.json) compares the cursor with the signed capacity and [grows the table](graphics-growth.md) as needed. It reads the cursor again to select the ID and advances past occupied slots before allocating a record. A nonzero explicit ID must be positive and below capacity. An empty slot gets a 77-byte allocation. The function stores that pointer through the captured slot, then reloads the table before copying.

Registration duplicates the name, inserts the hash and ID, and only then copies the parameter stream. A failed allocation can leave a partially published record or name entry. Replacement first removes the old name entry and frees the current pointers at offsets 0 and 33. Deletion follows the same release order, then frees the record, clears the slot, and lowers the cursor if it was above the ID. [Original caller and access order](../ghidra/windows_named_primitive_operation_match.md)

[Removal](../../tracking/behavior/0x63860.json) uses the supplied hash to start probing. Only the ID has to match. It clears the ID before the key and decrements the tracked count. It then searches backwards from the end of the occupied cluster for a record to move into the gap. For a slot above the gap the masked key must be strictly below the gap. After wrapping, it must also be strictly above the slot. The comparisons are signed. Each move writes the key then ID into the gap, clears the old key then ID and repeats from the new gap.

The strict comparisons can strand a record. In the [native caller test](../../tests/named_primitive/caller.c), names `A` and `Q` both start at slot 1 under mask 15. When the countdown expires `A`, the entry for `Q` stays in slot 2 because its home equals the gap. A lookup for `Q` now stops at the empty slot 1 and returns zero. Changing the strict comparison to include equality makes this test fail. This checks a constructed collision. Its frequency in game assets is unknown.

Even a miss can trigger shrinking. Capacity must exceed 16 and eight times the tracked count, wrapped to a signed 32-bit value, must be below capacity. Reinsertion during resizing can increase the count again.

## Temporary copies and parameter streams

The [descriptor copier](../../tracking/behavior/0x60cf0.json) uses the [default](../../tracking/behavior/0x60cb0.json) for nonpositive IDs, IDs at or above capacity, and empty slots. Both paths copy 19 words and a final byte. After duplicating the name and parameter stream they read both pointers before publishing them at offsets 37 and 41. The temporary descriptor release function frees these two fields. Registration leaves those fields as copied and manages the prefix pointers instead. [Original default return value](../ghidra/windows_graphics_default_return.md)

The [parameter copier](../../tracking/behavior/0x60d70.json) reads a 32-bit length at each packet start. Values 1 through 30 advance by that many **bytes**, even if the next header is unaligned. Zero ends the stream and its four bytes are included in the allocation. The output pointer is written before a forward byte copy, so overlap can change the bytes copied. Success returns the copied count in EAX. A null input clears the output and returns 1. An invalid length clears the output and returns the raw word, including negative bit patterns. [Original copy evidence](../ghidra/windows_graphics_copy_refinement.md)

## Evidence limits

The [differential tests](../../tests/named_primitive/contract.py) substitute one compiled function at a time into the original call paths. They compare ordered memory accesses, helper arguments, heap requests, release order, final state, selected faults and defined results. They check the caller-cleaned stack and preserved registers on returns. The differential models CRT allocation and release with deterministic replies. The native driver uses the linked game functions and real CRT heap. Each scoped mutation must fail there too.

These cases exclude nonterminating probes, unbounded streams, arbitrary concurrent changes, exception resumption and fault-time register contents. They do not establish behavior for every asset or verify rendering in a race.
