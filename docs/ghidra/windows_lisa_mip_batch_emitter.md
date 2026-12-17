# LISA mip-selecting opcode17 batch

This note documents a historical byte-matching trial. The
[reviewed C port and its coverage](../ports/lisa-mip-batch.md) use the
current behavioral workflow.

Authenticated Windows target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline7f02451:456 relocation-aware matches,465 differences,one blocker and98
complete production units. Owner lisa, existing full lisa3d.c. Preflight covers
RVA4C610/1160 bytes, selector4B480 and indirect caller4C1F0. No original range,
header, layout assertion, global alias backing or comparator changes.

Identity-first complete raw original/caller/selector reads and all corresponding
xrefs are retained in build/lisa-mip-batch-raw-next.json. Nine exact4-byte scratch
cells are authenticated separately, including their zero initial values and all
xrefs. Semantic function identity follows actual selector operands, not a guessed
name. The body is a no-argument leaf preserving EBX/ESI/EDI/EBP and ordinary RET.

As in the default batch at4C2E0, consume44-byte polygons while the next low opcode
byte is17 and the decremented remaining count is positive. Rejected bounds runs
continue with full clipping; other paths restart the first-vertex fast test.
On exit add one back for the outer dispatcher. Emit opcode17 packets of36 bytes,
retaining the original shifted-by-four winding, depth sum>600, orientation XOR,
signed option210 bias84 versus92 for other options>=100, zero clamp after bias
and final5999 cap. Keep the next-opcode read before count testing and all scratch
writes. No pointer, capacity, geometry-normalization or heap guard is introduced.

The mip selector forms wrapped signed shoelace expressions from coordinates
shifted8. The screen expression is multiplied3 with32-bit wrap, shifted right1,
then converted to wrapping absolute magnitude. The UV expression is converted to
wrapping absolute magnitude directly. Signed screen>UV selects mip[-5]; otherwise
wrapped screen*4<=UV selects[-3], and the remaining case selects[-4]. Preserve
overflow and INT32_MIN absolute-value behavior. The UV scratch is overwritten
with the selected negative index. Texture is the wrapping sum of that mip word
and the polygon offset. Do not replace this algorithm with floating point ratios.

New canonical DWORD scratch cells are cached vertices4CDD0C, second word4CDBD4,
third word4CDC48, bounds/area4CDC94, first word4CDC8C, screen metric50DDBC,
UV/selected mip50DD30, active packet50DDB0 and depth4CDBC8. Existing vertex,
polygon, object, cursor, mip-binding and bucket storage is reused. These cells
are distinct from the default/complex emitter scratch; each VA derives from an
actual original DWORD operand. Whole-data ownership and zero initializer checks
must accompany compilation. No extent is inferred from neighboring storage.

Focused complete-unit compilation ac8de1b630f04438a3070e954512596b gives2154
source bytes versus original1160: different. No padding, copied opcodes, discarded
original regions or extra callee is introduced. Every existing LISA function and
all old runtime storage must remain unchanged in the full/index material audit.

Fresh original/source execution covers1870 cases and4645 consumed polygons:
1182 emitted,3463 rejected. Mip choices[-5],[-4],[-3] occur32,28,1122 times.
All1870 complete nonstack input-read and output-write sequences agree. An
independent cyclic-shoelace/modular-arithmetic model checks every packet, texture,
bucket link, cursor/count advance and all128KB fixture bytes; saved registers
and stack balance are checked. Dedicated UV vectors cover screen==UV and
screen*4==UV thresholds, plus zero/overflow, wrapped indices, signed option/depth
boundaries and mixed emitted/rejected batches. No callee model or source fallback
into original code is used. The paired receipt is retained alongside that focused
build manifest. Arbitrary aliases, asynchronous mutation and native raster/game
execution are outside this component proof.

The earlier Mem_Free cursor/register trials added no match and are discarded;
mem.c remains exactly at HEAD. The127-byte free body retains37 operand differences.
Invalid automatic parameter-renaming trials are compile failures, not evidence of
native behavior; corrected parameter-only trials also add no match. All17 prior
memory matches remain protected by full completion and the staged gate.

Full completion,163 tests, fidelity/provenance/export audits, fresh production-link
diagnostics and the actual-index gate remain required. Authoritative SQLite and
both dashboards record differing results honestly. The function-local
VC4.2 global-optimization setting preserves observed volatile access order; it
is not a recovered historical-settings claim. Different results remain unfinished,
and no native raster, final executable layout or whole-image equality is claimed.
