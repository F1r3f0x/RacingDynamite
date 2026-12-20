# Windows rasterizer initialization dependency analysis

## Dimensions and perspective tables in the C port

Both the [menu entry](../../decomp/src/menu.c) and the [race entry](../../decomp/src/lisa3d.c)
return one even when the inner initializer rejects a width above 1400 or
a height above 600. These signed comparisons accept negative dimensions.
Both entries now forward the three saved values as ordinary C arguments.
All nine callbacks share that interface. The writable list remains adjacent
to the raster command table and stops at the first null pointer.

The [table comparison](../../tests/raster_tables/setup_tables.py) follows
the original caller through the register interface and compares the C
arguments at the same boundaries. It checks the full sequence of 15,002
reciprocal writes, list reads and calls, and 600 row offsets. A test callback
changes the next slot and overwrites the global width. The new slot runs,
but subsequent callbacks and row offsets still use the initial width.
The three width pairs store width plus one and one minus width with 32-bit
wrap. Positive overflow at the callback boundary requires a direct probe
because the outer initializer rejects that width.

The perspective callback temporarily selects single precision. The renderer
shares raw control words with later drawing code, so converting just the
floating results would miss observable state. The [precision comparison](../../tests/raster_tables/precision.py)
checks the saved words, ordered scratch accesses, descending table writes,
index zero, scale and precision restoration. It runs the locked VC4.2 CRT
conversion routines and compares their code with the Windows original.
The [native driver](../../tests/raster_tables/caller.c) checks all combinations
of three precision settings, four rounding modes and both infinity settings.
It exercises the race entry from scene setup and calls the menu entry directly.

These checks cover masked x87 operation with ordinary precision settings.
They exclude pending unmasked exceptions, reserved precision encoding,
asynchronous changes to other control bits and arbitrary third-party table
entries. The emulator treats control bit 6 as fixed high as on the native
CPU. Saved memory words are checked without masking. The CRT uses a waiting
query and the original uses a non-waiting save. No equivalence under pending
traps is claimed.

## Reviewed startup callbacks

The [Windows callbacks](../../decomp/src/lisa3d.c) at slots 2 through 6
(zero based) take no input from the saved dimensions or mode. The original
caller saves its width, height, mode and list cursor around the indirect call.
It discards the callback result. The two address callbacks publish the relocated
reciprocal table address in DWORD units.

The first workspace callback asks for 7208 and 2408 bytes in order. It
publishes each pointer immediately, then sets the shared guard even if one
or both allocations returned null. In the [normal list](../../decomp/metadata/lisa_command_tables.c)
dispatch and the second workspace callback see that guard and skip allocation.
They can both allocate if entered first. A later initialization with a set
guard cannot repair a missing buffer. Dispatch still rewrites the four tail
and four alignment targets and preserves the four intervening words.

The [comparison](../../tests/raster_init/callbacks.py) replays the original
bridge and private list with the selected entry replaced, including controlled
allocation failures, repeated entries and noncanonical guards. The
[native check](../../tests/raster_init/caller.c) uses real allocation, then
changes the writable list in the test process to exercise normally skipped
paths. These checks cover startup state through the return to the bridge.
They do not establish safe rendering after allocation failure or qualify
the span loop. The remaining initialization checks are described above.

The current [opaque rows](windows_lisa_opaque_spans.md) still jump to eight
internal instruction addresses. The linked check verifies the continuation
offsets against that consumer with its data relocations resolved. Revisit the
representation when the whole span loop and its callers move to C together.

## Historical reconstruction notes

> Byte-matching update (2026-11-06): the current [VC4.2 foundation recovery](windows_lisa_vc42_foundations.md) uses documented x87 instruction blocks for the affected calculations. The complete LISA unit remains blocked by its retained precision guard. Modern-compiler execution results below are historical and do not validate the current source or establish byte matches.
> The earlier analysis-stage restriction on handwritten assembly below is historical; current documented exceptions follow AGENTS.md and the active reconstruction goal.

## Native opaque-span continuation integration, 2026-10-20

The literal dispatch-address defect described below is now replaced by the
complete consumer at RVA0x559A8 and C89 internal continuation selections.
The twelve-word table and all eight authenticated roles remain table-driven;
four gaps remain untouched, and uninitialized zero still faults. Initializer
0x52770 is ADAPTED under DEV-009. Current rasterizer tests normalize only the
verified label/selection representation. See
[body, exact access order and actual native validation](windows_lisa_opaque_spans.md).
The older control-mode correction and its bounded FP evidence remain valid;
complete geometry/scene/game validation remains open.


## Control-mode correction and actual validation, 2026-10-20

The later implementation commit8e38620 hard-coded saved CW037f and did not
select24-bit precision. Its original default-only test missed this difference.
The actual pre-fix test at input077f reproduces saved-word differences077f/037f
and temporary-word differences047f/007f. The production C89 function now uses
real `_control87` calls to query, select PC24 and restore the caller precision;
DEV-008 documents abstract-to-canonical raw control encoding and limits.
Width leaves use explicit unsigned wrapping for the original 32-bit results.
DEV-007 documents private register inputs adapted into C parameters.

