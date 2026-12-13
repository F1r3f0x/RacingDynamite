# Graphics owner C++ compatibility and loader exclusions

The complete production owner is `decomp/src/graphics_resources.c`. The current
frontend remains `/TC`; historical source language remains unknown. Baseline
`e52ec5af` has803 source functions:729 relocation-aware matches,74 differences
and no comparison blockers. This batch adds no function match or C-only match.

## Ownership and original evidence

The following routines own changed statements or consume the two mesh constants;
all105 functions in the complete owner are compared, including unchanged siblings.
The owner-wide conditional linkage block selects the existing C ABI only when
conducting a C++ trial. It is not a claim about original source language.

| RVA | Reconstructed symbol | Complete original bytes |
| --- | --- | ---: |
|0x5E610|Gfx_InitPrimitiveState|326|
|0x5E880|Gfx_DrawResourceInstance|412|
|0x5F8D0|Gfx_StoreSecondaryResourceDescriptor|61|
|0x5F910|Gfx_LoadSecondaryResourceDescriptor|61|
|0x5FA60|Gfx_InitPrimitiveKind1|134|
|0x5FAF0|Gfx_InitPrimitiveKind2|240|
|0x5FBE0|Gfx_InitPrimitiveKind3|99|
|0x5FC50|Gfx_InitPrimitiveKind4|89|
|0x5FCB0|Gfx_InitPrimitiveKind5|77|
|0x5FD00|Gfx_InitPrimitiveKind1Capacity|290|
|0x5FE30|Gfx_CopyPrimitiveDescriptor|464|
|0x60060|Gfx_FreePrimitiveCurrentFields|232|
|0x60300|Gfx_CopyPrimitiveKind2Parameters|221|
|0x603E0|Gfx_CopyPrimitiveKind3Parameters|74|
|0x60430|Gfx_CopyPrimitiveKind4Parameters|75|
|0x617E0|Gfx_AddSpritePackingPage|85|
|0x61BA0|Gfx_LoadMeshByFormat|448|
|0x62110|Gfx_LoadLegacyBinaryMesh|810|
|0x63250|Gfx_LoadLegacyImageResource|332|
|0x633A0|Gfx_LoadTgaImageResource|479|
|0x63630|Gfx_InitResourceLists|39|
|0x63660|Gfx_FreeResourceLists|75|
|0x63CD0|Gfx_BakeResourceLightmaps|3760|

Fresh Ghidra inspection starts with `get_program_info`, verifies authenticated
IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
then reads every listed original body, incoming xrefs and32-byte caller windows.
All memory results are independently checked against the authenticated PE.
The91 responses are retained in
`build/graphics-cpp-compatibility/evidence/original-evidence.json`, SHA256
`4df5c7e5a9c7381247b7b4e8c53d9b19b77b54e6bb2f19beafd5349f48e19788`.
The earlier loader-only identity/caller receipt contains eight responses, SHA256
`5da557bbfb292ada5cfce582806ac14614b6a6e53fbcb9f0840baaddb58125b6`.
Neither session saves analysis changes or introduces an address correspondence.

## Compilation repair without a frontend switch

Unchanged complete-owner C++ controls reproduce35 compiler diagnostics: implicit
void/integer/pointer conversions and volatile aggregate assignments rejected by
C++ copy operators. These are reconstruction-source compatibility problems, not
historical-language evidence. Explicit casts now name the already-used destination
pointer types. Existing volatile scalar reads, allocation sizes, pointer field
offsets and ownership cleanup remain. No new record layout or access is invented.

Ten aggregate assignments become explicit `memcpy` operations over the existing
asserted16-byte pointer control,24-byte packing node and12-byte secondary triple.
The pinned C compiler emits exactly the prior native bulk-copy instructions.
No assembly, helper function, padding, dummy declaration or runtime data is added.
The two used binary-mesh numeric definitions retain external linkage explicitly,
including in the C++ experiment. Their types, values, storage and actual operands
are unchanged. Conditional C linkage lets the complete owner and included current
ABI declarations be tested together under `/TP` without invented decorated aliases.

The reviewed candidate compiles in both frontends. Complete `/TC` controls retain
all105 prior code/reference tuples, every non-debug storage contribution, native
compiler FPO rows and all99 owner matches; the same six routines still differ.
C++ now reaches strict comparison for all105 functions:92 match and13 differ,
with no unresolved address correspondence. That would regress seven production
matches, so `/TP` is not selected. C++ success here establishes a usable experiment,
not original language, function recovery or executable equality.

## Loader hypotheses that did not qualify

At0x63250 the first native difference remains offset0x4A: native signed dimension
loads precede descriptor-call stack cleanup. The current C cleanup occurs first;
height/stride register choices and pixel-pointer scheduling also differ. All332
bytes stay compared;31 differ. The479-byte TGA original still has a469-byte C
producer. Known uninitialized input on legacy open failure, signed low bytes,
unchecked allocations, volatile publication and live cleanup are retained.

New complete-owner controls use signed/unsigned header fields, the existing typed
pixel-prefix view, and word/pointer stride locals (twelve builds). None improves the
legacy schedule. Typed-header forms also alter the still-different lightmap baker;
no typed-header or pixel-view trial is adopted. Moving the real image definitions
earlier retains99 matches but leaves both loaders different; moving them last
regresses the mesh-file match. A complete proposed two-loader owner compiles in
both frontends, emits no runtime storage, and produces the same332/469 C or335/478
C++ extents. Its remaining complete owner also regresses the mesh-file match. No
ownership, source order, flag, mapping or comparator change is adopted.

## Retained controls and verification

Control commands, complete source copies, logs, objects and full comparisons live
under `build/graphics-loader-frontend-controls`,
`build/graphics-loader-owner-controls-v2`, `build/graphics-loader-typed-controls`
and `build/graphics-cpp-compatibility/{controls,clean-controls}`. The first owner
setup attempt omitted local descriptor types and external call declarations;
its five compilation failures are retained separately under
`build/graphics-loader-owner-controls`. They are invalid setups, not evidence
against either frontend or a source-language hypothesis. Two initial unchanged
C++ compilation failures are genuine diagnostics. No failed setup contributes
matching progress. All successful comparisons are independently repeated and
artifact-hashed in `build/graphics-cpp-compatibility/control-audit.json`.

Completion, the18-case/11-owner compiler calibration, full test suite, fidelity and
export audits, fresh default-library production link, actual-index staged gate
and normal commit hook are required for adoption. Full804-code-tuple,65-owner
storage/frame and1093-layout-assertion retention is checked against the baseline.
No production header, type layout, flags, library input, region or comparison rule
changes. The linked image is expected to remain identical to the preceding
reconstruction, which still differs from the original. Original executable layout,
175 renderer fragment bytes,74 differing functions and native release acceptance
remain unfinished.
