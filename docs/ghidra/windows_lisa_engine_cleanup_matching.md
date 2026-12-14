# LISA engine allocation cleanup and memory-touch views

Owner: `lisa`, complete `decomp/src/lisa3d.c`. Root RVA `0x46C30`,
`Lisa_FreeEngineMemory`, all 104 bytes. Authenticated target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

Identity-first discarded Ghidra reads in `build/lisa-cleanup-ghidra.json` and
`build/lisa-cleanup-data-ghidra.json` cover cleanup, its two direct callers,
engine initialization, scene rendering and the initialized iteration word.
Independent PE authentication and decoded instruction operands are retained in
`build/lisa-cleanup-authentication.json`, `build/lisa-cleanup-data-authentication.json`
and `build/lisa-cleanup-data-operands.json`. No instruction bytes enter source.

## Reviewed Windows behavior

[Lisa_FreeEngineMemory](../../tracking/behavior/0x46c30.json) releases
nonnull entries in increasing slot order. It refreshes the array and
signed count after freeing a child. A null slot retains both cached
values. If the first free switches the list and increases the count,
the walk continues at slot one of the replacement list. At the end it
frees the last cached list, even if a callback changed it to null.
An initially null list skips the frees but still resets renderer state.

The [comparison](../../tests/shutdown/contract.py) observes calls at
the boundary of the allocator, including changed and shortened lists
and selected invalid reads. The [native menu shutdown](../../tests/shutdown/caller.c)
uses two real allocations with a null slot between them. It checks the
five reset fields and release of the menu pool. These checks exclude
allocator internals, invalid frees, unbounded walks and later uses of
other engine pointers.

## Historical code producer

Eight complete-owner C variants of live entry caching, declaration order, signed
comparison direction, unsigned counter spelling and a reset scheduling barrier
all emit106 bytes versus104. The original caches the array in EAX and count in
ECX, uses ESI/EDI index/byte offset, compares count against index, and interleaves
register restoration with the five reset stores. The symbolic producer retains
that entire original schedule with ordinary symbolic calls/globals and labels.
There is no filler, original-byte directive, new guard or comparator change.

A NULL array skips all frees. A nonnull array with nonpositive signed count is
still freed. Each nonnull child is freed before reloading both live array/count;
a NULL child keeps the cached values. The final cached array is freed, even if
a preceding free-boundary mutation changed it to NULL. Only owned array/count,
touch word count, iteration and scene reset are published as 0/0/0/1/0.
Other published engine pointers remain dangling. Counts, aliases, leaked old
arrays and malformed walks receive no repairs or allocation bounds.

## Recovered state correspondence and canonical backing

The exact-size producer exposed two missing correspondences, rather than a code
mismatch. Original cleanup MOV at0x446C83 stores a DWORD at0x63C5B0, the existing
`g_lisaMemoryTouchWordCount`; MOV at0x446C88 stores1 at0x49C9BC, the existing
`g_lisaMemoryTouchIteration`. Initialization accesses the former at0x44692C/
0x44693B and later sites. Scene rendering reads it at0x4467C6 and accesses the
iteration at0x4467B6/0x4468A2/0x4468A8/0x4468B2. Original initialized bytes at
0x49C9BC are exactly the DWORD1, retained in the same source owner.

The same initializer and scene consumers independently bind the existing
`g_lisaMemoryTouchRegions` view at0x63B610: original operands0x4469AD/0x4469BA
and0x4467E9/0x446852 use that base;0x4467F0/0x446859 use base+4 and stride8.
The established named region type and500-element source view remain unchanged;
this is not an inferred original capacity or a new bound on unchecked indices.

Both the4000-byte view and its immediately following four-byte word counter
already lie inside the authenticated shared zero region. Their old standalone
4004 initialized zero bytes are replaced by exact typed externs and two relative
labels on that canonical backing. Preserve the existing view's overflow adjacency:
view+4000 is the word counter; the owned-array pointer remains32 bytes after it.
The original PE writable virtual-zero layout and numeric producer stay unchanged.
All674 prior labels remain, now676 total. No duplicate backing, invented capacity,
raw original-data initializer or new runtime code support is added. The iteration
and all other initialized fields keep their existing source definitions.
The compiler also removes four now-unneeded alignment zero bytes immediately
before the existing row-offset array. All remaining initialized bytes and
relative references agree after those two authenticated zero views and that
compiler alignment are excluded; the initializer DWORD1 and every other data
field are retained. No dummy alignment storage replaces the removed bytes.

The complete owner changes53 function/reference tuples: cleanup,50 other
unchanged-C already-differing bodies, and two name-only references at identical
section offsets (initializer numeric data and command-executor switch labels).
All other1034 tuples remain identical. The initializer and executor gain no match
claim. All759 prior matches and all headers, original assertions, profiles and
code ranges remain protected; the contextual different bodies stay unfinished.

## Validation scope

Full complete-unit comparisons, old-match preservation, staged rebuilding and
current database/dashboard exports remain required. The real production link
retains every complete source body and all114 original import lookups, plus the
adopted semantic metadata recipes. This adds104 unique matched code bytes;
relocation-aware matches do not establish original absolute executable placement.

The native observer links all production inputs and uses the actual source CRT
heap, malloc and free. Its cleanup fixtures cover NULL lists, signed nonpositive
counts, positive lengths, sparse children and controlled count/list changes at
actual free entry. Hardware execution breakpoints passively record real free
arguments and caller return addresses; no instruction, callee or return value is
replaced. The observer's documented mutation fixtures alter live caller-owned
state at that entry, then let real free execute. Remaining allocations are released
by the observer after tracing, preserving rather than hiding leaked ownership.
All reset fields, retained published pointers, register/DF state and actual heap
validity are checked. Debug single-step notifications resume ordinary execution;
access violations are never repaired or resumed.

A separate process requires the actual guarded first-slot read fault at cleanup+25,
with EAX pointing at the guard, ECX=1, ESI=EDI=0, original saved register words,
defined arithmetic/DF flags and all five unreset globals. It exits after observing
the fault. Prior real source heap/file/audio/graphics/menu native cases remain.
The fresh native run passes3278 cases/7748292 checks, including160 cleanup
fixtures and1007 observed real free entries. Full engine initialization, arbitrary malformed/cyclic ownership, concurrency,
full native scene/game acceptance, all remaining code/data/layout and two clean
identical builds remain unfinished. Exact executable equality is unproven.
