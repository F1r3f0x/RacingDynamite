# LISA polygon dispatch correspondences and shadow emitter

Baseline7d4b3f0:452 relocation-aware matches,467 differences,one blocker;98
complete source units. Existing lisa3d owns the selector4B480, indirect caller
4C1F0 and the polygon-handler family. This batch recovers seven missing callee
identities from the original96-byte table49C8E0 and actual selector stores,
then reconstructs the complete492-byte opcode0x14 handler4CF00 in that unit.
Names are semantic source names, not recovered original COFF names. No address
is inferred from a name, no original code bytes copied and no shared header or
existing layout assertion changed.

The authenticated target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first Ghidra function/instruction evidence is retained in
build/lisa-dispatch-emitter-ghidra-next.json and raw instruction/data/xref reads
in build/lisa-dispatch-raw-next.json. All operands are independently checked
against the original PE. The existing scene-pipeline evidence establishes the
168-byte camera,12-byte projected vertex,42-byte spatial object and mutable
24-pointer dispatch table. These types/backings remain canonical.

| Original target VA | Source name | Evidence |
| --- | --- | --- |
| 44C2E0 | Lisa_EmitDefaultTexturedBatch | default slot17; selector stores44B4B9/44B520 |
| 44C610 | Lisa_EmitMipTexturedBatch | selector store44B52C, nonzero expansion/reset and zero option |
| 44CF00 | Lisa_EmitShadowTriangle | default slot20 and full original handler492 bytes |
| 44D550 | Lisa_EmitDefaultExtendedTexturedBatch | default slot21; stores44B4ED/44B542 |
| 44DC60 | Lisa_EmitAdaptiveTexturedBatch | store44B4C5, zero expansion/option and nonzero reset |
| 44E1B0 | Lisa_EmitAdaptivePerspectiveBatch | store44B4DF after the earlier textured slot17 store |
| 44E900 | Lisa_EmitAdaptiveExtendedPerspectiveBatch | store44B500, zero expansion and nonzero reset |

Six handlers remain analyzed without source bodies; their address identities do
not establish a reconstructed ABI, function match or completed production link.
The shadow handler has no incoming argument reads, saves EBX/ESI/EDI/EBP and
returns with ordinary RET. Its original algorithm rejects outside inclusive box
bounds, wrapped signed depth sum<=600 or nonpositive winding after XOR with the
original orientation mask. It emits opcode13 with six coordinate words, raw
payload and the canonical shade pointer. It uses signed option_a>=100 for a
76-bucket bias with zero clamp, caps at5999, publishes packet+36, links the old
bucket head and advances the command cursor by8. Every path consumes20 polygon
bytes. Integer arithmetic retains32-bit wrapping; no normalization, capacity
check, alternative culling formula or extra pointer guard is added.

The source adds private named36-byte packet layout assertions. All other fields,
lookup tables, global cells and storage stay in their existing owners. Original
selector/global operands establish the new address correspondences; initialized
table DIR32 operands and actual addends are checked as a complete96-byte object.
Focused comparison of the complete production unit gives185 source bytes versus
213 original bytes for the selector and912 versus492 for the new emitter. Both
remain different. The default optimization experiment produced401 bytes but
reordered volatile input reads. Disabling VC4.2 global optimization for only this
new function preserves the original observed read order; this is a documented
compiler workaround, not a claim about historical flags. Existing functions and
headers are unchanged. No instruction padding or original opcode data is added.

Original/source Unicorn execution covers189 selector cases and2209 emitter
cases:780 emitted and1429 rejected. All emitter input-read traces and all output
write traces agree. An independent wrapping-arithmetic oracle checks the entire
128KB nonstack fixture, packet fields, bucket links and polygon/cursor advances;
stack balance and saved registers are checked. Cases include clipping, signed
coordinate overflow, wrapped vertex indices, winding masks, depth thresholds,
option bias/clamps and existing/self-linked bucket heads. There are no callee
models or source fallbacks into original code. This evidence does not cover
asynchronous mutation, arbitrary aliases, native raster execution or full game
acceptance. The paired receipt is retained alongside the focused build manifest
in build/matching/d2d3b3c8d2a44a4db485c6aefacc5a4c/.

Sixteen new global correspondences bind existing canonical LISA storage to
original operands; the seven named callees derive from the table and selector.
The entire24-pointer initialized dispatch table is checked with all actual COFF
DIR32 addends, rather than assuming pointer names establish identity. Full queue
completion and the normal actual-index gate enforce preservation of established
matches and refresh SQLite and dashboard exports. Differing functions remain
unfinished; this is not original executable layout or whole-image equality.