The focused real verifier exercises all12 canonical masked precision/round modes
through the complete perspective body and both real initializer roots. It checks
restored CW, empty x87 stack, return/stack, applicable nonvolatile registers,
all normalized callback identities and state bytes. Signed extremes extend the
width/accepted-negative-dimension cases. The control API and malloc are explicit
modeled boundaries here, not native API evidence.

The native lifecycle probe additionally executes12 paired rasterizer FP cases
using actual original cdecl wrapper402BE0 (which masks leaf errors with return1)
and the rebuilt initializer (return0 on these accepted dimensions). Original
relocated PE30000000 executes real original CRT heap/malloc; the production DLL
is forced away from preferred10000000 and uses actual system CRT `_control87`.
All six FP fields (both CW words, scratch, scale and both17-entry arrays) compare
byte-for-byte; caller control mode is unchanged. Native lifecycle36/36/72 pairs
remain covered. The new native result for RVA0x53C33 proves these FP field/control
observations through its caller, not an isolated register-ABI entry equivalence.

Current dispatch implementation still writes original-image code addresses.
Those are unusable native rebuilt continuation pointers, despite default-base
state comparison passing. This feature does not claim dispatch relocation or
rendering parity. Next reconstruct the full original textured-span consumer at
VA4559A8 (preliminary entry; extent still to authenticate) and its internal
continuations, replacing literal addresses with real C operations before
certifying executable rendering. Do not promote the initializer tests into game
startup/menu/render/input/audio/race acceptance or instruction equality.
Reserved precision01/noncanonical CW bits, unmasked exceptions, FPSW/nonempty
stack, asynchronous reentry and native induced allocation failures remain open.
The original compiler is unresolved; GCC16.2/LLD are provisional validation tools.


## Target and scope

Analysis on 2026-10-19 uses the authentic standard Windows IGN_WIN.EXE,
SHA256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base0x400000. Addresses below are VA unless explicitly called RVA.
The user reports this target active in Ghidra. HTTP MCP responds; that is not
an automated loaded-program fingerprint. Local fingerprint verification passes.
Local instructions, direct callers, relocated callback entries and initialized
bytes establish the findings. Ghidra guessed signatures/names are not evidence
of ABI. This feature is analysis only: no implementation or new execution result.

## Boundaries and provenance

| RVA | Proposed semantic name | Bytes | SHA256 |
| --- | --- | ---: | --- |
|0x4F070|Lisa_InitRasterizerTables|121|c7271e8c8013c7f263c67bfbfa4962bcceb32942cf41a1a7d3d5c66065963941|
|0x51730|Lisa_InitRasterizerWidthStepsA|23|dafc1a2512e89e3bbea7b96ce6e8262ffc91603e1ae306e079fcc4ad55860c57|
|0x5498C|Lisa_InitRasterizerWidthStepsB|23|3dcdd025743bac6f595dea7caa74aa9366a17c128a73a1560b1b9deb0a45b638|
|0x50684|Lisa_InitRasterizerReciprocalAddressA|15|8f7cfd0868763c30930a16d0551f1018f47d27651b1d78f037fba7e0d276ff5d|
|0x52EBC|Lisa_InitRasterizerReciprocalAddressB|15|5d5d5c74146b451d0441d0462184a20629cd1669e57b3d3ac79e8d26188769c0|
|0x4FF20|Lisa_InitRasterizerWorkspacePrimary|56|b3907b76c374cd99b39d2348368744697eb7a43ee49ad266f8f29fc127fc0443|
|0x52770|Lisa_InitRasterizerDispatch|136|599ba4ca933573ab0bee330c4223d963755be35819db434119eb12a52d116142|
|0x52010|Lisa_InitRasterizerWorkspaceSecondary|56|bb1db25b8e6241f248ba828b20c8fab1f042f23f54ccc616bae85c7ed5ee5e9c|
|0x4F1E4|Lisa_InitRasterizerWidthStepsC|23|0c24794c06df84664444295c4dd53ee93c9e3dfe0acdc1bcc90bad444e8750f4|
|0x53C33|Lisa_InitRasterizerPerspectiveTables|149|39bf3f4da500dc1d262f4e48a98823156e422532425920a18ac2a6ca8f0abe7f|

The first, width, reciprocal and perspective entries are absent from the
FPO-seeded store and need explicit candidate import. The two56-byte routines
and136-byte routine have matching FPO extents. The initializer's complete CFG
contains the finite unsigned division loop, callback loop and600-word row loop;
its success RET is44F0E1 and rejection RET44F0E8. No branch exits its121-byte
interval. Distinct entry44F0E9 has independent direct callers43803D/40C72D and
begins a new PUSHAD. Thus the boundary is independently supported, not merely
inferred from its next label. Each23/15/149-byte callback has a straight-line or
internal-loop CFG ending exactly at its RET; the56/136-byte branches converge
on their final RET. No tail branch or fallthrough joins the next routine.

