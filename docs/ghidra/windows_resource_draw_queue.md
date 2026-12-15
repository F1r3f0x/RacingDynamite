# Windows resource draw queue

Owner:existing complete graphics_resources translation unit,
`decomp/src/graphics_resources.c`. Roots5F020/1,5F390/66 and5F3E0/166.
Semantic names are Gfx_ResourceDrawNoop,Gfx_ResetResourceDrawQueue and
Gfx_FlushResourceDrawQueue;historical names are unknown. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Evidence and backing

Identity-first discard-only Ghidra reads and independent PE checks are retained
in build/resource-draw-queue-ghidra.json and its authentication report. All534
returned bytes agree:the233 root bytes,284-byte caller5E760 and15-byte real
DrawListDispatch with two alignment bytes. Direct calls45E80F,45E814 and45E86F
bind the three roots. The outer caller remains unsourced. No rendering pipeline
or complete outer-call reconstruction is claimed.

Ten typed canonical zero labels bind directly observed instruction operands:

|View|Original VA|Observed meaning|
|---|---|---|
|g_resourceDrawSentinel|51FB60|two-word next/index link|
|g_resourceDrawBuckets|51FEAC|1024 pointer slots|
|g_resourceDrawCount|51FE44|reset DWORD|
|g_resourceDrawVertexCursor|51FE28|reset pointer|
|g_resourceDrawNodeCursor|5203C8|reset pointer|
|g_resourceDrawState|520390|reset DWORD|
|g_resourceDrawVertexBase|51FE90|cursor target only|
|g_resourceDrawNodeBase|51FCF8|cursor target only|
|g_resourceDrawStream|51FCE0|unbounded output-word view|
|g_resourceDrawPacketWords|51FD18|unbounded live source-word view|

The stream/packet/arena declarations are incomplete arrays,not guessed allocation
capacities. Bucket and sentinel extents follow the actual loop/field accesses.
The1024 pointers span existing resource controls,packing buckets,audio mixer cells,
lightmap vertices and chunk-resource views. Stream writes also overlap packet
storage and other scratch views. One existing canonical backing preserves these
relationships;no independent arrays replace overlapping storage. All691 earlier
labels and backing bytes remain;the recipe adds ten section-relative labels.

## Native behavior and source decisions

The empty companion's complete original is a single RET. Its ordinary empty C
body preserves registers,flags and DF;it is an authenticated routine rather than
a substitute for missing implementation. The reset also matches in ordinary C.
Pinned CL recognizes its pointer fill and emits the original REP STOSD,including
incoming DF. It clears two sentinel words,performs1024 stores,restores EDI,then
publishes count zero,vertex/node cursors and state zero in original order. With
DF1,the fill runs backward and overwrites the sentinel as in the original.

Flush allocates56 private bytes and saves ESI/EDI. A checked64-byte frame view
includes those saves,a coordinate pointer,a stream pointer,two zero fields and
ten coordinate words. Only coordinate word0 is initialized;the remaining nine
stay untouched. It scans buckets1023 down to0,stops each chain when the current
node's next word is zero,and copies four source words per node. Each source index
is reloaded independently. The source index is a DWORD-word index,not a packed
record index. Next roots,packet words,output/packet overlap and unchecked faults
remain live. It appends one zero word and dispatches only when the postincremented
word count exceeds2. The call uses the real Gfx_DrawListDispatch at456D10.

Initial flush C emits169 bytes. Six complete-owner pointer/count/output forms
remain165..170 bytes and change registers,stack and live-copy scheduling. The
symbolic166-byte exception expresses the original operations with checked frame,
link and DWORD offsets. Symbol-first indexed inline-assembler expressions are
required:register-first expressions silently lost the index and produced156
bytes;that candidate and an invalid OFFSET spelling are rejected. No original
instruction-byte arrays,emit directives,padding,guessed addresses,range changes
or comparator/profile/assertion weakening is used. The two ordinary C roots keep
their complete1/66-byte matches.

## Required validation and limits

Focused comparison must preserve all796 prior matches and match all233 new bytes.
Full completion and the normal actual-index staged gate compile all121 code owners
and four numeric producers,check the701-label shared zero region,and synchronize
SQLite,SQL,inventory and both dashboards. Only three authenticated source-order
regions are added. All prior code,data,import,private-binding and relative-layout
audits remain required in a fresh complete source production link.

Native checks retain all16782109 earlier cases and31 fault scenarios. New cases
cover complete flag/register preservation for the empty routine,forward/backward
reset with whole overlapping-span comparison,and empty/nonempty queue flushes.
Nonempty valid fixtures install the actual production sprite backend and use
zero first request words,so real DrawListDispatch,SpriteDrawListNative and the
real empty callback execute without drawing pixels. A separate live-memory oracle
checks descending buckets,linked nodes,word order and source/output feedback.
Seven terminal cases check partial reset writes,late post-EDI publication,node
and packet reads,output writes,next-link reads and an uninstalled backend call.
They check original relative PCs,private-frame fields and untouched tail words.
No production helper is replaced;uninstalled-dispatch failure is not rendering
acceptance. These probes execute source-built code,not the original or full game.

Different/unreviewed functions,outer resource logic,original absolute placement,
remaining metadata,two clean identical builds,native game acceptance and exact
executable equality remain unfinished. Complete relocation-aware function matches
and preserved scratch relationships do not establish whole-file equality.

The [reviewed C flush](../ports/resource-scene.md) compares live packet index reloads, source/output overlap and the final terminator. A native fixture captures the production list dispatch.
