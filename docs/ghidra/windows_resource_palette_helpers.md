# Windows resource palette helpers

The [resource cube initializer and palette search in production C](../ports/resource-cube.md) has a behavioral review. The matching trials and source status below are historical.

Existing owner `graphics_resources`,complete production
`decomp/src/graphics_resources.c`. Source roots63B00/112,63B70/66 and63BC0/154;
semantic names are BuildResourceColorCube,InitResourceSquares and
FindNearestResourceColor with the Gfx_ prefix. Historical names are unknown.
Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Evidence and state

Identity-first discard-only Ghidra reads in
`build/resource-palette-helpers-ghidra.json` and independent PE authentication
cover3348 returned bytes:complete functions,callers,the four-byte initialized
zero pointer at4BACEC and the observed2396-byte zero span51AEB4..51B810.
The direct call chain is45E79F->63B00,63B07->63B70 and63B3B->63BC0.
The complete284-byte outer caller5E760 remains unsourced. It conditionally
allocates65536 bytes and builds this32768-entry cube before its resource/render
work. No rendering reachability or full caller reconstruction is claimed.

Seven original pointer-cell references occur at63B76,63B80,63B91,63B9B,
63BE5,63C0B and63C28. The initializer's immediate center is51B360; indices0..299
are written positively and mirrored after a real readback. Thus observed index
range[-299,299] spans599 DWORDs,beginning51AEB4. The typed extern records only
that observed span,not original allocation bounds. One new code-free canonical
zero label binds it; existing690 labels and all backing bytes remain intact.
One ordinary source pointer initialized to zero binds4BACEC,whose original
file-backed bytes are authenticated. There is no duplicated table backing,
precomputed square table,helper model or guessed global address.

## Behavior and compiler evidence

The ordinary C cube builder calls the real initializer and nearest search for
red,green,blue coordinates0,8,...,248 in that nesting order. It writes32768 bytes
forward,incrementing the output cursor before each call and writing through its
previous address afterward. The helper receives three cdecl arguments:RGB DWORD
triplet,palette bytes and the previous output slot. The third argument is never
consumed. All three arguments and12-byte cleanup remain. A two-argument diagnostic
was rejected; the well-sequenced C form stores then increments its private pointer
and compiles to the native112-byte schedule. No unsequenced C pointer expression
is retained. Other correct C ordering forms are retained as experiments.

The initializer skips all table writes when the cell already equals the center,
so corrupted entries are not repaired on that path. Otherwise it publishes the
center before the first store,then repeatedly reloads the live root,stores i*i,
reloads and reads that positive entry,and mirrors through the same loaded root.
EAX is center on the skipped path and89401 after initialization. Signed i runs
0..299. Initial C emits65 bytes with a different mirror register assignment;
six additional complete-owner forms remain65..71 bytes or differ35 bytes at66.
The symbolic66-byte exception preserves publication,readback and fault state.

The search performs256 forward RGB palette candidates. It reloads target red and
the table root each iteration and reloads green/blue and their roots only after
signed staged pruning succeeds. Addition and subtraction wrap as native DWORDs;
strict signed comparisons preserve first-winner ties and nonmetric/custom-table
quirks. Its12-byte checked private frame holds a cursor,threshold7F000000 and
index. Before the cursor is first written,the original reads that uninitialized
word into EAX as the no-winner fallback. It does not substitute a sentinel or
threshold. Its third argument is untouched,even when inaccessible.

Initial ordinary C emits154 bytes differing only in three reversed comparison/
branch encodings,six bytes total. Five alternate C conditions/threshold forms
remain different;the signed-subtraction trial also changes overflow behavior and
is rejected. A narrow symbolic-comparison trial changes the frame to16 bytes
and is rejected. The complete154-byte symbolic exception retains the exact12-byte
frame,uninitialized read,all original branches and live reloads. It contains no
original instruction-byte arrays,emit directives,padding or manual address bytes.
All complete extents remain strict;no comparator,profile,old assertion,header or
original range is weakened.

## Required validation and limits

Focused comparisons must match all332 new function bytes and retain every793
prior function match. Full workflow and the normal actual-index gate recompile
all121 complete code owners and four numeric producers,validate the691-label
zero region and synchronize DB,SQL,inventory and both dashboards. The source-order
recipe adds only the three authenticated regions. Existing code/data/import/
private-binding/layout audits remain required for the fresh production link.

The source-native observer retains all earlier16780967 cases and24 terminal
fault scenarios. New cases check repeated initialization and skip behavior,
nonvolatile registers and DF,1024 independent brute-force nearest searches,
64 signed/overflow/custom-table searches,four explicit no-winner/tie cases and
two complete32768-entry cubes. A controlled caller stack word checks the original
uninitialized fallback without initializing production storage. Seven separate
terminal faults check target red/green/blue,palette red,the table read,the first
initializer store and the first cube output store,at authenticated relative PCs.
No production function is replaced. These tests execute source-built code and
its actual dependencies;they do not execute the original or the complete game.

Different/unreviewed bodies,outer resource callers,original absolute placement,
remaining metadata,two clean identical builds,native game acceptance and exact
executable equality remain unfinished. Relocation-aware function matching and
recovered relative backing are separate from whole-executable equality.