## Callers and leaf ABI

The verified27-byte cdecl Menu_InitRasterizer at402BE0 passes stack parameters
into EAX(width), EBX(height), ESI(mode), calls44F070 at402BEE and then returns1
unconditionally. The independent27-byte wrapper at43E6A0 has the same instruction
semantics, call at43E6AE and RET43E6BA. Its relative call displacement differs
with its location. Its independently hashed27-byte FPO extent is
`d8f59ea6172881449acd8aec910aeb5eaee078c7f9640b569ba3197ce3cbe952`.
Ghidra's inherited Audio_LoadAssets name at43E6A0 contradicts these instructions;
use proposed Lisa_InitRasterizerBridge, not an audio contract.

44F070 uses PUSHAD/POPAD and returns EAX0 or-1. All other integer registers are
preserved on a normal return. Signed width>1400 or height>600 rejects before
state writes; zero and negative dimensions are accepted. No mode branch occurs
in this leaf or these nine callbacks. Do not infer mode use from its name.
The callback loop preserves EAX/EBX/ESI/EDI around each indirect call; pushes are
preservation, not proof of cdecl parameters. ECX/EDX may be clobbered between
callbacks but restored by the leaf's outer POPAD. Ghidra's fastcall ECX/EDX and
64-bit result are incorrect. Future production C must explicitly adapt the
private register interfaces; no handwritten assembly is authorized.

## Exact initialized state and callbacks

Accepted dimensions write width49CA3C/height49CA40, then fill15002 DWORDs at
49D3A8 with unsigned `(65536 / divisor) - 1`, divisors1..15002 inclusive.
The null-terminated table4ABE6C contains, in order,451730,45498C,450684,452EBC,
44FF20,452770,452010,44F1E4,453C33;4ABE90 is zero. Every nonnull table slot has
a HIGHLOW relocation. After callbacks,600 DWORDs at49CA44 receive i*width with
32-bit wrap, i0..599, independent of accepted height. Adjacent bounds are
consistent:49CA44+600*4=49D3A4, before reciprocal storage49D3A8.

Width callbacks preserve ECX and store wrapping width+1 /1-width respectively:
451730 ->4B3CD6/4B3CDA;45498C ->4BA41C/4BA420;
44F1E4 ->4AFD80/4AFD84. These slots start as zero in file-backed data, even
where adjacent dispatch tables have unaligned pointer entries. Their ultimate
consumer semantics remain unclassified; no invented struct packing is implied.
450684/452EBC load49D3A8, shift its address right2, and publish that encoded
address at4AFDEC/4B630C, respectively; they clobber ECX. Relocated execution
must derive the value from the actual runtime table address, not a fixed number.

44FF20 and452010 share the guard4B3CE4. If zero, each calls original malloc469400
with7208 then2408 bytes, stores pointers63B51C/63B518 and sets guard1. There
is no allocation failure check or rollback. 452770 has the same guarded prefix
and always installs eight internal code addresses:
63B520=455A89,63B524=455A6C,63B528=455A7E,63B52C=455A72,
63B540=455A36,63B544=455A02,63B548=455A1E,63B54C=455A11.
These are code labels; callable C signatures are unestablished. Under the actual
callback order only44FF20 allocates initially. Guard and shared pointers start
zero (guard file-backed, pointers loader-zeroed). Nonzero guard skips both
allocations, including after prior malloc failures. Cleanup ownership and full
consumers remain to recover; no absent cleanup is invented.

453C33 saves the raw x87 control word at4B6334, clears only precision bits8..9
into4B6336 and FLDCW selects24-bit precision while retaining rounding/masks.
For i16 down to1 it writes single precision1/i at4B6448+4*i and integer
15*(16-i) at4B6498+4*i. Both index0 entries become zero. It leaves integer
scratch4B6328=4096, stores single4096 at4B6318 and restores the original CW.
It does not explicitly clear pending exceptions. Unmasked faults/nonempty x87
stack and status-word behavior need execution tests. Native replacement must
preserve this control/rounding sequence rather than assuming default FP mode.

## Ownership and next validation

Proposed owner is the existing Lisa subsystem for the initializer/callback
startup state, with direct C89 compilation and explicit renderer-consumer
interfaces when independently recovered. This analysis does not yet extend its
production manifest state or source. Original Windows source filename remains
unknown. Existing renderer state ownership must be reviewed before adding C
storage; no duplicated globals or borrowed DOS layouts are allowed.

Next implement the complete nine-callback closure, recover code-label consumer
interfaces, extend actual build/link/function contracts, and compare original
execution against production C across signed dimension boundaries, persistent
initialization, allocation failures, relocation bases and masked FP modes.
Native validation can enter the original cdecl wrapper to establish the real
register ABI without hand-written shims, but must observe leaf state because
both wrappers mask failure with return1. No native menu/frame/game acceptance
or compiler/instruction equality is established by this analysis.
