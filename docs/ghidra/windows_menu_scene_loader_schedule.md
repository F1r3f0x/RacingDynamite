# Menu scene loader schedules

Owner: menu, complete decomp/src/menu.c. Declared original regions are CA60/760
(scene initialization), CE00/133 (shade loader), FFE0/397 (model loader).
Target SHA256: 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline commit7904f14e records850 relocation-aware matches,259 differences,
zero blockers and21 unreviewed entries. Fresh receipt verification authenticates
all1486 baseline artifacts, including the current database and both dashboards.

Identity-first discard-only Ghidra inspection authenticates all three complete
regions, their inventoried direct callers and complete direct callees. Twenty
reads include full NUL-terminated bytes for both new path/name correspondences.
Original PUSH0040CE22 names492338, the25-byte writable levels\canada\canada.SHD
string. Original PUSH0040FFE6 names492AF0, the14-byte writable Script Player name.
Complete compiler string contributions, exact NUL bytes, writable non-code flags
and absence of relocations agree before associating their pooled public symbols.
No address comes from a rebuilt operand, historical annotation or guessed name.
See build/menu-scene-loader-addresses-authentication.json and
build/menu-scene-loader-path-correspondences.json.

The original shade row body begins at0040CE4D with MOVSX EAX,DL, then builds a
repeated byte and executes REP STOSD for64 DWORDs. The prior unsigned C byte cast
produced XOR EAX,EAX and MOV AL,DL, making the complete body134 bytes. An int8_t
cast retains the original signed promotion while memset still repeats exactly
the low byte. It also retains incoming DF, the first ascending byte ramp, the
live shade-pointer publications and the original source-built File_ReadAt call.
Strict complete comparisons qualify the result; extent agreement alone does not.

The model loader remains under complete-owner C investigation. Its original uses
a signed switch tree, cached allocation returns and a specific live-pool read
schedule. No diagnostic is adopted merely because it has the original length.
Scene initialization remains801/760 bytes and different until its entire region
passes the unchanged comparator. Original behavior, unchecked sizes, bugs,
canonical storage, headers, all established matches and layout assertions remain
required. Relative instruction/data correspondence is separate from exact image
layout, complete native game acceptance and executable equality.


The397-byte model loader restores the original raw Mem_Alloc calls at45AE10;
the old C reconstruction incorrectly called Mem_Calloc at45AFB0. Thirty-nine
complete-owner C trials test signed switch trees, cached return values, size/pool
reads, pointer types, declaration order and register hints. Correct-allocator
trials also run with all five state views canonicalized; they remain399/400 bytes,
using EBP for the stream and adding two address bytes. The adopted documented
assembly exception retains the ordinary C pooled-name/Mem_CreatePool expression,
then the original EBX stream, EBP table, live reads and all partial-error returns.
No original instruction bytes, substitute helpers, shortened ranges or padding
are emitted. Both complete133/397-byte functions pass the unchanged comparator.

Five original operands establish the80-byte typed state views at4C4C50/4,
4C4C5C/4,4C4C60/4,4C4C68/64,4C4CAC/4. Identical typed extern declarations replace
the duplicate zero definitions;all727 old canonical labels remain and the total
is732. The16-word sprite view ends exactly at the existing size-A cell4C4CA8,
then the second allocation pointer is4C4CAC. Li02/Li03 table pointer backing
remains separate and unfinished;no extra capacities or guessed aliases are added.

The adopted body uses a named four-save cdecl frame,three derived argument offsets
and the actual sprite-array size. Six real compile-time checks validate the32-byte
frame,20/24/28 argument offsets,64-byte sprite view and16 total bytes in its four
pointer views. They emit no runtime data or code. This type context retains every
other complete body and all existing compiler-private literal identities.

Intermediate body-only diagnostics renumbered four readonly numeric cells and
changed the CMP/Jcc spelling in the differing spatial-grid builder. Those forms
were rejected. Fresh original numeric reads confirmed their unchanged values and
addresses;the adopted named frame/views retain T28657/T28658/T28896/T28897,section9
offsets1112/1120/1360/1368,values0/.01/(1/60)/100 and VAs479140/479200/479278/479280.
The CDP verifier and all pre-existing address entries remain byte-for-byte intact.
No earlier match, unrelated instruction, comparison or layout assertion is weakened.


