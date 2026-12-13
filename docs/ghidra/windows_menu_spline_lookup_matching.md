# Spline lookup read widths and shared state

## Scope and evidence

Existing menu.c owns complete267-byte lookup160B0 and447-byte centroid15EE0.
The primary source edit is the lookup; source ownership and every established
layout assertion remain intact. [Root14E40 analysis](windows_track_preview_loader.md)
recovers their producer context without a guessed filename allocation or partial
loader. Original source filenames remain unproven.

Identity-first read-only Ghidra evidence is in build/track-preview-state-ghidra.json
and build/spline-lookup-data-ghidra.json. All267 lookup bytes are inspected.
Five original calls15329,1580C,159DF,15C20 and137B2 have authenticated64-byte
windows; all callers discard EAX before use and clean twelve argument bytes.
The helper consumes the low signed WORD of each of its three stack arguments.
Independent executable E8/E9 scans and inventoried instruction boundaries verify
those calls. All evidence binds target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

## Sixteen existing-state correspondences

No new storage is defined. Original operands, producer writes and complete compiled
record ownership bind these already existing source definitions:

| VA | Existing source symbol | Width |
| --- | --- | --- |
| 63A158 | g_pTrackSplinePointersB | pointer4 |
| 63A150 | g_SplineResultSection | WORD2 |
| 63A152 | g_SplineResultRail | WORD2 |
| 63A154 | g_SplineResultNodeId | WORD2 |
| 639B28 | g_FilteredTrianglesCursor | pointer4 |
| 639B40 | g_FilteredTriangles | 50 DWORDs/200 bytes |
| 63A020 | g_NumFilteredTriangles | DWORD4 |
| 639B24 | g_pTrackModelHeader | pointer4 |
| 63A164 | g_pTrackTriangles | pointer4 |
| 639F40 | g_MatchedVerticesCursor | pointer4 |
| 639F50 | g_MatchedVertices | 50 DWORDs/200 bytes |
| 639C14 | g_NumMatchedVertices | DWORD4 |
| 639B20 | g_pTrackVertexCoords | pointer4 |
| 639B2C | g_pTrackWorldCoords | pointer4 |
| 639C10 | g_AverageTrackPositionX | DWORD4 |
| 639C18 | g_AverageTrackPositionZ | DWORD4 |

The two existing200-byte COMMON buffers retain their original fifty-entry caps.
Initial bytes, COMMON extents and all other mutable/readonly data stay unchanged.
Previously mapped count, track index, primary pointers and road-sequence backing
are reused. No original symbol is reassigned by value or address proximity.

## Read-width and count-cache repair

Original41619E/4161AC reads a DWORD from a24-byte road record at offset0 or12,
then stores only its low WORD into the result. The old280-byte C reads a WORD.
A guarded road record containing two readable bytes therefore faults in the
original before changing the node ID, while the old source completes and publishes
1234. The retained C uses a local six-DWORD RoadSequenceEntry view; it does not
allocate road storage or infer a road-array capacity. Full DWORD reads and WORD
publications remain explicit volatile operations.

Original416186 reads the road pointer between section publication and rail
publication. Native count handling captures a full DWORD for comparison and
positive wrapping, while negative wrapping reads a live WORD. The old optimized
source performs an extra WORD read on positive wrapping. A fixture changing count
3 to2 after the initial comparison exposes this: native section3 wraps to0, old
source wraps to1. The retained C captures that full read and preserves the separate
negative WORD reload. A negative-wrap observation already agrees in the old build;
that case is not presented as an old-source output defect.

The predecessor remains max(signed16(section-1),0), including its non-circular
behavior at section0. A NULL requested rail flips once through1-rail. Native
primary/secondary-table reloads, byte flags, rail eligibility and track0 exclusion
of sections171..173 remain intact. No new bounds, retry limit or NULL guard is
introduced into production. Section/rail arithmetic keeps native16-bit wrapping.

## Whole-unit comparison and fresh component evidence

Focused build/matching/8089a80c26224fd98e6a65922b9004a2/build.json compiles the
complete menu unit. Lookup270/267 remains different, improved from280 bytes but
not a match. All15 established menu matches survive; centroid396/447 remains
different. An initial untyped rewrite changes unrelated compiler schedules and
renames the private notification zero; it is rejected. Eight typed-record/direct-
load/lifetime trials select the clear typed view that preserves every other menu
instruction body and every existing explicit private address binding. No empty declaration,
assembly barrier, per-function flag or extent adjustment is retained.

Other compiler-private numeric labels change names. Source-to-source reference
audits use their actual record offsets only after checking the entire unchanged
readonly section; this does not relax the production comparator.

The notification zero$T28508 stays at readonly offset1072 in the unchanged1520-byte
section; original FCOM4043A5 still uses479140. Fresh identity/instruction/data proof
is retained in build/spline-notify-ghidra.json. The transient unmapped temporary
from rejected trials is not carried into current matching configuration.

spline-lookup-paired.json binds the actual complete object hash.153 cases agree
in ordered game accesses, fault prefixes and complete fixture data.23 fault;
13 deliberately stop at the thirty-second full count read to compare bounded
prefixes of native endless-search paths.117 normal cases also agree with an
independent integer route/output oracle. Normal returns preserve cdecl stack,
saved registers and x87 state. Full x87 state agrees in all153 cases; full general
processor states differ in all153, so instruction reconstruction remains unfinished.
No successful service model, substitute helper or source execution fallback into
original instructions is used.

Coverage includes forward/backward wrapping; one/two/seven-section tables;
independent/aliased table backing; missing rails, nodes and rows; signed WORD
arguments and ignored upper argument halves; positive/negative count patterns;
track0 restricted sections and neighboring boundaries; byte flags; large signed
steps; count publication between reads; protected tables/count/output/road state;
partial output publication faults; and the DWORD overread at a page boundary.
Two old-object controls reproduce the road-width fault mismatch and positive
count-cache mismatch. They are negative controls, not reused completion receipts.
The normal repaired lookup runs from fresh current source material.

## Preservation and limits

The selected typed implementation preserves all110 other menu instruction bodies,
all existing relocation/data identities, the88632 mutable bytes,1520 readonly bytes
and COMMON extents. The other98 complete production units must retain identical
runtime material. No shared header or processor setting changes. Required full
completion includes99 units,163 tests, fidelity/DB/export checks, fresh data/caller/
material/component audits, production linking and the normal actual-index gate.

Expected totals remain996 reconstructed,494 relocation matches,501 differences
and the unchanged Lisa perspective-region blocker. No new match, function blocker
resolution or production symbol resolution is claimed; thirteen production symbols
remain unresolved. Full loader storage, native whole-game behavior, original final
layout and source-built exact executable equality remain unfinished.

## Native lookup frame

Ghidra and PE decoding cover the full 267-byte lookup. The prior pinned C build emits 273 bytes. The four
track-spline load callers are at VAs `0x415329`, `0x41580c`,
`0x4159df` and `0x415c20`. The AI spline caller is at VA
`0x4137b2`. The symbolic implementation preserves DX and SI as
16-bit section and rail state, the original track-zero exception
for sections 171 through 173, and the node-ID store between each
exit's register restores. The original FPO record describes a
20-byte prologue, four saved registers, and three argument DWORDs.
The production link checks the original five-byte gap before the
spline dump entry.
