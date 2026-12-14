# Menu model parser schedule

## Reviewed record expansion

The [comparison](../../tests/menu_model_records/contract.py) follows both
parsers through allocation and each shared load and store. A null allocation
replaces the old output table and returns -1. The loader continues to the
following tag even on this failure. An allocation for zero records still
publishes its result.

* [li02](../../tracking/behavior/0x10230.json) expands six unsigned words
  and uses entry zero for a signed lookup index outside 0 through 30.
* [li03](../../tracking/behavior/0x10330.json) sign-extends only the first
  two coordinates, scales all six by 256 and uses two unchecked word indices.
  A synthetic in-place expansion overwrites the first index with 0xff00
  before it is read. The comparison checks the resulting lookup fault.

Both routines read the output pointer again for each store. The
[native loader](../../tests/menu_model_records/caller.c) parses both chunk
types with a real pool and a preceding sequence and model. The probes use
synthetic records. They do not cover all asset files or later rasterization.

## Reviewed descriptor parser

The [descriptor comparison](../../tests/menu_model_descriptors/contract.py)
checks the twelve-byte records emitted by RVA 0x10170. A model uses the most
recent sequence payload and signed byte length divided by four. A later
sequence replaces both fields. The parser reloads the output table at
each store and skips unrecognized tags. The loader can reject a tag
before this pass.

When a model appears first, its two sequence fields contain the same stale
stack word. Five distinct seeds reproduce this on direct entry. The Windows
loader calls Mem_Alloc at VA 0x00410142, then calls the parser at VA
0x0041015E. Its last allocation leaves 0x00410147 in the word below the
parser return address. The [native test](../../tests/menu_model_descriptors/caller.c)
checks the corresponding return site in the linked loader. Relocation
changes the address.

The [review](../../tracking/behavior/0x10170.json) relies on VC4.2 x86 cdecl
argument homes and the observed stack contents. These values need rechecking
if the caller, compiler or ABI changes. The tests cover a backward step,
a failed store and table redirection. They do not cover cyclic streams,
arbitrary stack overlap or later use of the stale fields.

## Historical schedule analysis

Owner menu,complete decomp/src/menu.c. Scope is123-byte descriptor parser
RVA10170,242-byte li02 parser10230 and270-byte li03 parser10330. Baseline
49b7d113 has853 relocation-aware matches,256 differences,zero blockers and
21 unreviewed entries. These scope/count facts are baseline observations.

Fresh identity-first discard-only Ghidra inspection in
build/menu-model-parsers-ghidra.log and independent PE authentication in
build/menu-model-parsers-authentication.json retain all635 original code bytes,
207 instructions,all three inventoried direct calls,complete original callees
and caller contexts. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Both child CALL instructions target raw Mem_Alloc45AE10,not Mem_Calloc45AFB0.
They publish the result before testing it and return-1 on NULL. Signed record
count truncates chunk size/16 toward zero. Successful allocations use wrapping
count*28 or count*32;nonpositive counts perform no record accesses. The li02
index is signed DWORD and clamped to0 only outside0..30. All li02 coordinate
words are unsigned. The first two li03 words are signed;the remaining four
coordinates and both lookup indices are unsigned. Coordinate shifts preserve
32-bit native results. Both parsers reload their global destination before every
store;original input-cursor advances and lookup read order remain observable.

The descriptor parser starts its two pre-li01 values from the same borrowed
uninitialized stack word. A leading li00 therefore copies that word into both
sequence fields;the prior C substituted NULL/0. Empty streams skip this read.
Later li01 chunks cache ptr+8 and signed size/4;unknown tags are skipped. Every
li00 destination pointer is reloaded before each of its three ordered stores.
No stream bound,allocation check,zeroing or input repair is added.

The two original pointer cells4C4C58/4 and4C4C64/4 lie inside the authenticated
loader-zero shared region. Existing typed extern declarations become canonical
views there,removing two independent zero initializers. They retain their exact
types and original field addresses;no individual heap capacity is inferred.

Ten complete-owner C diagnostics use the correct raw allocator with volatile
count/offset/cursor,prefix decrement and local optimization variants. None
matches either complete child. A documented symbolic assembly exception retains
the complete native read/register/fault schedule and uninitialized descriptor
behavior. No raw instruction data,manual displacement encoding,region trimming
or comparison relaxation is used. Focused and full comparisons now validate all three complete bodies. Relocation-aware
function identity does not establish native game acceptance or executable equality.

## Complete-owner context and storage audit

The selected source retains the existing local variable/type declarations without
initializers and adds six real scalar/view width checks at the complete owner's
end. These emit no runtime operations. All853 prior matches and all existing
layout assertions remain protected. Four existing private numeric names,values,
readonly offsets and all32 bytes remain unchanged. Seven private cheat-string
initializer names change only their compiler-generated S suffixes;their source
variable names and bytes remain unchanged,and target offsets follow the exact
source-backed deletion/alignment intervals described below.

The initial complete pass exposes one newly length-agreeing207-byte script-frame
body at C740 whose comparison requires the draw-buffer correspondence. Fresh
identity-first read-only allocation/render/free evidence independently authenticates
4BE81C:assets allocates FB41 bytes into this pointer,the frame publishes it into
both raster output fields,and shutdown frees it. The new binding uses these
original operations,not its suggestive source name or a rebuilt operand. The
existing shared-zero overlap gate requires this independently authenticated cell
to become a canonical typed view as well;its duplicate initializer is removed.
This establishes relative placement inside the existing shared region,not final
absolute executable placement.

