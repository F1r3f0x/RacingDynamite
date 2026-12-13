# Secondary resource transforms at RVA 0x61D60

The Windows FPO extent contains 312 bytes. Four calls in the format
dispatcher at RVA 0x61BA0 pass a list, a count record, a position and an
integer offset. Call sites are RVAs 0x61C18, 0x61C73, 0x61CCE and 0x61D29.
The caller reuses its local records after the call.

The list contains ID-array pointers at offsets 8 and 12. The function reads
both before testing the position pointer. A null position returns immediately.
When the first pointer is null, the function copies the default secondary
descriptor for each nonzero ID in the second array, replaces the three
binary64 coordinates, three integer words and the source ID at offset 36,
and appends the returned ID. It appends a terminating zero even when the
source array is absent or empty. The default word at offset 40 survives.

With a populated first pointer the function updates each existing secondary
descriptor. It adds three integer offsets modulo 2^32 and three x87
coordinates, then rereads the ID before publishing the record. The original
performs no bounds or allocation checks.

The complete graphics_resources.c trial using a local descriptor, two
three-axis C loops and memcpy for the binary64 fields compiled to 343
bytes with the pinned compiler. The original uses one 48-byte frame, reads
the two list fields before the null-position branch, copies six words with
REP MOVSD on creation and unrolls the x87 updates. The inline assembly
retains that access order, the descriptor on the caller's stack and both
return paths. The three calls use the existing production implementations.
