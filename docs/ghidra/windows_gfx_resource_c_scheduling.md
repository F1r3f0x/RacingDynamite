# Graphics resource scheduling and native packing reset

Owner `graphics_resources`, complete `decomp/src/graphics_resources.c`, unchanged
`decomp/include/geputget.h`. Target SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline5ee7071/run535 has701 relocation-aware matches,383 differences,zero
blockers. Preflight covers pixel copy612A0/61, packing reset614D0/61, pointer-table
growth5F560/133 and named defaults60B50/130. Only packing reset is adopted here;
the other three production functions remain unchanged and different.

## Authenticated instructions, callers and views

Fresh identity-first read-only/discard Ghidra inspection is retained in
`build/gfx-resource-c-scheduling-ghidra.json`, including complete four roots,
matched pair initializer63AB0/72, incoming references and caller windows. Original
and current decoded instructions are in
`build/gfx-resource-c-scheduling-disassembly.txt`. The target identity is checked
before inspection; the separate project copy and original image remain intact.
Existing startup5E610 invokes reset; existing field/caller/storage evidence also
remains in windows_gfx_resource_matching.md. Original Windows TU identity is
unknown; these are existing reconstruction owners, not newly inferred filenames.

Reset saves EDI, clears EDX, writes previous+16 and next+20, then loads the bucket
address into EDI. It clears children+12 before initializing EAX=0 and ECX=257,
then clears range_start+0, range_end+4 and pixels+8. REP STOSD clears257 DWORDs.
EDI is restored before the final page-head zero store. EAX returns zero, ECX/EDX
remain zero, and caller DF is preserved without CLD. DF=1 therefore clears the
original backwards span; no ABI-repairing behavior or capacity guard is added.
The node is the existing24-byte view and buckets the existing1028-byte array.
No allocation end or unknown neighboring object size is inferred.

All original type/layout conditions remain. The existing node-size assertion is
strengthened with range offsets/widths and the authenticated257 count. A rejected
new end-of-unit typedef changed two other C function tuples, including an
established match. Keeping the additional conditions in the existing assertion
retains its original sizeof condition and all1086 other function/reference tuples.
No runtime object or unused declaration is introduced to control allocation.

## Complete-unit compiler trials and rejected candidates

All trials compile the entire owner with pinned CL10.20.6166 and unchanged
/TC /O2 /Gy /Z7, retaining full sources, commands/hashes, logs and COFF objects.
`build/gfx-resource-c-scheduling-trials/` contains96 C variants:64 pixel
local/initialization/scheduling forms,15 packing barrier forms,10 table address/
scheduling forms and seven named-initialization barrier forms. None matches.
`build/gfx-pixel-direct-trials/` contains96 further direct-view/counter forms;
none matches and their established-match regressions are rejected.

Packing C emits61 bytes but schedules EDI, EAX and ECX setup too early; barriers
produce52..59-byte or otherwise different bodies. This changes fault-state
registers even when ordinary zero results agree. The selected symbolic assembly
exception emits all61 original bytes after existing authenticated DIR32 binding,
with no padding, instruction blob, byte directive, hidden helper or truncation.
It retains the complete frame, field/REP widths, order, flags and public API.

Five symbolic complete-unit trials in `build/gfx-resource-native-trials/` match
all four root extents, individually and together. Pixel, table and named-default
candidates regress established matches elsewhere in the owner. The combined
candidate regresses five: AppendResourceId, CopyAllocatedString,
CopySpriteDescriptor, FreePrimitiveCurrentFields and NextOccupiedResourceId.
Eight assertion-group/definition-placement experiments under
`build/gfx-resource-organization-trials/` still regress four to seven matches.
None is installed; no comparison is weakened or old match downgraded. The
individual packing candidate preserves every other function tuple. The concrete
remaining prerequisite for the other three producer changes is preserving their
existing complete-unit consumers' authentic code generation, not merely matching
the selected leaf. Their original C remains unfinished reconstruction.

## Fresh execution and preservation

The paired probe executes actual original and complete compiled source bodies
against94 cases:67 returns,27 faults and64 independent whole-region data oracles.
All15 instruction starts, ordered memory/fault events, GPR/EIP/flags and complete
state/stack memory agree. Six stack/state aliases retain saved-register or return
corruption. Normal fixtures vary poison/alignment/flags and both DF values.
Protection cases cover first/second template stores, later fields, partial REP
page prefixes, page-head publication, saved-register push/pop and return reads.
Controlled protection changes are explicit fixture inputs, never repaired faults.
There are no callees to model and no source fallback.

Native diagnostics link all actual complete production objects with pinned LINK.
They compare the entire1634848-byte shared-zero region with independent numeric
oracles and original/source observations, plus GPR/flags and partial fault state.
The original uses separate authenticated PE input with HIGHLOW relocation and RWX
probe pages; source instructions come exclusively from compiled production.
Only verified anchor-relative EDI/data addresses are translated between the two
actual static namespaces, using known image/linked backing anchors, never inferred
instruction operands or arbitrary value masks. The production comparator stays
strict and unchanged.

Native single-step observation applies deliberately chosen fixture protections
at authenticated instruction boundaries, then observes the ensuing access fault.
It neither patches instructions nor repairs/resumes a faulted reset. The return-
read fault uses a private observer caller stack. Ordinary native page alignment
still differs between images: arbitrary physical-page boundary equivalence is
not claimed; the paired execution covers equal-address boundary prefixes.
Native loader/protection adaptation is not acceptance of the original game.

Full completion,243 unit tests, fidelity/provenance/export checks, strict linked
layout/import/source-retention audits and the normal actual-index gate accompany
the batch. Literal compiler/support outputs are retained and freshly linked and
probed. Matching runs/notes are append-only; SQLite and both dashboards export the
real current result. All701 earlier matches,1086 other function tuples, runtime
data/COMMON, headers, existing assert conditions, address/range mappings, compiler
flags and retention policy remain preserved. Different/unreviewed code, original
absolute layout, two clean identical builds, native game acceptance and exact
executable equality remain unfinished.

## Subsequent trial-guard correction

The raw function/reference tuple counts in the rejected-candidate discussion
include section-local LABEL renaming. They must not be read as strict-match
regression counts. Subsequent full-function comparisons distinguish actual
instruction/reference changes from same-offset local labels without changing
the comparator or historical matching records. The combined pixel/descriptor
recovery and its remaining contextual differences are documented in
[the pixel-frame evidence](windows_gfx_pixel_frame_matching.md).