Twenty-two already-different functions change compiler output while retaining
their entire C bodies. Their exact original/old/new extents are recorded in
build/menu-model-parsers-compiler-context.json. Expanded preflight and92 fresh
authenticated reads retain their complete original bytes,callees and52 inventoried
transfers. Primary parser decoding covers all207 actual instructions. Context
linear scans explicitly distinguish fallback data bytes and are not code-boundary
proofs. These context functions remain unfinished;length agreement is insufficient.

The former native model oracle initialized pre-li01 descriptor fields to zero.
The matching descriptor parser instead borrows the stack slot left by the final
real Mem_Alloc call. At this parent call site both fields contain the native
Menu_LoadModelChunks+167 return address. The observer now derives that expectation
from the independently authenticated parent CALL/stack geometry. The original
observer file remains immutable;one copied expectation changes,no fixture or
assertion is dropped. Direct descriptor fixtures separately seed and verify that
borrowed word across empty/leading/li01/unknown/multiple-record cases.

## Validated batch

The full queue records856 relocation-aware matches,253 differences,zero blockers
and21 unreviewed entries. All853 established matches are preserved. Three new
whole functions contribute635 unique code bytes,total203704. All1087 other
complete bodies outside the22 recorded compiler-context cases are unchanged,
including their verified references. All1112 complete bodies remain linked and
independently checked,with122 code owners,126 complete translation units,four
numeric producers,five metadata objects and114 original imports. No new runtime
helper,producer or metadata object is introduced. All349 tests pass.

All732 existing canonical zero labels remain,with three new pointer views,total
735. Duplicate initialized words at original menu contribution offsets1692 and
2056/2060 are removed. Four old natural alignment zeros at1764 disappear when
the following descriptor aligns at1760 instead of1768. These independently
checked source/compiler intervals shrink initialized data by16 bytes:12 owned
zero bytes plus four alignment bytes. All other data bytes/targets follow the
exact deltas;no original image address or allocation capacity is inferred.

The original six-function model group is now validated as a complete1120-byte
relative prefix:397-byte loader,123-byte descriptor parser,28/25-byte capacity
leaves,and242/270-byte record parsers,with3/5/4/7/14/2 natural linker CC gaps.
All1085 code bytes and35 gap bytes match after independently verified relocation.
The next10440 entry remains different. The prior1664-byte defaults/scene/texture/
shade prefix and all earlier layout constraints remain,including unresolved
LISA gaps11/15/1/3. Canonical pointer-cell adjacency is independently checked.

New source-native checks pass888 cases:384 direct descriptor calls,384 real-heap
record-parser calls,96 full-hierarchy failures and24 complete mixed-parent calls.
Independent word/field/lookup oracles check sign extension,unsigned65535 indices,
signed li02 clamping,zero/short/negative-short sizes,multiple records,real pool
bookkeeping,unchanged inputs,stack/nonvolatile registers,DF and physical x87.
All12 masked precision/rounding modes and empty/seeded stacks are exercised.
Descriptor and full-hierarchy cases exercise both DF values;real heap cases use
DF0. Full allocation hierarchies are explicit input fixtures with readable native
lookahead words,not simulated allocator functions or injected operating-system
heap failures. Zero-sized allocation leaks remain and are cleaned only after
observing the original record result. All real production helpers execute.

The cumulative suite passes17303125 normal cases and750 retained terminal
scenarios. New parser cases do not establish arbitrary malformed or cyclic
streams,allocation failure at every instruction,unmasked x87 traps or complete
game execution. The22 compiler-context functions remain different;original
absolute placement,complete metadata,two clean identical executables and native
game acceptance remain unfinished. Tracking and both dashboards are exported
together;the final receipt binds the actual staged/hook objects and fresh
production-link/layout/native artifacts.

### Unchanged-source compiler-context extents

| RVA | Function | Original | Prior rebuilt | Current rebuilt |
|---|---|---:|---:|---:|
|0xc740|Menu_RenderScriptPlayerFrame|207|209|207|
|0x129d0|Menu_BuildSpatialGrid|373|391|390|
|0x11960|Menu_DrawWidgetElement|419|419|410|
|0x12d70|Menu_EmitSpatialTreeNodeTriangles|585|498|498|
|0x12b50|Menu_PopulateSpatialGridCell|477|489|504|
|0x127c0|Menu_SaveSpatialGrid|524|544|544|
|0x133d0|Menu_DrawHUDText|259|291|257|
|0x160b0|Menu_FindTrackSplineNode|267|272|273|
|0x15ee0|Menu_ComputeTrackCentroid|447|426|427|
|0x10440|Menu_BuildScriptFrameCommands|1241|761|761|
|0x11640|Menu_TransitionPage|792|810|817|
|0x10af0|Menu_DrawPageWidgets|556|565|565|
|0x10d80|Menu_ProcessControls|1940|1832|1836|
|0x9610|Menu_ProcessPageKey|2272|1963|1963|
|0x4a60|Menu_InitConfiguration|19362|19211|19212|
|0xc5a0|Menu_DrawCarModel|370|450|449|
|0xd7a0|Menu_ReceiveRaceState|2289|2315|2315|
|0xe0a0|Menu_SendRaceState|1514|1552|1552|
|0xd3d0|Menu_WaitForLoadReady|492|487|487|
|0xb820|Menu_DrawPageBackground|2481|1998|1998|
|0x9fb0|Menu_DrawPageFrame|6127|6414|6408|
|0xcec0|Menu_NetworkLobbyTick|818|821|821|
