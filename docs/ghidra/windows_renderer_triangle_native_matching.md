# Native ordinary and clipped triangle parents

Renderer owner; baselined1efc58 has694 relocation-aware matches,390 differences
and zero blocked comparisons. Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly build/renderer-triangle-native-ghidra.json retains all
four full bodies, caller xrefs, transformed-sprite631-byte caller and173-byte
draw-list publisher. Earlier windows_triangle_parents.md and workspace-A analysis
are historical behavioral evidence; retired receipts do not establish matches.

| Parent | RVA | Complete bytes |
| --- | --- | --- |
| Gfx_RasterizeTexturedTriangle |5CA50 |1813 |
| Gfx_RasterizeClippedTriangle |5D170 |1569 |
| Gfx_RasterizeWorkspaceATriangle |5D8A0 |1805 |
| Gfx_RasterizeWorkspaceAClippedTriangle |5DFB0 |1561 |

All four are cdecl one-packet entries preserving EBX/ESI/EDI/EBP. The clipped
entries require already prepared sorted shared geometry/X range/texture/cursor;
they are not independent packet decoders. Outer entries publish fields in native
order, compute X bounds before Y sorting and retain tie/swap order. Four separate
signed viewport routes call the actual clipped parent. Native gradient, slope,
setup, ordinary/clipped edge builders and span calls retain original registers,
flags, stack arguments and slot borrowing. No intermediate C adapters replace
those original calls. Unclipped edge rounding can cross a nominal integer boundary
by one pixel. Left/right roles remain fixed by the native slope comparison;
quantized edges are not reordered per row, even when they cross at the endpoint. Row loops reread header counts, buffer slots, cursor and
stride in their actual order, including unusual empty/reversed span semantics.

The existing C bodies emitted2253/1969/2247/1981 bytes and adapted private helper
register contracts. Symbolic naked assembly restores the native interfaces and
partial-fault/publication schedule through real already-matched callees. Separate
assembly blocks at original labels preserve compiler layout without new flags,
extra instructions or filler. The complete-unit trial in
build/renderer-triangle-native-trial/ matches all6748 bytes and all references.
No instruction bytes become source data, no range is trimmed, and no comparator
exception, guessed address or new helper is introduced. Old unused declarations
retain compiler context. Original source filenames remain unknown.

## Twelve typed views in existing zero backing

The original decoded operands authenticate the following existing source names.
Packet field accesses address base+0..28; scalar accesses/address loads are exact.
Ordinary and clipped pairs reuse their family's texture/cursor/X bounds. All
addresses lie in the authenticated existing PE virtual-zero data region.

| Source name | Original VA | Known typed bytes |
| --- | --- | --- |
| g_triangleOrdinaryPacket |0051A9A0 |32 |
| g_triangleRasterTexture |0051A9C4 |4 |
| g_triangleRasterCursor |0051A9D0 |4 |
| g_triangleRasterMinimumX |0051A9D4 |4 |
| g_triangleRasterMaximumX |0051A9F8 |4 |
| g_triangleClippedPacket |0051AA00 |32 |
| g_triangleWorkspaceAOrdinaryPacket |0051AA28 |32 |
| g_triangleWorkspaceARasterTexture |0051AA48 |4 |
| g_triangleWorkspaceARasterCursor |0051AA54 |4 |
| g_triangleWorkspaceARasterMinimumX |0051AA58 |4 |
| g_triangleWorkspaceARasterMaximumX |0051AA78 |4 |
| g_triangleWorkspaceAClippedPacket |0051AA80 |32 |

Exact typed externs replace separate zero definitions. decomp/zero_fill.json adds
these12 relative labels to the same source-proven1634848-byte backing, bringing
labels651 to663. All prior labels, region boundaries, numeric producer/header,
compiler lock, types and size assertions remain intact. No new capacity or end
is assigned to a game buffer. The known32-byte packet assertion is retained.
The original buffer-slot labels between range fields remain their existing
owners; source and linked addresses retain actual aliases/gaps through one backing.

The complete renderer initialized contribution shrinks320 to152 bytes:160 typed
zero bytes move into the backing and8 measured source-only zero alignment bytes
vanish. Its surviving numeric fields and pointer relocation retain exact semantic
values; all other initialized/COMMON material is preserved. This is not removal
of original image padding. The original physical whole zero-region size/gaps are
unchanged; all663 labels are section relative. Final absolute layout remains open.

## Scope and bounded verification

Only four old code/reference tuples change;1091 of1095 old physical functions
and all118 other owners must remain intact. No function, header assertion,
processor/getter preference, original code range or established match is removed.
Full completion and the normal actual-index gate must preserve all694 prior
matches and update SQLite/both dashboards from fresh whole comparisons. Expected
totals698 relocation-aware matches,386 differences,zero blockers,168298 unique
matched bytes (+6748),119 code owners,121 compiled TUs,three code-free metadata
objects and114 original imports.

Paired execution must use the entire fresh connected source closure and original
instructions, without modeled rendering callees. It compares instruction-start
GPR/flags/physical-x87, stack, state/frame/texture/workspaces, ordered accesses and
faults, including persistent/direct prepared clipped calls. Independent bounded
constant-texture scanline/frame oracles are separate from arbitrary original/source
trace equality; malformed/divide/alias fixtures do not expand the oracle's scope.
Native fixtures use actual shared backing, actual full source callees and borrowed
buffers of the original authenticated8408-byte allocation. Both rendering families,
ordinary/nested/direct clipped paths, caller register preservation and native
faults require fresh checks. Original game assets/palette acceptance is unclaimed.

Strict production linking must prove all1095 complete source functions in the
image, all663 zero labels and unchanged432-byte/17-view initialized renderer span.
Native original/source comparisons may map the authenticated original PE as a
separate probe input, apply its own supported HIGHLOW relocations and run only
the authenticated renderer closure. Probe pages are executable/writable to permit
those original routines; original loader protections/NX/game startup are not
certified. Original bytes are read solely by the diagnostic observer, never
embedded in source objects, a numeric recipe or the production candidate. Unknown
relocations fail closed and the input hash is checked before/after execution.
Fault observation may redirect an exception context only to the observer's
stack-restoration exit, after recording the real fault and partial production
state; it never resumes/fixes the renderer or replaces a rendering callee.

Numeric producers and support bundles are freshly compiled/captured; producer
objects are not linked twice. Tests, fidelity/export/audits and code/material/
reference/history checks are required. The observer's unrelated private-symbol
blockers remain distinct from the complete COFF-companion link proof.

Matching these parents is relocation-aware function progress. It does not certify
original sections/absolute layout, all unreviewed code, native complete game,
two clean identical builds or byte-for-byte executable equality.

The [current complete C parent contracts](../ports/renderer-triangle-parents.md) qualify the ordinary/clipped and workspace A definitions with the pinned compiler. Their original helper execution, native caller/pixel closure and limits supersede the former private register/stack assembly exception for these four entries. Earlier verifier counts above describe retained historical experiments.
