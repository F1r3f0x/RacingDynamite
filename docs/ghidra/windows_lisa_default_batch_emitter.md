# LISA default textured batch emitter

This note documents a historical byte-matching trial. The
[reviewed C port and its coverage](../ports/lisa-default-batch.md) use the
current behavioral workflow.

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline1a640c7:452 relocation-aware matches,468 differences,one blocker;
98 complete production units. Owner lisa, existing complete lisa3d.c.
Preflight declares emitter RVA4C2E0 and indirect caller4C1F0. No original range,
header, assertion or comparator changes; the complete original extent is815 bytes.

Ghidra has no defined function at44C2E0; its failed metadata/decompile requests
are not accepted as body evidence. Identity-first full raw815-byte read and all
xrefs, caller239-byte read and seven4-byte scratch-cell reads/xrefs are retained
in build/lisa-default-batch-raw-next.json. Two existing cells (mip binding and
remaining polygons) are also authenticated. All23 requests succeed without
truncated xref lists. Independent PE decoding authenticates every instruction.

The default slot17/selector identity is already established by
windows_lisa_dispatch_correspondences.md. This is a no-argument leaf with ordinary
RET, preserving EBX/ESI/EDI/EBP. It batches44-byte opcode17 records and emits
nine-word opcode17 packets. The input's next opcode is read before testing the
remaining count. Every consumed polygon decrements that count; function exit
adds one back for the outer dispatcher's decrement. Rejected runs continue with
full bounds checks; after a depth/winding/emission path the next polygon returns
to the initial first-vertex fast check. Preserve signed wrapped arithmetic,
shifted-by-four winding, inclusive clipping, sum>600 and positive masked area.
Depth is shifted by4, biased84 for signed option210 or92 for other options>=100,
clamped at zero only after that bias, then capped5999. Packet texture is the
wrapping sum of mip[-5] and polygon texture offset. There are no capacity guards.

Seven new independent DWORD scratch backings have authenticated zero initial
values and exact DWORD operands: cached vertices4CDC1C, second vertex word50DD94,
third word4CDBE0, bounds/area50DD90, first word4CDBD8, active packet50DD78,
depth50DDB4. They are distinct from the already source-built complex emitter's
scratch cells. Their complete xrefs identify uses in this emitter; no alias
backing, guessed array extent or instruction bytes are introduced. Mip binding
4CDC28 and remaining count50DD6C reuse existing canonical storage.

The focused complete-unit build e61cef9397bd48b797b506681679f0fc compiles the
emitter to1437 bytes versus original815: different, with no added function match.
The build retains the whole unit and all its other definitions. Failed file
wrapper C trials earlier in this batch are discarded; file.c is restored to HEAD.

The original/source leaf probe covers1858 cases and4633 consumed polygons,
including1170 emitted and3463 rejected. All1858 read traces and write traces
agree, including the observable scratch stores. An independent arithmetic oracle
checks packet contents, cursor advancement, bucket chains and remaining count;
every byte of the128KB fixture is checked, along with stack balance and saved
registers. Cases cover mixed emitted/rejected batches, rejection continuation,
low-byte opcode dispatch, signed count wrap, first-vertex fast clipping, full
bounds, shifted winding, wrapped vertex indices and depth/option bias boundaries.
No callee model or source fallback into original code is used. The receipt is
retained alongside that focused manifest. Arbitrary aliases, asynchronous mutation,
native raster execution and complete game acceptance are outside this probe.

Eight new correspondences bind the seven new scratch cells and the existing mip
binding. The remaining-count correspondence already exists and is unchanged.
Full queue completion and the actual-index gate protect all established matches
and synchronize authoritative SQLite, SQL/inventory and both dashboard exports.
The scoped VC4.2 global-optimization setting is a compiler-access-order workaround,
not a historical-settings claim. Reconstruction remains unfinished until the
complete function agrees under the strict comparison. This is not original
executable layout, native raster acceptance or exact executable equality.
