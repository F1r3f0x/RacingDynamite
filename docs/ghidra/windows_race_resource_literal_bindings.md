# Race resource filename and load-error bindings

Owner: `decomp/src/race.c`. Affected consumers are `Race_LoadStage3` at
RVA `0x18C40`, `Race_LoadTrackAssets` at `0x18DD0` and `Race_LoadSavedSettings` at `0x19260`.
This batch adds eight missing pooled-literal address correspondences; it changes
no C statement, storage initializer, compiler flag, code region or comparison.
All three functions remain different in their complete comparisons.

## Original operands and storage

The authenticated Windows image SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra MCP inspection through the project-local launcher read all
386/1156/1080 bytes of the three consumers, their call/xref information,
180 bytes of original string storage at `0x4989FC` and the complete 655-byte
`Game_InitResources` caller at `0x417EA0`. The separate analysis project was
opened and discarded. Every one of these 3457 bytes agrees with the target.
The receipt is retained at `build/race-resource-binding-trial/ghidra-evidence.json`.

| Literal (including final NUL) | Original VA | Native operand VA | Native call VA |
|---|---|---|---|
| `LEVELS\%s%s.SRF` | `0x4989FC` | `0x418CCE` | `0x418CD3` |
| `LEVELS\%s%s.COL` | `0x498A94` | `0x418DE4` | `0x418DE9` |
| `LEVELS\%s%s.PAN` | `0x498A64` | `0x418E81` | `0x418E86` |
| `LEVELS\%s%s.PIC` | `0x498A54` | `0x418F40` | `0x418F45` |
| `LEVELS\%s%s.SHD` | `0x498A2C` | `0x418FEB` | `0x418FF0` |
| `LEVELS\%s%s.TAB` | `0x498A1C` | `0x4190B6` | `0x4190BB` |
| `LEVELS\%s%s.POS` | `0x498A0C` | `0x4191AC` | `0x4191B1` |
| `LOAD ERROR` followed by LF | `0x498AA4` | `0x4192D1` | `0x4192D5` |

Each native operand belongs to an immediate PUSH with an original HIGHLOW
fixup. The first seven calls are the real `sprintf` at `0x4695C0`, with the
format in its original argument position. The last calls the real `Log_Printf`
at `0x45B5C0` on the load-error path. Each entire NUL-terminated payload has one
occurrence in the authenticated file; the instruction and call evidence,
rather than uniqueness alone, establishes the address correspondence.

The seven filenames are sixteen bytes each; the error is twelve bytes. All
124 bytes agree with the complete corresponding string COMDATs in the pinned
complete race object. Each COMDAT defines its pooled symbol at offset zero and
has no relocations. `build/race-resource-binding-trial/bindings.json` records
the exact COFF names, initialized bytes, native instruction/operand/call
addresses, source reference offsets and authentic source-object hash. No
original instruction or initializer bytes are copied into production sources.

The standard `??_C@...` names encode the existing string contents. They are
bound explicitly in `decomp/matching.json`; they do not become extra data
producers or public aliases. Existing sources already emit these exact literals.
The link retains its existing string contributions. This batch does not claim
original absolute placement or the complete layout of the surrounding strings.

## Remaining work and rejected trials

The original/compiled extents remain 386/397, 1156/1174 and 1080/1055 bytes.
Length differences previously prevented the strict comparator from reaching
these unresolved operands. Adding the bindings does not bypass that check or
turn any of these routines into a match. The match baseline remains 1030,
with 122 differences and zero function-level blockers.

Independent complete-owner trials of `Lisa_FlattenDepthBuckets` at RVA `0x4B570`
remain at 106/107 bytes. Named locals, C initialization, an explicit frame-pointer
optimization pragma and a typed stack-field view do not reproduce the native
zero-displacement stack store. Named local forms address EBP instead of ESP and
are rejected; no instruction bytes or filler are inserted. The receipts are in
`build/depth-counter-trials/results.json` with fresh original evidence in
`build/depth-counter-trials/ghidra-evidence.json`. Production remains unchanged.

The placement loader at RVA `0x19A90` also remains 315/315 with eighteen
register-allocation bytes different. Declaration order, register keywords,
separate lifetimes, integer types, aggregate/array local forms, counter-expression
forms and redundant ordering barriers did not improve the complete comparison.
Alternate processor settings omit the two original scheduling NOPs; disabling
global optimization emits 408 bytes. These rejected trials are retained in
`build/placement-register-trials`, `build/placement-barrier-trials` and
`build/placement-shape-trials`. All 701 freshly inspected placement/caller bytes
agree with the target. The original C and its required allocation-store ordering
barriers remain unchanged. These experiments do not establish that every C
producer is impossible; independent reconstruction continues.

## Track loader, settings and track-name definition order

The original writable interval from VA `0x498A0C` through `0x498B77` contains 364 bytes. Nine filename or diagnostic literals occupy the first 164 bytes. The remaining 200 bytes hold 21 track names, display names and directories. The 30 string starts, terminating NULs and inter-string zero cells agree with the existing string correspondences. The original .reloc directory has 57 HIGHLOW operands pointing into this interval. Each belongs to a PUSH of a string start.

| Reader RVA | Operand count | Reader RVA | Operand count |
|---|---:|---|---:|
| `0x18DD0` | 12 | `0x19BD0` | 2 |
| `0x19260` | 2 | `0x19D10` | 16 |
| `0x198D0` | 21 | `0x1AC40` | 1 |
| `0x19A90` | 2 | `0x1F9B0` | 1 |

The race, PLC, HUD and sound owners share these addresses. In particular, the 27 pushes of the read-error format target a single string at `0x498A74`. The texture reader retains the original error paths that supply no string argument. Complete caller and data reads in two identity-checked Ghidra sessions agreed with the authenticated PE. Their records are in `build/race-loader-literal-order/ghidra` and `ghidra-additional` under that batch directory.

The complete race translation unit now defines the track loader, settings reader and name resolver in their original increasing code-RVA order. The track loader calls the display routine at RVA `0x18650` before its definition and needs its existing void signature declared at the call site. Each function body and each string initializer retains its existing spelling. VC4.2 emits the literal contributions for these three definitions in order. Within each function it emits the newly encountered strings in reverse use order. For example, the original PAN format precedes the shared read-error format, followed by the COL format. Reordering the complete definitions reproduces all 30 string positions relative to the first and every intervening zero, using the existing pooled data.

The preceding full source build emitted all the values and all 57 references. It placed the POS name at `0x49B518`, the read-error format at `0x49B4F8`, and the final directory at `0x49B4E0`. These positions broke the native sequence. The linked production check now reads the complete physical span, verifies all 30 mapped COFF symbols and compares the entire ordered sequence of relocated pushes for each of the eight readers. It also rejects references into string interiors and relocations overlapping the storage. Absolute placement, the preceding SRF name, and adjacency to the following PLC and mesh formats remain separate reconstruction work.

Moving only the name resolver, only the settings reader, or moving both later in the file changed existing register allocation. Sorting the whole startup block also changed the earlier display routine. Moving the three definitions together at the original source location of the name resolver preserves all 104 complete race function bodies and references, 99 frame records, every public symbol and the contents of every data contribution. Pinned `/TC /O2 /Gy /Z7 /G5` reproduces those results. Default processor and `/G4` each preserve 62 complete code-and-reference pairs relative to production and emit the same literal sequence. Unmodified `/TP` encounters the reconstructed math declarations. Including the SDK headers first reaches the naked screen-resolution return diagnostic C2202, with both natural and explicit game C linkage. The selected order explains the observed literal packing. Historical source filenames and frontend remain unknown.
