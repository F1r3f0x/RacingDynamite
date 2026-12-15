# Primitive replacement, secondary cleanup and fixed-angle lookups

Owners: `graphics_resources` (existing complete production unit) and
`graphics_sine` (existing complete arithmetic unit). Authenticated Windows
IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline57b8249 has487 relocation-aware matches,488 differences and one blocker.
No new globals, addresses, public layouts, headers, compiler flags, original
extents or object-region mappings are introduced. All74 prior physical functions
in these two units retain their code and resolved references.

| RVA | Owner | Function | Original bytes | Focused result |
| --- | --- | --- | ---: | --- |
| 5F950 | graphics_resources | Gfx_ClearSecondarySlotNative | 246 | different, rebuilt240 |
| 60150 | graphics_resources | Gfx_PrimitiveResourceOpNative | 419 | different, rebuilt398 |
| 60720 | graphics_resources | Gfx_FreePrimitiveBytes | 18 | relocation_match |
| 60780 | graphics_sine | Gfx_SineFixedAngle | 19 | relocation_match |
| 607A0 | graphics_sine | Gfx_CosineFixedAngle | 24 | relocation_match |

These are five complete functions totaling726 original bytes. Three new
relocation-aware matches cover61 bytes. Both different results remain unfinished;
code-generation experiments do not justify padding, truncation or byte copying.

## Authenticated evidence and call boundaries

`build/primitive-replacement-control-ghidra.json` records an identity-first
Ghidra session. The replacement routine60150 has successful metadata,
decompilation, full disassembly and caller inspection. The four other addresses
have no defined containing Ghidra functions: their16 FUNCTION_NOT_FOUND errors
are retained as failures, not treated as successful analysis or matching proof.
The exposed MCP tools do not create functions; no analysis database is altered.

A second identity-first session,
`build/primitive-replacement-control-raw-ghidra.json`, contains17 successful
requests: identity, all five complete original byte ranges, generic references
to all five entries and six original caller windows. Independent PE/Capstone
decoding checks every complete instruction extent and the inventoried caller
instruction boundaries. Raw Ghidra memory agrees with the authenticated PE.
The original FPO/inventory ranges remain unchanged. No absent function metadata
is replaced by a guessed boundary or a sliced comparison.

Replacement callers are VAs46201A/462382/462746/464B3C/46895A/468A8B, in the
primitive/3DS/image setup consumers. Generic xrefs and an independent scan of all
executable sections discover no direct call/jump callers for the other four
entries. This is not proof that indirect callers cannot exist, nor permission
to omit these original functions from final layout reconstruction.

## Secondary cleanup: preserve the leaked growth buffer

Cleanup5F950 uses existing canonical secondary control520360. A zero argument
selects slot0 directly. A nonzero argument loads the cursor at+4, not the normal
resource cursor at+0. It scans from that initial index while below live capacity,
updating cursor+4 when it finds an empty slot. The selected index stays the
INITIAL index, even when a later empty slot is found. It grows only if the scan
index equals live capacity, not if it is greater.

Growth allocates wrapped `capacity*4+4000` bytes through the real graphics
allocator. It copies the live number of old slots, reloads live capacity when
zeroing the next1000 entries, then reads capacity once for cursor publication
and again for the increment. The second read is intentional: the original
memory ADD is a read/modify/write, not a store based solely on the first read.
The new buffer is never published or freed, and the old records pointer stays
installed while capacity increases by1000. This allocation leak and inconsistent
capacity are original bugs. Cleanup then frees a non-NULL pointer in the initial
selected slot, reloads the live records pointer and writes NULL to that slot.
It does not repair cursor choice, table ownership or allocation failure.

## Primitive insert, replacement and deletion

Operation60150 uses existing line control51FE30. With a NULL descriptor it only
deletes IDs greater than7 and below live capacity; it releases current fields,
reloads the table for freeing the record, reloads again for the NULL store and
lowers cursor+0 if appropriate. It returns0 even when nothing was deleted.

A non-NULL descriptor with ID0 selects the current cursor, scans for the NEXT
free slot beginning at cursor+1, publishes that next cursor and uses the initial
cursor as the selected ID. If cursor is at least capacity, the real complete
pointer-table grower runs and the outer operation retries. Explicit IDs below0
or at least capacity return0. Explicit IDs1..7 can be replaced even though the
NULL-descriptor deletion path protects them.

Replacement releases an existing record's current fields, reloads the table,
allocates60 bytes into a cached slot only if needed, then reloads the table
again to fetch the destination. It copies all60 descriptor bytes and clones the
source name. Independent live DESTINATION-kind tests clone kinds1..4 into the
DESTINATION parameter slot; this differs from the separately documented kind3
source-writeback bug in copy-dispatcher5FE30. Kind5 remains shallow. Owned-name
and owned-parameter mirrors retain their copied source pointers and are not
refreshed after cloning. No NULL allocation guard or alias fix is added.

Six complete-source signed/formal-ID/late-invalid-label/explicit-growth-zero
experiments failed to recover the original419-byte shape; the readable398-byte
implementation is retained. Cleanup emits240 versus246 bytes after retaining
its second capacity read. Register allocation, operand scheduling and control
block placement remain unfinished, rather than missing symbol correspondences.
All ranges and comparisons remain strict.

## Release and fixed-angle leaves

Release60720 suppresses NULL and calls the actual Gfx_FreeBytes wrapper. Its
redundant call boundary is preserved rather than folded into raw free.

Sine60780 masks phase withFFF3FFFF and shifts right18 to form a BYTE offset
into existing4096-DWORD table51BB60. The mask makes that offset four-byte aligned;
it is not a direct array index. Cosine607A0 first adds unsigned40000000 (a wrapped
quarter turn), then uses the identical mask/shift/read. Both preserve the exact
original arithmetic shape, no new table or approximation. Source numeric data
and the separately matched x87 sine initializer remain unchanged.

## Fresh validation scope

The focused comparison rebuilds both complete production units and compares all79
functions, including every prior reconstructed function in those units. A fresh
object-bound supplemental probe runs20 actual graphics source functions with
only malloc/free service models, complete instruction guards and no original
code fallback. It repairs15 authenticated internal switch HIGHLOW references,
including both complete generated tables. All864 cases agree in fixture bytes,
ordered fixture accesses, fault locations, service calls and callee arguments;
225 cases fault and272 have independent oracles. The oracles check deletion,
return IDs, unchanged owned mirrors, kind3 destination cloning, shallow kind5,
retained secondary records and the leaked buffer's copied/zeroed contents.
Callbacks exercise live table reloads and kind transitions. All tested x87 states
and normal cdecl preservation agree. Full general-register/flags/IP states differ
in316 cases; these remain explicit limitations.

A second fresh probe executes the two actual lookup COMDATs across all4096 table
indices, both low20-bit extremes and both functions:16384 cases. An independent
modular-phase oracle checks results and the single exact DWORD read. Complete
GPR/flags/IP states agree. The table fixture uses distinct synthetic DWORDs, not
copied instructions or a claim to execute the game sine initializer. Neither
probe certifies native heap behavior, x87 exception handling, SEH or the game.
Strict fresh comparisons, full workflow, regression audits and the actual-index
gate determine matching claims and synchronize SQLite plus both dashboards.
Production linking, the separate LISA region blocker, original layout and exact
executable equality remain unfinished.

The [reviewed C cleanup](../ports/resource-names.md) preserves the leaked replacement allocation and independently tests which slot is freed.
