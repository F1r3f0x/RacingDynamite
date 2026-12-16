# Windows graphics-resource chunk loader

The loader now has a complete assembly-free C producer under the behavioral
workflow. See [current behavior, ABI and verification limits](../ports/chunk-resource-loader.md).
The matching trials and assembly exception below are historical. The actual
original CALL is at `0x461d08`; `0x461d07` is its preceding push.

Existing owner chunk_input gains complete loader68170/337 and eight fixed
loader-state spans. The standard target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original source filename is unknown. Preflight receipts are
build/chunk-resource-loader-preflight.log and -types-preflight.log.
Identity-first read-only evidence is retained in build/chunk-resource-state-
ghidra.json and build/chunk-resource-members-ghidra.json: complete loader337,
parser2125, sole direct caller61BA0/448, real descriptor/append dependencies,
all eight state spans and raw xref windows. No original ranges, hashes, assets,
compiler/profile or comparison policy change.

## Structure return and fixed records

The earlier void/no-semantic-return annotation was incorrect. At461D07 the caller
passes a local result address as the first physical argument; after461D08 it
pops20 bytes, moves EAX to ESI and REP MOVSD-copies five DWORDs from that returned
address at461D14..1B. Loader682B1 loads the first physical argument into EAX,
uses it as EDI and copies five DWORDs before RET. The pinned C structure-return
experiment reproduces this EAX/hidden-output convention and complete337-byte
extent. The source interface returns GfxImageResourceListsView by value, with
four public cdecl arguments: cursor, prefix and two options. Its hidden output
pointer precedes those arguments. No speculative no-return interface is retained.
The caller61BA0 remains unsourced; its jump table and all448 bytes are preserved
as evidence, with the table decoded separately from instructions.

Original fields and static backing recovered by this loader are:

| Symbol | VA | Bytes | Evidence |
| --- | --- | ---: | --- |
| g_chunkResourceLists | 5204E0 | 20 | five reset cells and five-DWORD return copy |
| g_chunkResourceCounts | 5255A0 | 20 | five reset cells; live named/secondary/primitive/image counts |
| g_chunkOmitSecondary | 525BF0 | 4 | initial zero and option-dependent1; parser reads |
| g_chunkResourcePrefix | 525694 | 4 | physical prefix argument publication; parser consumes |
| g_chunkResourceLinks | 52556C | 4 | temporary list head reset/reload and parser traversal |
| g_chunkResourceAppendLink | 5255C8 | 4 | &head publication and actual parser next-link writes |
| g_chunkPrimitiveScratch | 5256B8 | 60 | kind7 initialization, kind1 parameters and owned-field release |
| g_chunkPointScratch | 525640 | 60 | kind2 initialization, kind3 parameters and owned-field release |

All176 bytes lie in the authenticated PE loader-zero range, with separate exact
COMMON definitions. The descriptor views end at parameters56..59; real bounded
constructors/cloners/releases operate on that60-byte field record, while their
36-byte parameter blocks and larger buffers remain separate heap allocations.
Parser loads of those parameter pointers at5256F0/525678 are authenticated.
No mesh/input/heap capacity, surrounding static allocation or final PE zero-fill
layout is inferred. Temporary nodes are the parser's actual calloc(12,1) records,
identifier0/resource4/next8; their entire list is freed after resource terminators.
Existing texture nodes/cells, cursor/stack state and assertions remain unchanged.

Consumer headers expose field declarations identical to the existing private
GfxImageResourceListsView/CountsView and GfxPrimitiveDescriptorView definitions.
An attempted promotion of those exact definitions into headers regressed old
matches5F770 (61 to69 bytes) and603E0 (five differing bytes in74). It is retained
in build/chunk-resource-type-move-rejected and rejected. graphics_resources.c is
restored byte-for-byte; its private declarations and all established production
bodies remain intact. The new consumer views are audited against those actual
definitions, with no duplicate runtime backing or helper function.