## Native and production-link evidence

Full rebuilds retain all850 prior relocation-aware matches and add two:852 matches,
257 differences,zero blockers and21 unreviewed entries. Unique matched code grows
by530 bytes to202309. All1110 other complete bodies and reference identities remain
unchanged. The initialized-data audit removes exactly the five zero views totaling
80 bytes from the menu contribution,86304 to86224;every retained byte,relocation
and public offset follows that exact deletion. All461 other non-code contributions,
headers,producer sources,flags,old addresses,all727 prior zero labels and every
pre-existing comparison/layout assertion remain intact. No verifier changes are
adopted. The existing canonical producer now exports732 labels.

The fresh production diagnostic links all122 complete owners,four numeric producers,
five code-free metadata objects,1112 complete bodies and114 imports. It validates
the full304-byte texture/shade prefix (145+15 natural CC+133+11 natural CC) and the
400-byte model prefix (397+3 natural CC). The following starts are independently
mapped;none of this alignment is synthesized or copied into source instructions.
All earlier strict layout checks remain,including unresolved LISA gaps11/15/1/3.

New native checks execute1104 production calls in a separately compiled observer
linked with all actual complete production objects and independently bound private
data. There are720 shade calls across12 masked x87 modes,empty/seeded stacks,five
real-source file cases (missing,empty,short,complete,oversized),three incoming
allocation alignments and both fill directions. Full262144-byte memory oracles
check read data,the ramp,all repeated rows and surrounding canaries. Source file
short-read stream leaks remain and are cleaned only by the observer after checks.

Each shade call is observed at the real File_ReadAt return using a hardware execute
breakpoint,without changing code or substituting a callee. Its original ESI/EDI,
stack,2000/2010/1 return and pointer publications are checked. In360 cases DF stays0;
in360 the observer sets DF1 at that point. The latter is a controlled post-file
fill test,not a claim that an incoming-DF1 whole-call file path succeeds. Wine's
debug-context restoration resets FIP/FOP/FDP metadata. Twenty-four independent
observer-only NOP/RET controls establish that effect for each x87 mode/stack seed;
all live x87 words and the exact expected post-debug metadata remain checked.
The initial observer wrongly expected0 rather than1 on successful File_ReadAt;
original/compiled callee evidence corrected the oracle before acceptance.

There are384 model calls across the same24 x87 states. Fixtures cover empty and
bounded sprite lists,the original next-source-word lookahead,overlapping sprite
inputs,LI00/LI01 streams and final records,unknown signed tags,partial state and
real pool exhaustion. Twenty-four pool-exhaustion calls retain incoming DF1.
Real Mem_CreatePool,Mem_Alloc,Mem_DestroyPool,CRT heap and model-parser dependencies
execute. The resulting pool allocation records independently check all requested
sizes and published pointers;zero-sized table leaks remain and are cleaned by the
observer after checks. Li02/Li03 bodies,arbitrary malformed streams and injected
allocation failure are outside these successful-call fixtures.

All340 tests pass. The cumulative native suite passes17302189 normal production
cases and750 terminal scenarios. DB history remains append-only;the database and
both dashboard exports are refreshed together through workflow completion and the
actual-index staged/commit gate. The final hash receipt binds committed inputs,
compiler outputs,production link/layout and native artifacts. Scene initialization
remains801/760 bytes and different;Li02/Li03 pointer backing and shade/tab adjacency
remain unfinished. These function matches and relative layouts do not establish
original absolute placement,complete metadata,two clean identical images,whole-game
native acceptance or exact executable equality.

## Current model-loader C review

The model-loader assembly exception above is superseded by a complete C body
with reviewed original/C, mutation and native scene-caller controls. The
401-byte compiled body preserves the raw allocation schedule and real
descriptor parser's preceding-allocation return-site fields. The original
397-byte sequence is a control, not a required compiler output.
[Current behavior and coverage limits](../ports/menu-model-loader.md).
