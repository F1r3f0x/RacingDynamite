# LISA palette search and random memory touch

For the current qualification see [the C filter and palette reviews](../ports/lisa-texture-cube.md).
The earlier machine-code comparisons below are historical.

Existing complete owner: decomp/src/lisa3d.c, module lisa. Original filenames
and translation-unit boundaries remain unknown. Affected original RVAs48860/165
and48910/121 retain their complete authenticated FPO ranges and fingerprints.
Identity-first discard-only Ghidra reads are retained in
build/lisa-utility-entries-ghidra.log; independent authentication and complete
decoding are in build/lisa-utility-entries-authentication.json. The target is
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
All99 instruction starts are decoded. No direct entry callers appear in Ghidra
or the independently decoded inventory. This does not exclude indirect use.

The palette search consumes three signed32-bit color components and256 packed
RGB24 entries. It starts with signed distance0x7f000000, uses wrapped32-bit
differences,squares and sums,and rejects at each channel when the signed partial
distance is not smaller. Equal candidates retain the earlier index. Green and
blue reads are conditional. EAX initially reads a borrowed uninitialized local
home before that home is reused for zero-extending bytes. If no candidate wins,
that initial word is returned. It is not replaced with a default index or bounds
check. A checked40-byte borrowed stack view names all saves,locals and arguments;
there is no runtime stack object or additional allocation.

The memory-touch utility divides the existing signed DWORD count by two with
truncation toward zero,and exits for nonpositive region or iteration counts.
Each iteration uses the actual Crt_Random694E0/42 stream once to choose a region
and three more times to choose byte offsets. Each sample shifts the random result
left10 before signed remainder by the cached span. Each signed byte is added to
the existing volatile checksum with32-bit wrap. Zero spans fault at native IDIV;
there is no clamp or substitute generator. Existing eight-byte region fields,
500-entry backing and count remain unchanged. The checksum uses its canonical
original zero-region slot instead of the previous separate source zero definition. The new checksum
correspondence50DD4C is authenticated by all three original updates and the
complete existing scene-render consumer; other storage bindings already exist.
Complete engine/render/mipmap/span-table consumers were read with the original
data xrefs. Canonical virtual-zero reads are checked against the adopted zero
recipe rather than unrelated raw-file bytes.

Eight complete-owner C palette forms and20 memory-touch forms are retained in
build/lisa-utility-C-trials and build/lisa-touch-C-trials. Some invalid C89
declaration-order forms are rejected compilation diagnostics. Successful C forms
change frame,register or address evaluation schedules. Symbolic inline assembly
preserves the original schedules,including the borrowed palette result and
native division faults. Local size optimization selects the implicit-one SAR
encoding in the121-byte utility. No copied instruction payload,emit directive,
filler,object patch,range trimming or comparison exception is used.

Validation must retain every prior match,complete source/data contribution and
layout assertion. These complete-function matches do not establish original
absolute layout,complete game acceptance or exact executable equality. Heading
29280 remains unsourced because existing60/64-byte trials change extent or the
original allocation/fault schedule; that independent limitation is unchanged.

+
+The public declarations use lisa_utilities.h at the end of the existing complete
+owner. A first trial added declarations to lisa3d.h and shifted private compiler
+identifiers in six established consumers; the full regression gate rejected it.
+The original shared header and all prior sources/data remain unchanged.
+
+Native fixture generation uses unbounded integer arithmetic with explicit signed
+32-bit reductions for128 palette cases and independent modular random-state
+calculations for528 touch cases. Twelve masked x87 control words,empty/seeded
+physical stacks and both DF values expand these to6240 search calls (including
+96 protected conditional-read no-winner calls) and25344 touch calls. Whole input
+buffers,return/stack/nonvolatile registers,DF,physical x87,actual random state and
+checksum outputs are checked. Signed-extreme counts,nonpositive iterations,odd
+counts,first/last palette selection,ties,wrapped distances and negative spans
+are represented. Twenty-six terminal observations cover seven palette reads,
+zero-span division,two region-field reads and the three sample reads,with actual
+original PCs,borrowed frame/register arguments,x87 and partial checksum state.
+The cumulative observer links every complete production body and retains all
+earlier native lanes; it neither executes original instruction bytes nor replaces
+the real random generator. Arbitrary unmasked x87 traps,all possible aliases,
+indirect caller execution and whole-game acceptance remain outside this bounded
+native evidence.
+
+
+The full storage gate initially rejected the new50DD4C correspondence because
+the previous standalone source zero word overlapped the adopted original zero
+region. It is now an unchanged typed extern with one additional canonical label;
+the semantic zero producer,region extents and every older label remain intact.
+This removes four duplicate source zero bytes and four resulting compiler alignment zeros. Native linking must use this same
+canonical checksum cell for the complete old scene consumer and the new utility.
+
+Removing that source cell also removes its four compiler alignment zeros before
+the existing visibility templates. The complete initialized contribution shrinks
+by exactly eight zero bytes; the two following public template offsets each
+shift by eight and retain all original payloads and their184-byte relationship.
+Preservation checks compare this exact deletion,all33 unchanged pointer fixups,
+every other public location and all older complete code/reference tuples.
+The palette-search to memory-touch eleven-byte alignment gap remains missing
+under the required size lowering. Its new strict adjacency assertion stays
+enabled as an explicit different result,alongside all earlier layout assertions.
+
+
+The preservation audit retains all1110 prior complete instruction bodies and
+their source-scoped targets. Seven private numeric references in three differing
+polygon emitters acquire new compiler-generated names after the added declarations;
+their section,value,type,storage and full readonly payloads remain identical.
+No private address is inferred from a relocated instruction. Fresh controlled
+link companions independently requalify all1112 complete linked source bodies.
+
+The full workflow reports841 relocation-aware matches,268 differences,zero
+blocked functions and21 unreviewed entries,with199624 unique matched code bytes.
+All839 earlier matches are preserved.340 tests,fidelity/database audits,exports,
+all prior layout checks and the cumulative native observer pass in the working
+tree. The observer records17123357 normal cases and356 terminal scenarios.
+Final actual-index checks and commit receipts bind fresh source/link/native
+artifacts;these counts never certify exact executable equality.
+