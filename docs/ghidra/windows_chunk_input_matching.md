# Native memory chunk input

The later [C behavioral review of the tail predicate](../ports/chunk-remaining.md) covers live link reads, wrapped ends and a native nested-texture parser call.

Declared new complete owner: chunk_input, six previously unsourced adjacent
functions68B50/82,68BB0/73,68C00/62,68C40/16,68C50/15,68C60/15. Original
source filename is unknown; no existing production unit is split.

Identity-first read-only whole function/data reads and all direct references are
retained in build/buffer-reader-ghidra.json. Authenticated original SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The six helpers share cursor52560C and head525BEC, each an original loader-zero
DWORD. Source uses independently placeable uninitialized COMMON cells with C
static zero initialization, without a guessed aggregate or input capacity.

Enter follows links to the last null slot, calls real calloc(12,1), publishes
the result before initialization, captures the header start, clears next, reads
ID16 and length32 and returns AX. Leave finds the tail's owning link, computes
wrapped start+length, publishes cursor, reloads the link for free and clears the
captured link after free. Remaining compares wrapped tail end with cursor as an
unsigned relation; null head returns0. Cycles, invalid links, overflow, unchecked
allocation failure and missing input bounds remain unchanged.

Scalar reads load WORD/DWORD/binary32 at the live cursor, then increment the live
shared cursor2/4/4, returning AX/EAX/ST0. WORD's upper EAX bits are incidental
pointer bits and are included in machine-state observations. No source-lane
original-code fallback, copied instruction payload, padding, guessed address,
comparison relaxation or platform/compiler fallback is used. Two assertion
groups bind the12-byte calloc node, field homes0/4/8 and all consumed widths.

The future complete68170 loader and68300 parser use these helpers; chunk header
construction and stack management establish ownership. Their code remains
unsourced. Production dependencies remain real reconstructed calloc/free.
Focused/full comparisons, fresh execution/data/history/export audits, all tests
and the normal staged gate must establish current claims. Source compilation or
bounded routine behavior alone does not certify original parser/game execution,
complete linking/layout or whole executable equality.

## Initial C reconstruction (ff516b9)

The pinned complete production unit produces four relocation-aware matches:
Enter82 bytes and the three scalar readers16/15/15 bytes (128 total). Leave is
72 versus73 bytes: its final pointer/end register allocation uses the shorter
accumulator global store. HasRemaining is65 versus62 bytes: the compiler emits
MOV/ADC Boolean formation instead of XOR/SETA. Both remain different; no ranges,
comparison rules or established code are changed to hide these differences.

Fresh paired execution of the complete six original/source helpers covers855
cases:505 returns,350 memory faults and195 independent normal-result/state
oracles. Every instruction start in both lanes is reached (85 each). Inputs
include scalar alignment0..3, zero/sign/infinity/quiet/signaling-NaN patterns,
unmapped input, cursor write protection, mutation of the live cursor during an
input read, stacks of0..4 nodes, wrapped lengths, null allocation, node write
protection and a free callback mutating shared state. Enter calls the real reader
bodies in each lane. Only authenticated calloc/free boundaries are modeled;
production code uses real CRT dependencies. Ordered shared-memory accesses,
fault access, data, semantic return, FP state and preserved ABI agree. Volatile
scratch registers, code locations and temporary stack contents are excluded for
the differing routines; this is not full machine-state equality or exhaustive
behavioral proof. Probe and manifest/object hashes are retained with fresh build
artifacts as chunk-input-paired.json. Parser execution, real heap integration,
complete linking/layout and exact executable equality remain unfinished.

The full queue builds100 complete translation units and reports584 matches,
460 differences and one blocker among1045 reconstructed functions. All580 prior
matches are preserved; the six new functions add four matches and two differences.
The existing disjoint Lisa perspective mapping blocker remains unresolved.


## Whole stack-helper producer refinement

Affected ownership remains chunk_input: whole Leave68BB0/73 and
HasRemaining68C00/62; the other four complete routines, both COMMON cells and
all existing node/width assertions are preserved. Fresh identity-first reads
in build/chunk-stack-refinement-ghidra.json authenticate both bodies, all nine
Leave calls and all16 HasRemaining calls with48-byte caller windows. None of
the target identity, original extents/ranges/fingerprints or callee/global
correspondences changes.

