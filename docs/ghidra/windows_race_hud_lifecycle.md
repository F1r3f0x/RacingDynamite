# Authentic Windows HUD handle initialization and release

Native follow-up: [real heap, handle pool and original-picture packing](windows_hud_native.md)
now validates three initializer and six release calls. The modeled contract
below remains separate; rendering and whole-game execution are still open.

Target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Preferred base is VA `0x00400000`; RVA excludes that base. Ghidra's active
authentic program is a user-provided assumption, not an automated identity
check. Local PE bytes/FPO records independently authenticate both bodies.

| Reconstruction name | RVA / VA | Bytes | SHA256 | FPO tail |
| --- | --- | ---: | --- | --- |
| Race_InitHudAssets | 0x1E990 /0x0041E990 | 2574 | f375c4a24a933fca7575252548f3ab9db1f15b60515872bb62f86a84e08ebe81 | locals8, args0, flags5135 |
| Race_ReleaseHudAssets | 0x20990 /0x00420990 | 467 | aa266cc220ff05d4e2eb8f58844013119aaf75f16510b851a2c6bbe5374a6770 | locals0, args0, flags776 |

Both take no stack arguments, return through plain RET and preserve EBX/ESI/
EDI/EBP. Zero arguments do not distinguish cdecl/stdcall, and their incidental
EAX/flags are not a recovered public return contract. C exposes void functions.
Original compiler/optimization/translation-unit filenames remain unknown.
Modern GCC i386/C89 and LLD are provisional behavioral-validation tools.

The initializer's complete extent ends with RET at VA41F39D. It has27 static
direct calls: one to actual `Race_SelectHudLayout` at41F3A0 and26 to actual
`Gfx_HandleOpDispatch` at456D40. Loops produce98 dispatch requests. Its observed
incoming call is418C83. Release ends at420B62, with20 static direct calls,
all to456D40; loops produce97 requests. Its observed caller is42089B.
Ghidra currently labels release `Sound_FreeAllSounds` and its caller
`Track_LoadBinaryCache`. Those legacy semantic labels are not Windows source
provenance. The authenticated release body issues graphics requests with a NULL
descriptor; it does not call an audio routine. Do not delete a DOS function
solely because it shares that Ghidra label.

## Shared storage and dependencies

The existing direct race module owns these HUD handle views. Existing
`g_raceHudAssetHandles[49]` at VA5285E0 is reused: initialization writes indices
0..16 and29..48, leaving17..28 untouched. Existing `g_pCreditIconSprite` at
VA5287E8 is shared with pause/results consumers; no duplicate cell is created.
The new groups are bounded views, not a recovered original aggregate layout:

| VA | Words | View/role established by instructions |
| --- | ---: | --- |
| 5286F4 | 6 | System-picture result/play-again handles |
| 52870C | 12 | 3-by-4 system-picture extraction grid |
| 52873C | 10 | 2-by-5 small extraction grid |
| 528764 | 12 | 3-by-4 main-asset extraction grid |
| 528794 | 1 | System-picture panel |
| 528798 | 3 | Secondary-picture panels |
| 5287B8..5287E4 | 12 | Four three-handle groups from alternate picture source |
| 5287EC /5287F0 /5287F4 | 1 each | Tall, wide-mode tall, and marker descriptors |
| 60166C | 1 | Alternate picture pointer, separate from601660/601670 |

Picture pointers `g_pSysGfxPic` at54F998 and `g_pSysG2Pic` at553088 remain
resource-owned. Existing compact/standard/wide descriptor and coordinate tables,
selected source/pitch fields and credit-icon storage are reused. Windows
instruction offsets independently establish DWORD/pointer32 storage and the
32-byte descriptor view; original packing directives are not inferred.

Ghidra xrefs link5285E0 to `HUD_RenderPlayerElements`,5286F4 to result/play-again
renderers, and5287E8 to pause/results renderers and release. These bounded
consumer references support HUD ownership; individual artwork meanings remain
opaque where only source rectangles are known. All original assets stay intact.

## Behavior retained

Initialization selects picture/table/pitch state from the incoming layout0/1/2,
then calls the real layout selector, then issues graphics requests with NULL
input handles. The first37 match the resolution refresh's descriptor groups,
but initialization retains all37 returned handles. Subsequent groups include
the system grids, fixed-pitch main-asset grids, tall/panel/credit descriptors,
secondary panels and four alternate groups. Address calculations wrap at32 bits;
descriptor words0 and3 remain uninitialized as in the original. Fields1,2,4..7
are the compared request interface.

