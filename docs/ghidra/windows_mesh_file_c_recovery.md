# Mesh-file wrapper recovered in C

Target: authenticated IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: graphics_resources, complete decomp/src/graphics_resources.c.
Recover Gfx_LoadMeshFile RVA61A90, all260 original bytes, fingerprint
4f7cc8af661ce6c814ae6cc476e44bb6fc94b06d46e0eeed7b164106460f0fb1.
Protect all98 previously matching owner routines. The format dispatcher61BA0
and already-different baker63CD0 are inspected dependencies. Three established
functions at5FE30,60060,61BA0 only rename section-local COFF LABEL identities.
Original filename, source-definition order and historical C/C++ language remain
unknown; the selected reconstruction frontend is C with its existing flags.

## Original instructions and callers

Fresh identity-first read-only project-local Ghidra evidence is retained at
build/mesh-c-evidence/original-evidence.json, SHA-256
6a6b84799d6a5cedae5c4ab260083f1bcf416504c558d16f6ba697ae308d5e17.
All nine responses include the complete mesh wrapper, format dispatcher,3760-byte
baker, xrefs and caller windows. Every returned memory byte is checked against
the authenticated PE. Prior independent mesh/file evidence remains in
build/image-c-evidence/original-evidence.json and its documented receipts.

The wrapper allocates64 stack bytes and preserves ESI/EDI. It ignores the file
loader's return and passes the existing canonical menu empty string as that
loader's prefix. It reads an uninitialized count word as the initial extension
offset, then scans at most512 filename bytes, retaining the position after the
last dot. The filename byte is loaded once per iteration. No dot leaves that
original stack value live. An open failure leaves the original input slot
uninitialized. Do not initialize either word or add bounds/open/null recovery.

Four independent case-insensitive comparisons occur in the original order:
geo->1, tmp->3, 3ds->4, l3d->5. Do not replace them with an else-if chain or stop
after a match. The existing16-byte extension table, canonical empty string and
real CRT callee at478B00 are reused. Known formats call the real dispatcher;
unknown formats initialize the existing five-word list/count records. The input
is freed unconditionally. The20-byte list result is copied through the caller's
hidden return pointer, with the original inherited-DF REP MOVSD behavior.

## C/C++ and complete-owner experiments

Ordinary C uses actual input/list/count locals, a format, scan index, extension
offset and filename cursor. The compiler supplies the hidden result temporary;
no source padding, unused scratch record or manual copy of instructions is added.
The existing GfxMeshFileFrame view and all its layout assertions remain compiled.
Its first44 bytes describe the input/list/count locals and its last20 bytes the
automatic return temporary. The uninitialized extension read remains explicitly
counts.opaque0. Do not replace that original bug with a default offset.

Initial complete-owner C trials produce260 bytes with one differing SIB byte:
MOV CL,[EAX+EDI] versus the native MOV CL,[EDI+EAX]. Index spelling, signed-width,
read-only byte views, used character helpers, aggregate locals, pointer walks,
meaningful local names and all24 orderings of the same four used scalar locals
remain different. Processor controls do not fix it; G5 regresses other matches.
C++ file/format family controls emit275/508 bytes and remain unadopted. A C or C++
trial does not establish the original language or justify new assembly.

Move the complete C wrapper definition before the lightmap-baking definition,
after the existing math/power declarations, within the same complete production
owner. This measured compiler context produces all260 native bytes and preserves
every98 prior owner match. No function is extracted or donated, no declaration
is inserted to create a compiler state, and no profile or address map changes.
The original source order is not inferred from this reconstruction constraint.
All105 owner functions remain together; no proposed family split is adopted.

Trials and exact commands/hashes are retained under build/mesh-file-c-trials,
-v2/-v3/-v4, build/mesh-declaration-trials, build/mesh-family-trials and
build/mesh-definition-order-trials. The reviewable complete proposal, correct
annotation placement and strict proof are in build/mesh-file-c-adoption/proposed
and proposed-proof.json. The earlier259-byte symbolic assembly reference remains
in Git history; no duplicate source archive is added.

## Storage, frame and dependency limits

Every non-debug non-code section keeps its complete name, flags, logical extent,
payload and relocation records. All initialized, zero and unused cells remain.
There are no private numeric renames or new address correspondences. Three
matched functions only rename labels within their own complete COMDATs; actual
section offsets and resolved original references remain identical. The strict
comparator's existing scoped-label rules apply without relaxation.

The original FPO row is (RVA61A90,260 bytes,16 local DWORDs,5 argument DWORDs,
flags020B). The former naked producer described259 bytes,zero locals and flags0.
The compiler now directly emits the original fields, including the five words
for four explicit arguments and the hidden return pointer. Check the same fields
at the actual linked function address; original absolute placement remains open.

The baker's C statements remain unchanged, but its compiler allocation changes:
3273 to3271 bytes versus3760 original bytes. Its entire original function and
caller are inspected, its source data stays identical and it remains different.
No baker byte match, behavior certification or native game acceptance is claimed.
All other normalized code/reference tuples remain unchanged. Preserve every
existing global match and source form through full completion and staged gates.

Add this already complete C proposal as the14th fingerprinted calibration case
across eight complete owners; retain all prior13 cases. Two fresh baseline builds
must match every case and repeat code/references. Run focused owner comparisons,
full completion,739 required tests, fidelity/export audits, fresh production
linking and the normal staged/commit gate. Report actual source-form/count changes
separately from executable equality;74 other differing functions, original layout,
complete metadata, two identical clean executables and native acceptance remain
unfinished even after this wrapper passes adoption.