## Complete source producer

Ten complete correct-ABI C builds in build/chunk-resource-return-candidates and
build/chunk-resource-schedule-candidates produce337/358 or327/331-byte bodies;
none matches. The direct structure return has82 differing bytes, and moving the
texture-head snapshot retains68. Actual locals, array views and instruction-free
barriers do not recover the native schedule. Initial void-interface335-byte
experiments and an invalid local syntax experiment remain diagnostic only, not
accepted behavior-preserving producers. This does not exhaust all possible C.

The adopted documented symbolic assembly exception is retained in
build/chunk-resource-native-final-candidates. It compiles the same complete
production unit and compares all337 bytes and every verified operand. Real typed
entry/field offsets and a24-byte hidden-output frame assertion describe the two
saved registers and physical argument slots; array indexes in inline assembly
are byte offsets, with their four-byte offset derived from sizeof(uint32_t).
No copied instruction blob, padding, stub, function split or comparison exception
is used. All seven previous chunk instruction/reference tuples are preserved.

The loader retains every reset and argument-read stage, signed/nonzero option
logic, texture identifier clearing through live next links, kind7 then kind2
initialization, parser call, point then primitive release, and four literal-zero
terminator appends in named/image/primitive/secondary order. Temporary next is
captured before real free; neither temporary list cell is cleared afterward.
The final five-DWORD REP copy is live and forward according to incoming DF; no
extra CLD, overlap snapshot, option normalization, allocation guard or cycle limit
is added. EAX returns the hidden output address, including a changed live stack
slot supplied by a child fixture. Opaque/reserved fields retain their actual
uninterpreted values and ownership.

## Validation scope and remaining work

Fresh /tmp/probe-chunk-resource-loader.py receipts bind the complete production
object, manifest and probe hashes. The source lane executes only the real337-byte
source loader, with no original-code fallback. Descriptor initialization, missing
parser, descriptor release, finite append and CRT free are five explicit entry
models. They deliberately exercise child mutations and do not certify the real
dependencies. Full per-instruction GP/EIP/flags/x87, ordered native access/fault and
all shared/private/stack final bytes compare. Independent reset, callback-order
and normal result/state oracles include option branches, zero/multiple texture
and temporary nodes, child mutations, output aliases, DF and unaligned buffers,
plus instruction-stage access guards. Cycle observations are bounded prefixes,
not successful termination. Real parser, allocator, graphics and game execution
remain unverified. Current counts are established by actual saved receipts and
the full completion/actual-index rebuild, never this prose alone.

This reconstructs one whole loader and its fixed state while preserving every
established match. Parser68300 remains a real undefined production dependency,
with no success stub or original-code substitute. This adds that missing parser
definition to the prior11 unresolved link prerequisites; a fully sourced loader
is not a completed parser, successful link, original layout or exact executable.
SQLite history, inventory, SQL and both dashboards are updated through the normal
completion/export workflow; native game/release certification remains unfinished.


The fresh focused probe records403 paired cases:254 returns,147 native faults
(including138 instruction-stage guards) and two bounded cycle prefixes. All86
instruction starts execute.403 independent callback-order,348 reset and254 normal
final-state/result oracles pass over3561 explicit modeled child entries. Nine
ordinary invalid-output/DF-return cases also fault; they are not successful calls.
The first genuine full run is retained; a second completion binds these recorded
scope/count details and the current dependency metadata. No old behavioral receipt
or inferred success substitutes for the new complete object.


Parser68300 now has complete ordinary-C source, recorded separately in
windows_chunk_resource_parser_matching.md. Its2097-byte switch producer remains
different from the full2125-byte original, including the private frame; prior
unsourced/dependency descriptions above are historical. Actual source parser,
chunk helpers and _ftol execute in the fresh scoped probe, with explicit graphics/
allocation models and retained machine differences. No earlier behavioral result
or loader-only model establishes a matched parser or full game execution.