Twenty-five fresh complete-unit ordinary-C candidates are retained under
build/chunk-stack-c-candidates. Leave's three consumed-word types and three
forms of live free-pointer binding all retain72 bytes. Eight return forms and
eight typed assignment/increment result forms for HasRemaining emit65..72 bytes
(the uint8 return cast emits66). None matches. These finite experiments do not
claim that no C spelling could ever produce the original allocation; they
establish a reproducible limitation of the tested source producer.

Two documented native assembly exceptions now express the complete operations
with named globals, real free, ordinary mnemonics and local control-flow labels.
Field displacements derive from offsetof on the existing checked12-byte node;
no node/global storage or public ABI changes. Leave retains the original EAX
node/ECX end allocation, cursor publication before the live owning-link reload,
cached-link clear after free and pre-push head comparison. HasRemaining retains
zeroed EAX, EDX end, unsigned CMP/SETA and the original final flags/registers.
There are no instruction-byte blobs, emit directives, padding, fallbacks,
original-code calls or comparison changes. This is an intentional exception
to the default C producer, not a claim about the original source language.

Focused strict comparison now matches all six whole functions (263 bytes).
Fresh paired execution covers1860 cases:1085 returns,655 memory faults and120
bounded cyclic prefixes, with195 independent normal-state/result oracles.
Every native/source instruction start is reached (85 each). Beyond the initial
cases, it covers scalar input aliases of cursor/head, unreadable head, protected
stack, invalid next links, self/head cycles, owning-link mutation during cursor
publication and during free, four incoming flag/control-word settings, varied
x87 TOP and prior register contents. Real scalar callees execute in both lanes;
only calloc/free boundaries are modeled. Full instruction-step GPR/EIP/EFLAGS,
final stack/globals/data, ordered memory/fault observations, x87 registers and
x87 environment agree. Cycle cases compare2000-instruction prefixes and do not
prove termination. Fresh hashes and coverage are retained as
chunk-stack-full-state.json alongside each checked manifest. No complete parser,
real heap integration or native game execution is claimed.

The full100-unit queue must preserve all584 established matches. Expected scope
is two additional relocation-aware function matches, no new reconstruction or
resolved mapping blocker. Whole-executable equality, the disjoint Lisa mapping,
11 unresolved production-link symbols and original executable layout remain
unfinished; completion and the actual-index gate still rebuild all units and
refresh the authoritative database and both dashboards.

## Texture-list ownership and cleanup follow-up

Ownership remains chunk_input. Fresh preflight covers adjacent loader68170/337
and cleanup682D0/48; the actual production addition is only complete cleanup48
and its two initialized pointer cells. Identity-first read-only evidence is in
build/chunk-loader-ghidra.json, build/chunk-parser-state-ghidra.json and
build/chunk-texture-state-ghidra.json. Complete337/48/2125-byte loader/cleanup/
parser reads and original caller windows authenticate the instruction evidence.
Ghidra has no analysis function at682D0, so its decompile request returns
FUNCTION_NOT_FOUND and its xref query has no items; neither is evidence that the
original48-byte region is absent or dead. Its existing inventory extent, full
raw decode from PUSH ESI/PUSH EDI through RET, two actual free calls and following
parser boundary remain strict. The loader's one direct caller is461D08; cleanup
has no authenticated direct caller. No speculative caller or original symbol name
is introduced.

The complete parser at68300 establishes actual texture-node allocation at684D1/
684D3/684D5: calloc(36,1). It writes name0, identifier4, resource8, five binary32
parameters12..28 and next32 (LEA EBP,[EAX+32] then store0). At6870F it reads the
append link;68714 publishes the node through that captured link and68716 advances
the append link to the node's real next field. The two original initialized
pointer cells are head4BAF14=0 and append4BAF18=&head. The latter has an original
HIGHLOW relocation. They receive distinct typed source definitions and verified
symbol bindings; no enclosing aggregate, zero-fill arena, input capacity or
neighboring unknown allocation is inferred. The header's36-byte node assertion
preserves those actual field offsets. Existing cursor/head COMMON cells and all
old assertions are unchanged.

