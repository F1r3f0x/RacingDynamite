# Primitive parameter chains on Windows

[Gfx_CopyParameterChainSlots](../../decomp/src/graphics_resources.c) at RVA `0x606D0` walks a linked list. Each node starts with a byte count and has a next pointer at offset 8. The copier requests the raw count from the game allocator and writes the returned pointer to the destination before copying. It copies forward one byte at a time for positive signed lengths. Even a zero or negative length advances the destination by eight bytes. The next pointer is read from the original node after the copy. A null node writes a zero word and stops.

The output consists of pointers separated by untouched four-byte gaps. Each copy includes the original next pointer when its byte count covers that field. The function leaves those pointers pointing into the input list. [Original copy and caller evidence](../ghidra/windows_primitive_copy_matching.md) · [Behavioral review](../../tracking/behavior/0x606d0.json)

## Caller boundary

The kind 3 caller requests 36 bytes and passes offset 32 as the first slot. Kind 4 requests 45 bytes and passes offset 41. Both leave room for only one four-byte pointer. With one node, the final zero word begins four bytes past the requested end. With two nodes, the second pointer already starts there. The C port preserves the stride and the unchecked writes.

The [comparison cases](../../tests/parameter_chain/contract.py) use synthetic lists with both original callers. In one fixture the returned allocation ends at a page boundary. The first pointer is written and the terminating write faults four bytes beyond that boundary in both versions. In another fixture the backing is larger and the test checks the written words and untouched gaps. This shows the requested-size discrepancy. The frequency of nonempty lists in actual assets and the effect on the native heap are unknown.

## ABI and test limits

The interface is caller-cleaned and declared `void`. The pinned build also preserves the observed EAX value. An empty chain leaves it unchanged. Otherwise the last allocation supplies its bits, with the low byte replaced by the last byte copied for a positive length. This register observation does not establish the original C return type.

The differential compares ordered reads, writes, allocation requests, partial faults, memory and returning registers. It models CRT allocation. It tests changes to the live link, unaligned slots, source overlap and selected invalid lengths. The [native test](../../tests/parameter_chain/caller.c) uses an empty chain through the kind 3 caller and separately checks two real allocations with a full-sized output buffer. A nonzero terminator fails the native test. A second differential mutation packs the pointers four bytes apart. Cyclic lists, arbitrary aliases, exception handling and whole-game rendering are outside the review.