An extra original call after alternate group1 repeats its last descriptor and
stores return91 at5287D0. The next group immediately overwrites that cell with
return92. This extra request is preserved; no leak fix or invented success path
is introduced. Original-only modeled-dispatch observations in all three valid
layouts find98 requests and97 retained distinct handles. These observations are
not actual allocations or reconstructed/native parity.

Release issues97 `(NULL, handle)` requests in the original order, including the
different ordering of the two extraction grids. It leaves every stored handle
pointer intact and ignores dispatcher returns. Under a nonmutating boundary,
repeated release submits the same pointers again. The real backend can mutate
pointed-to handle records; this function does not clear the pointer globals.
The overwritten initialization return91 is never passed to release.

## Real contract and limits

`uv run python tools/verify_race.py` compiles the complete production race
translation unit as strict32-bit C89. The lifecycle contract compares complete
original/C init requests, all shared/new handle words, untouched holes, actual
layout-selector effects, preserved registers/stack and both release passes.
The selector table at563C80 is BSS in the untouched image and is populated by
scene initializer RVA1B470. The fixture supplies the independently recovered
24-word runtime table from actual execution of original instructions at
VA41B5CE..41B668. This155-byte fragment has SHA256
`46ebcc9a008939fba494b4c6cb97820a6531586a32f5edfbb68fe9c8f6925bde`.
Its stores are compared in full, including a32-byte sentinel tail that must
remain unchanged. The production selector's static table represents that prerequisite. Equivalent
scene-initialization timing is not certified by this lifecycle contract.
The earlier synthetic fourth selector row is removed. Selector1F3A0 and
initializer1E990 use ADAPTED/DEV-010 for the remaining preinitialized-table
boundary; release20990 does not depend on it. Indices beyond the initialized
24-word window are not covered by the component contract.
Distinct, NULL, mixed and wrapped returned-handle fixtures make missed stores
observable. The existing refresh and other race contracts remain included.
The shared verification driver must include both new real routine contracts.

`Gfx_HandleOpDispatch` is an explicit request/return boundary. Actual image
allocation, pixel packing/rendering, handle-pool behavior, native lifecycle,
race-loading callers and complete game execution remain separate validation.
There is no instruction equality or original toolchain claim. Analysis labels,
source annotations and this contract description do not manufacture passing
results: metadata is promoted only after actual original/C verification.

Focused verification passed618 actual original/C roots:12 initialization,
24 release (including repeated calls),24 selector and the existing race
contracts. The original scene-initializer fragment executes separately and
proves the24-word prerequisite without certifying the complete1B470 body.
The removed eight selector cases depended on an invented fourth row; they
are not retained as authentic coverage. Full shared validation and commit gates
are required for the completed feature; native HUD/resource behavior remains open.

## Layout publication and live descriptor inputs

The initializers at RVAs 0x1e990 and 0x1f410 select compact, standard and
wide layouts with three successive tests. Values outside 0..2 leave the
selected state intact. In the refresh routine, the compact selection writes
base A (VA 0x563bdc) and base B (0x563bd8) from one source read. It then
publishes the rectangle and coordinate tables, row pitch (0x5285cc), tile
pitch (0x563bf8) and secondary base (0x563d50). The wide path uses separate
sources for A and B. The coordinate pointer immediates at 0x41f440 and
0x41f48d are 0x497c28 and 0x497c98. Initialization repeats those selections
before calling Race_SelectHudLayout. Its later system-sheet requests read
0x54f998 at 0x41ee68 and 0x553088 at 0x41f154.

The first refresh request reads the table pointer twice (0x41f500 and
0x41f533). The next four requests each read the current table and pitch
after the preceding graphics call. The nine- and three-request loops do so
on every iteration. The four-request strip and final grid reload individual
table pointers while computing their pixel addresses. Source base pointers
also remain live. The original refresh routine writes both descriptor offsets
to zero for the nine-request loop and retains them in the following
three-request loop. Initialization writes zeros in both loops. Neither
routine initializes descriptor words 0 and 3 here.

The source now publishes only the selected mode and reads live inputs at
those dispatch boundaries. Complete function comparisons still measure the
original instruction schedules and extents independently.

All five selected base/pitch cells and both system-sheet pointer cells are
original four-byte loader-zero data. Game_InitFonts stores the file-loader
results at VAs 0x418142 and 0x41816f. The zero-region recipe supplies those
seven addresses to the complete translation units, including the resource
producer and both HUD consumers.