Three complete pinned VC4.2/O2/Gy/Z7 C forms (current/next declaration orders and
volatile node reads) all match48 bytes in build/chunk-texture-candidates. Adopted
ordinary C preserves the first head snapshot, optional name free, live next read
AFTER name free, captured next BEFORE node free and the native loop/epilogue.
It deliberately leaves both head and append link unchanged, even dangling after
a nonempty cleanup. There is no cycle check, head reset, duplicate/name-alias
suppression, guessed return result or allocator substitute in production.
No assembly exception, padding, source split, compiler change or comparison
relaxation is needed. All six old chunk instruction/reference tuples survive.

The fresh /tmp/probe-chunk-texture.py receipt binds the actual manifest, complete
production object and probe hashes.263 paired cases include241 returns,16 native
instruction-access faults and six bounded cycle observations; all21 instruction
starts execute. Full per-step GP/EIP/flags and x87 state, ordered accesses/faults
and all shared/private/stack final bytes agree.263 independent ownership-callback
order oracles and241 independent complete final-memory oracles pass, with1235
explicit modeled free entries. Cases cover null/1..5-node lists, null/alternating/
owned-name-equals-node names, unaligned nodes/stacks, DF, live next mutation during
name free, next mutation during node free after capture, and child mutations of
both global cells. The free model does not actually free heap memory; repeated
same-pointer calls and cycle observations cannot certify real CRT allocator
behavior. Real free/heap integration, full loader/parser and game execution remain
unverified. No source-lane original-code fallback is used.

Loader68170 and parser68300 are recorded as analyzed, with no production source
or matching claim. Loader clears five result/count words, seeds cursor/context,
clears old texture IDs, initializes kind7/kind2 descriptors, parses, releases owned
fields, appends four zero resource terminators, frees temporary12-byte links and
REP MOVSD-copies five output words. Parser handles1000/3000/3100/4000/4100/4200/
5000/5100 chunk families with actual cursor/stack operations and graphics calls.
Canonical result/count cells5204E0..5204F0 /5255A0..5255B0, option525BF0,
context525694, temporary list52556C/5255C8 and descriptor state525640/5256B8
still require complete source ownership/extent review. Borrowed descriptor/output
accesses alone do not prove allocation capacity; none is guessed to source the
loader or satisfy linking. The already reconstructed chunk helpers are real
future dependencies, not a completed parser claim.

Full completion and actual-index gates must protect all600 prior matches, run the
required tests/fidelity/data/history/export checks and publish current SQLite,
SQL, inventory and both dashboards. The new matching scope is one complete48-byte
function and two semantic initialized pointer cells, not linked-image equality.
The disjoint Lisa mapping,11 unresolved production-link definitions, original
layout, remaining functions and exact executable reconstruction remain unfinished.


Ghidra's head xrefs include a propagated WRITE at468714. The actual operand is
[EAX], with EAX freshly read from append4BAF18 at46870F; it is not a literal head
write, and later appends target node.next. The audit records this analysis
reference without using it as a new address/storage proof. Exact raw initialized
cells, native calloc/field stores and the indirect publication instructions above
establish the two pointer owners independently. The first real full result is
retained; a second full run binds this clarified evidence and current exports.

The next complete loader68170/337 and its fixed state are reconstructed in
windows_chunk_resource_loader_matching.md. Original caller461D08 consumes a
20-byte structure result through EAX, correcting the earlier void/no-semantic-
return analysis. Parser68300 remains unsourced; the actual production link
retains its missing definition. Earlier loader/parser analysis is historical,
not a claim that the new loader or its modeled children execute the real parser.


Parser68300 now has complete ordinary-C source, recorded separately in
windows_chunk_resource_parser_matching.md. Its2097-byte switch producer remains
different from the full2125-byte original, including the private frame; prior
unsourced/dependency descriptions above are historical. Actual source parser,
chunk helpers and _ftol execute in the fresh scoped probe, with explicit graphics/
allocation models and retained machine differences. No earlier behavioral result
or loader-only model establishes a matched parser or full game execution.
