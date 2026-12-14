# Native LISA raster initializer interfaces

The assembly and byte comparisons here describe the archived implementation.
The [current C port](windows_rasterizer_initialization.md#dimensions-and-perspective-tables-in-the-c-port)
carries the saved inputs through both wrappers and the complete list.

Owners are lisa (the complete lisa3d.c unit) and menu (the complete menu.c unit).
Scope: tables4F070/121; width steps4F1E4,51730,5498C, each23; reciprocal address
50684,52EBC, each15; workspace4FF20,52010, each56; cdecl bridges3E6A0,2BE0,
each27. The136-byte dispatch callback52770 and149-byte perspective callback53C33
retain their differing bodies and existing declarations. The actual callback
interface has no stack arguments. No region is trimmed or combined.

Identity-first readonly Ghidra reads are retained in
build/lisa-init-schedule-ghidra.json and build/lisa-init-native-ghidra.json,
authenticating SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Raw full extents are independently decoded against the pinned original. Both
27-byte bridges load EAX width, EBX height, ESI opaque mode from their caller's
stack, preserving EBX/ESI, call4F070 and always return1. The dispatcher saves all
GPRs, rejects signed width>1400 or height>600, publishes dimensions, constructs
15002 unsigned reciprocal words, calls the nine-entry table, and writes600 row
multiples with wrapped32-bit addition. Negative dimensions remain accepted.

The callbacks receive EAX/EBX/ESI, without pushed arguments. Around each actual
call the dispatcher preserves EAX, EBX, ESI and EDI, not a fabricated C frame.
The outer PUSHAD restores all registers except the documented EAX result0/-1.
Width-step leaves preserve ECX and EAX while storing wrapped width+1 and1-width.
Reciprocal leaves use ECX for the runtime relocated table address shifted right2;
they preserve EAX. Workspace callbacks load/test their actual shared guard in EAX,
allocate7208 then2408 bytes with real cdecl malloc calls, publish each returned
pointer and set the guard1 even when allocation fails. No cleanup or retry is added.

Assembly exception: the explicit native entry registers, preserved registers,
stack frames and live EAX/ECX exit state are not ordinary C argument/result
contracts. The previous complete C units emitted stack-argument width loads,
EAX-based reciprocal leaves and CMP-memory workspace guards. Symbolic assembly
expresses the actual interface and complete original schedule with semantic
constants and compiler relocations. The bridge remains an ordinary C ABI entry.
There are no opcode arrays, emit directives, original-code patches, new padding,
compiler fallback or comparison exceptions. Existing layout assertions remain.

## Evidenced global correspondences

| C/COFF symbol | Original VA | Complete operand evidence |
| --- | --- | --- |
|_g_lisaRasterizerWidth|49CA3C|4F070+17, DWORD publication|
|_g_lisaRasterizerHeight|49CA40|4F070+23, DWORD publication|
|_g_lisaReciprocalTable|49D3A8|4F070+29;50684+1;52EBC+1|
|_g_lisaRasterizerCallbacks|4ABE6C|4F070+64; nine authenticated pointers and null|
|_g_lisaRowOffsets|49CA44|4F070+89;600 complete DWORD writes|
|_g_lisaWidthStepsA|4B3CD6|51730+6 and+17 with addends0/4|
|_g_lisaWidthStepsB|4BA41C|5498C+6 and+17 with addends0/4|
|_g_lisaWidthStepsC|4AFD80|4F1E4+6 and+17 with addends0/4|
|_g_lisaReciprocalTableAddressA|4AFDEC|50684+10, DWORD publication|
|_g_lisaReciprocalTableAddressB|4B630C|52EBC+10, DWORD publication|

The existing canonical C definitions remain the storage owners. The40-byte
callback table is semantic function-pointer data, not instruction bytes. Its nine
original entries are451730,45498C,450684,452EBC,44FF20,452770,452010,44F1E4,
453C33, followed by a null. These correspondences do not qualify final absolute
production layout or complete raster execution.

## Remaining boundaries

The perspective callback, continuation-token dispatch callback and LISA row-region
blocker remain unfinished. Native interface recovery does not certify those bodies,
rendering, original code/data placement, complete game execution or EXE equality.
The inverse-trig7-byte entry investigation remains cross-COMDAT short-jump limited;
memmove still lacks an accepted symbolic producer for both inline tables.

## Focused comparisons and observations

The focused complete two-owner build cbbdf5d1b9784673b528d5c2a1c3f241 matches all
ten complete regions,386 bytes, with every actual reference. Existing matches in
both owners remain matches. The existing formal declaration names describe semantic register inputs only;
these are address-only private interfaces. Ordinary callers use the two actual
cdecl adapters. Removing those unused declaration parameters caused three foreign
compiler-context regressions in the full gate; retaining them preserves the
pinned compiler context without adding any arguments, frame or runtime operation.
No C expression calls the private dispatcher or callback table.

The paired observer /tmp/probe-lisa-init-native.py records157 cases:152 returns
and five protected-memory/fetch faults,359561 independent scalar/table/register
oracles and54 modeled allocator calls. It executes every instruction start in all
ten complete functions. Source code comes only from their complete compiler
COMDATs; there is no original-code fallback. The common table fixture contains
bounded subsets of the seven matched callbacks. The two differing callbacks are
excluded, and malloc is an explicit cdecl allocation boundary model, including
null returns and volatile register clobbers. This proves that bounded component
scope, not the actual nine-callback closure or real allocation behavior.

The separate required native observer /tmp/native-lisa-init.py links all complete
production code owners, real shared-zero/SEH support and the original import
libraries with /NODEFAULTLIB. Its own process entry initializes the actual source
CRT heap, invokes all three entries across signed bounds/overflow values under
12 masked x87 control modes, and checks the real nine-callback table. Independent
integer/rational oracles cover every reciprocal/row word, step fields, binary32
perspective values, register/stack/DF preservation, CW restoration and actual
workspace allocation/reuse. The dispatch callback's1..8 source tokens are checked
as its existing source behavior, without claiming original code-address equality.
Unique source/object/link/run logs and result hashes remain under
build/lisa-init-native/. Fresh full and actual-index receipts bind current inputs;
the focused artifacts above are historical after the documentation freeze.

## Workspace C feasibility and rejected adoption

The workspace-only assembly rationale above is superseded by the evidence-backed
no-argument, raw-word-return C candidate at4FF20 and52010. Both complete
56-byte bodies match locally, and their natural zero-parameter FPO records agree
with the original. Full preservation rejects other-owner regressions, so the
protected assembly references remain in production and no C recovery is claimed.
A previous void-C scheduling failure did not establish an assembly
requirement. No historical source return type or language is inferred. The other
private register-input entries keep their existing implementations and separate
recovery debt. See [the complete-owner controls and ABI evidence](windows_lisa_workspace_c.md).

The current b75f886 production inventory has all ten complete initializers matched,
including136-byte Dispatch and149-byte PerspectiveTables. References above to
differing callbacks or source tokens belong to the historical experiments, not
the current production bodies. The [debug-record recipe](windows_lisa_initializer_debug_absence.md)
authenticates seven original FPO absences and the three zero-parameter native
records without changing protected code or claiming C/C++ recovery.
