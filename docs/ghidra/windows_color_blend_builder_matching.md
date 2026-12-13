Current shading-parent follow-up: [windows_color_shading_builders_matching.md](windows_color_shading_builders_matching.md). The parent-side extra-slot reads are now reconstructed; the banded helper fallback and other limits below remain unfinished.

# Blend-table caller slots and native frame

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline752887c has526 relocation-aware matches,502 differences and one mapping
blocker among1029 reconstructed functions. Color owns the complete blend builder
RVA2450/142 bytes. The square/shading/banded/search dependencies remain unfinished.

## Instructions, interfaces and callers

Identity-first readonly Ghidra receipts in build/color-builder-ghidra.json retain
all142 blend bytes, both shading builders and both nearest searches. Independent
PE decoding and build/color-builder-callers.json find no inventoried direct caller
of these three builders. This does not rule out indirect or non-inventoried users.
build/color-search-encoding-ghidra.json also refreshes the nearest-search evidence
and original caller windows. No original or analysis database is changed.

The original blend passes four arguments to interpolation, then three caller-owned
words to nearest search: RGB pointer, cached palette pointer, cached palette word
again. Nearest reads the first two and ignores the third; the parent cleans12 bytes.
Its source prototype describing two consumed inputs is retained. Assembly states
the observed extra caller slot directly, without inventing an original C declaration
or a meaning for an unused word.

The two shading builders also pass three search words. Their last word comes from
entry ESP+28, a seventh caller slot absent from the historical six-argument C model.
The banded search forwards its third caller slot on fallback. These are evidenced
remaining interface defects in still-different routines, not fixes claimed here.
No original call into the shading builders is found in the inventory, so original
source-level parameter declarations remain unproved.

## Full-unit C experiments and selected exception

The fresh array-parameter/offset trials (18 in color-search-array-c-candidates) and
volatile-read trials (8 in color-search-volatile-c-candidates) do not close search's
three SIB-byte differences. Its retained C body and strict comparison are unchanged.

Isolated complete color TUs with private experimental headers are retained in
build/color-builder-c-candidates (17 forms), color-builder-refined-c-candidates
(17), color-search-threshold-c-candidates (24), color-blend-table-c-candidates (12),
color-search-vararg-c-candidates (2), color-blend-minimal-abi-c-candidates (2) and
color-blend-callcast-c-candidates (16). They test extra-slot representations,
counter storage, pointer lifetimes, target/threshold predicates and source order.
No C form matches. The closest142-byte builder still differs in five scheduling
bytes; other142-byte forms differ in register assignment. Some proposed headers
also change search comparison direction. Those headers/casts are rejected and are
not installed. Compiler flags and the established color /G5 override are unchanged.

The selected human-readable assembly preserves the actual52-byte borrowed frame:
four saved registers, row and remaining-count words, three RGB words, return address
and the original three arguments. ColorBlendFrameLayout checks every field offset,
integer/pointer width, complete size and the12-byte RGB vector. There is no new
runtime backing object. All established layout assertions and types remain.

Cache palette in EDI and the current palette row in ESI before classification and
square initialization. Initialize the row after those calls. Reload table and alpha
from their caller slots at the original stages. Advance the table cursor before
interpolation, advance the column palette before search, and publish AL to the
original strided position. Decrement/load/store the remaining counter in the original
order, preserving overlapping stores and partial-fault flags/registers.

The single NOP at RVA24A6 is an authenticated original instruction; the complete
/G5 C experiments also emit it at the same location. Its scheduling role is inferred
from that compiler output; original flags and compiler identity remain unknown.
The assembly retains that instruction as part of the full142-byte region. There is no added alignment
region, raw instruction encoding, copied instruction array, patched output or
trimmed comparison. All142 bytes and all four actual callee references agree.

## Bounded and native validation scope

The50-case parent fixture uses six complete functions from the production color
unit, with no modeled successful child and no source-lane original-code fallback.
It compares the authenticated parent against the source parent under identical
real source-built children. The five children are byte-identical to this batch's
baseline objects; source-global fixture placement follows their COFF logical
definitions and zero initializers. Those synthetic fixture addresses are not new
original address correspondences or claims about original allocation bounds.

Every case ends at a natural guarded memory fault. Exact pairing includes complete
ordered accesses, faults, all general registers, flags/EIP, physical x87 state,
complete64KiB stack and all fixture/global storage. Independent oracles check647
interpolation argument/result vectors,647 three-slot search calls/results,42
semantic source-global checks and387 parent stores. Prior C differs in all50 full
states and42 search-call slot traces; observed public output prefixes still agree.
Do not claim a public numerical bug from the private call/frame differences.

This paired fixture intentionally shares real production children between parent
lanes. It does not establish original instruction equivalence of the unmatched
initializer/classifier/search children, original whole-component execution or
Windows exception dispatch. The50 guarded prefixes are not normal full-table runs.

Separately, a fresh pinned native fixture links each complete baseline/candidate
color object with /NODEFAULTLIB and kernel32. All14 functions execute for6720 cases,
including complete65536-entry blend tables with independent endpoint oracles,
classification/nearest-color/alias/arithmetic checks and identical full pipeline
traces. Three other still-different color C bodies change compiler allocation while
their text remains unchanged. No public header, address map, data/COMMON extent or
other module changes. That source-unit fixture runs under Wine and does not certify
original game behavior or arbitrary faults in its eight differing functions.

Full workflow,163 tests, storage/provenance audits, exports of the database and both
dashboards, a fresh production-link diagnostic and the actual-index staged rebuild
remain required. Search still differs in three bytes; shading/banded interfaces,
LISA's disjoint mapping,12 link definitions, original executable layout, two clean
linked builds and native game acceptance remain open. Relocation-aware function
matches are distinct from exact executable equality.
