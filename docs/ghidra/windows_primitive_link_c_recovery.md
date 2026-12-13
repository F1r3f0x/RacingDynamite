# Primitive link copies in C

The graphics resource owner copies a 36-byte primitive at RVA 0x603E0 and a
packed 45-byte primitive at RVA 0x60430. Their complete 74-byte and 75-byte
code extents already matched with an empty inline assembly barrier in each.
The previous implementations are in Git at `76f748b5`.

| RVA | Original code SHA-256 | Calls from original VAs | Link field |
| --- | --- | --- | --- |
| 0x603E0 | `9a3cdf100e1bb74056b9267c000ee4eed4f42515d87f8ddd64522c35c8b1c111` | 0x45FFB0, 0x4602C3 | 32 |
| 0x60430 | `323b16b349020e159a07f9b56e2121339042eec2e58f33fc3cc7b2b790c445ed` | 0x45FFCD, 0x4602DD | 41 |

Both entries have an original FPO record with zero local words, two parameter
words and flags 0x0307. Original memory and cross-reference evidence is in
`build/primitive-link-qualification/ghidra/original-evidence.json`, SHA-256
`0f3bef2dc51eb8a4ac3d740f2c59fc793647db67da52a52d0f7b9e130503e2d5`.
The read-only capture starts with the authenticated program identity. Each
memory read was independently compared with the original PE.

## Ordering and aliasing

For a null source both routines write null to the destination slot and return.
For a nonnull source they allocate the original byte count, publish the result
and copy the record. They reload the published destination base, read the link
from the source, add the field offset to the destination base, then call the real
chain-copy routine at 0x4606D0. Its two call sites are 0x460410 and 0x460461.
The native copy can change memory visible through either argument. Keeping the
reload after the copy preserves that behavior. Neither routine checks the
allocation for failure. The packed unaligned DWORD at offset 41 remains intact.

## Complete-owner controls

The production frontend is pinned VC4.2 /TC. Removing just the barriers moves
the ADD ahead of the source read in both functions. Four instruction bytes
differ starting at offsets 40 and 41 respectively. Reading through the
ordinary const source view, while keeping the volatile destination slot,
recovers both original sequences in C. A separate trial reading through the
original parameters also matches. The adopted form changes only the local
source qualifiers and removes the barriers and their comments.

All 105 complete code and relocation tuples, all 105 compiler FPO contributions
and all non-debug storage contributions in the owner agree with the previous
build. Its 99 matches and six differences retain their previous states. The
/TP control also matches these two functions with the owner's existing linkage
declarations, but seven previously accepted siblings differ. It produces 92
matches and 13 differences. These results leave the historical source language
unresolved. Full sources, commands, objects, logs and strict comparisons for
both frontends are under `build/primitive-link-qualification`.
