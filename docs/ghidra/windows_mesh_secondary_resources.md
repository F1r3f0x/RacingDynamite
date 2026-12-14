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

## Reviewed C placement

Creation reads the integer offsets in Y, Z, X order and copies the position
as six words. Updates read X, Y, Z before adding the position. A guarded
offset pointer therefore faults at different addresses on the two paths.
Creation rereads the source ID after copying defaults. A zero registration
result is appended like any other ID, before the final terminator.

The [comparison](../../tests/mesh_secondary/contract.py) controls descriptor
copy, registration and append services. It exercises the original format 4
dispatcher with a supplied reader result and checks the placement routine
directly with changed IDs, guard pages and selected floating-point inputs.
The [native caller](../../tests/mesh_secondary/caller.c) loads a single vertex
through format 3, applies placement again to its existing record and loads
an empty format 4 root. Substituting Y for Z on creation fails that fixture.
The [review](../../tracking/behavior/0x61d60.json) covers the tested x86
environment. General file parsing, unmasked floating-point exceptions,
rendering and malformed-list recovery remain outside its scope.
