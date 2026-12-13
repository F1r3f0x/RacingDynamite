# Shading-builder caller words, counters and alias behavior

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline94c9a00 has527 relocation-aware matches,501 differences and one mapping
blocker among1029 reconstructed functions; all99 production units compile.
Color owns exact-shading RVA2320/142 bytes and banded-shading RVA23B0/155 bytes.
Their public six-parameter declarations and all original code extents remain.

## Evidence and rejected C forms

Identity-first readonly Ghidra output in build/color-shading-ghidra.json retains
both complete parents and their search dependencies. Independent authenticated PE
decoding in the refreshed color-builder caller scan finds no inventoried direct
caller of these builders. That does not exclude indirect or non-inventoried users.
Neither the original image nor the analysis database is changed.

Fresh full-color-TU trials in build/color-shading-c-candidates retain16 C forms
using explicit three-slot call views, the observed extra caller-word read, live
count/target fields, short-word promotion and different pointer/counter lifetimes.
None matches. The selected rejected example col1-promote1-target1-advance1 has
137/150-byte parents rather than142/155. It emits the original post-pair NOPs,
but uses different registers/read scheduling and a direct memory decrement for
the inner counter. The original loads that counter before publication and stores
the decremented saved value afterward. These operations differ when output aliases
the counter; they cannot be treated as an interchangeable encoding.

The rejected C parents are also executed with the same complete production helpers
in two counter-alias fixtures. Both change call count and return-versus-fault state
relative to the authenticated parent. No failed C form, cast interface or extra
public parameter is installed. The compiler/profile and /G5 candidate are unchanged;
the historical compiler identity and flags remain unproved.

## Native frame and control flow

The documented assembly exception describes the existing68-byte borrowed frame:
four saved registers, row and remaining words,12-byte RGB vector, return address,
six named arguments and one additional observed caller-owned word. Every offset,
the complete size and pointer/integer widths are checked by ColorShadingFrameLayout.
This type allocates no runtime object. Existing52-byte blend and44-byte step frame
assertions remain verbatim; no header, backing, address correspondence or capacity
is changed.

The additional word is read from entry ESP+28 after each pair average and forwarded
as the third search slot. Its original source-level declaration is unknown; the
frame records an observed memory access rather than inventing a mandatory seventh
public argument. There is no default value when that word is absent. With only the
six named slots readable and the following word guarded, the original and rebuilt
parents fault at that read before calling search; the old C returns normally.

Exact shading calls square initialization before zeroing the row and reading the
signed low16 bits of count2. Banded shading first reads target-palette slot6 before
its prologue, classifies that palette, then initializes squares before the same row
setup/guard. Thus classification and initialization still happen for empty tables,
and a real helper write that aliases count2 is observed by the subsequent guard.
The upper16 count bits remain ignored.

For positive rows, cache palette2 and advance it by3 on every outer iteration,
including iterations with nonpositive count1. Reload count1, palette1 and table at
their original per-row stages. The inner loop uses the copied remaining count,
publishes RGB through the real pair helper, then reloads target and the extra caller
word before search. The output is row+column*row_count, with original store,
counter-load/decrement/store and pointer-advance order. No bounds, overlap repair,
count clamp or repaired saved-register behavior is added.

The single NOP in each parent is authenticated at RVA237B/2418 (offset91/104).
The complete C experiment emits each at the same point. Their scheduling role is
inferred from the pinned /G5 output, not proof of original flags. The assembly keeps
the original instructions within the full regions; there is no added alignment
region, raw encoding, copied instruction array, output patch or truncated comparison.
All142/155 bytes and their three/four actual callee references agree.

## Component and native checks

The92-case fixture compares authenticated parents and rebuilt parents under six
identical complete source-built children: eight actual functions from one complete
production color unit, with no successful-child substitutes or source-lane original
code fallback. All six helper code bodies/references are unchanged from HEAD.
Source globals use explicit fixture placement derived from COFF logical definitions
and zero initializers; those addresses are not original correspondences or claims
about original array bounds. Global/caller-slot alias cases intentionally use that
controlled source-link layout, not the original game's data/stack placement.

All paired ordered accesses, faults, general registers, flags/EIP, complete64KiB
stack views, fixture/global storage and physical x87 registers/control/status/tag
agree. There are70 normal returns and22 memory faults, no observed processor trap.
Independent checks cover95 pair argument sets,89 averaged vectors,87 three-slot
search calls,86 search results,44 classification states,87 square-table states,
86 parent stores and48 full grid/storage oracles. The70 normal ABI checks include
two expected saved-EBX corruptions when output aliases its saved slot. Eight checks
observe real helper writes through global/caller-word aliases.

The old C differs in90 full states,47 search-slot traces, four fixture-output/caller
prefixes and six return-versus-fault outcomes. Two of those outcomes are the guarded
extra-word reads. The separate rejected memory-decrement C candidate changes both
counter-alias outcomes. These are bounded parent observations under common actual
production helpers, not an original whole-component or Windows exception-dispatch
certification. Initializer, classifier and search instruction differences remain.

Separately, a fresh pinned native fixture links complete baseline/candidate color
objects with /NODEFAULTLIB and kernel32. All14 functions and real internal callees
execute for6720 cases, including complete tables, signed/truncated dimensions,
arithmetic/alias/classification/nearest-color oracles and identical full pipeline
traces. The other12 color bodies/references and all non-code/COMMON storage remain
unchanged. This Wine source-unit fixture does not certify the original game or
arbitrary faults in the six still-different color functions.

Full workflow,163 tests, compiled-factor/storage/provenance audits, database and both
dashboard exports, fresh production linking and the actual-index rebuild gate remain
required. Search still differs in three bytes, banded-search fallback still lacks
the original third-slot forwarding, and the LISA mapping,12 link definitions,
original executable layout, two clean linked builds and native game acceptance
remain open. Relocation-aware function matches are not exact executable equality.

## Recovered argument counts and nearest-color instructions

The original Windows frame records give both shading builders seven argument
words and both palette searches three. The exact builder at RVA 0x2320 and
banded builder at 0x23B0 each forward the seventh word as the third search
argument. The banded search at 0x26C0 forwards that word on fallback. The
blend builder at 0x2450 passes its palette in both trailing slots. The exact
search at 0x28A0 never reads the third word. Its original type is unknown.

The complete VC++ 4.2 color unit reproduces the 155-byte exact search with
ordinary C. At each pruning step the search reads the current threshold
after accumulating the channel distance, and accepts a strictly smaller
distance. This preserves the first index on ties. The three previously
different palette addressing bytes at offsets 45, 76 and 108 now agree with
the original. The function comparison resolves all three square-table
references. The other three functions retain their complete instruction
matches. The naked builders and banded search still emit incomplete local
and prologue metadata despite the corrected argument counts.
