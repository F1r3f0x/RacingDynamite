# Complete native track-following/control consumer

Direct owner `race_ai_control` covers the complete5749-byte function at RVA134E0,
SHA256 `9cf8ff7e6c23da7206e3013f8b66dbc0e977186cbd335fe9e7cf941d56f40b5e`.
The authenticated original has1562 instruction starts and four direct callees:
CRT random694E0, native FTOL6950C, spline lookup160B0 and control sink42030.
All already have production source. Sole caller423547 passes a word whose signed
low byte alone is consumed. Historical decompiler names/annotations are not
original filename/language/behavioral certification. Original translation-unit
boundaries are unknown. Identity-first read-only/discard Ghidra transcripts:
`build/race-ai-control-ghidra.json` and `build/race-ai-control-data-ghidra.json`.

## Native frame and extended arithmetic exception

The source uses a documented original-evidence whole-frame/access/flags/private-
x87 symbolic assembly exception. Its132-byte packed frame contains scalar work0/8,
signed racer index16, stats offset20, node/steering work24, six lookahead pointers
and reused scalars32..56, scalar work56/64, section72, scalar work76, brake84,
curvature/work88, longitudinal96, nearest racer104, scalar work108, racer offset116,
turn side120, lookahead offset124 and special action128. All1562 starts have
consistent propagated physical stack depth. Live pointer words are reused for
integer/binary64 work exactly when the original does so; extra initialization,
bounds or synthesized safe values are not introduced. The debug-counter store
precedes both the signed-byte argument read and frame allocation.

Extended FSQRT/FPATAN operand schedules and live FTOL inputs cannot be represented
by ordinary C double/argument spills; the pinned C long double is binary64,
asserted in the header. Existing measured whole-C frame/fault counterexamples in
`windows_race_collision_leaf.md` and `windows_race_player_hud.md` also constrain
this observed borrowed-frame/repeated-read schedule. No whole-C candidate or C
match is claimed for this root. The source names actual instructions, typed frame
offsets, real callees and semantic C data. No copied opcode arrays, emits,
instruction padding, trimmed sections, stubs or altered comparison rules are used.
Native scheduled NOPs remain instructions.

The default complete-owner compiler experiment emits5751 bytes: both
count-one SAR instructions at413A8E/413AAF use three-byte immediate-count
encodings. The complete-owner /G5 trial selects the original two-byte forms,
as in the existing results/viewport owners. This is an owner-specific compiler
experiment, not qualification of the complete historical profile.

## Decisions and canonical state

Signed section fallback and switching rails feed six lookahead nodes. The native
search uses the reordered track for decision sections/probabilities, but the
current track index for the mode word; this difference remains. Packed endpoints,
extended distance/curvature/angle calculations, material grip, slope, speed caps,
nearest-racer avoidance, transformed steering reversal, recovery counters and
track-specific action/brake gates retain their original ordering, unchecked
indices, partial-register upper words and repeated shared-state reads. The final
control-sink call occurs before the final longitudinal/statistics publication.

All writable racer/player/camera/road/spline/packed-settings state reuses existing
owners. Saved difficulty uses the existing game-settings base6393A0+12. Existing
`volatile int32_t g_menuDebugY = 0` at63A02C becomes an exact typed extern;
its one new canonical zero label joins the full original zero region. No other
source definition or buffer capacity is changed. The old menu data contribution
contained this DWORD at offset4384 followed by four alignment-zero bytes before
g_menuKeyNameText at4392. Removing that duplicate storage removes exactly those
eight zero bytes; all remaining data bytes/references and every menu function
body/code/reference remain unchanged. Original relative zero-region placement
is supplied by the canonical image backing, not the old standalone C object.

Sixty-two distinct readonly binary64 cells479568..479758 (excluding the unused
479678 cell) are semantic numeric initializers,496 bytes. Original approximate
pi3.141596, turn6.283192 and non-rounded decimal thresholds remain exact binary64
values. The six-short lookahead view4937C8 is12 bytes; its native end pointer is
base+12, without treating the following four zero bytes as an element. Seven rows
of four signed-short decision triples4937D8 occupy168 bytes. Seven rows of eight
signed-short section/speed pairs493880 occupy224 bytes, ending at493960 before
the following unrelated doubles. These are observed numeric views, not checked
index domains or original allocation bounds. Interior short operands resolve to
their canonical table bases plus exact offsets. Total new initialized bytes900;
66 additive verified correspondences include the existing debug counter.

## Validation scope

The complete /G5 root matches5749 bytes and251 verified references.351 paired
fixtures use four actual source functions: parent, FTOL, CRT RNG and the existing
Menu_FindTrackSplineNode. Only the control sink is modeled, including ordinary
cdecl volatile-register clobbers and one explicit stats-pointer mutation case.
Original executable pages are zeroed in source execution; no instruction fallback
or private math model is used.66 compiled data records authenticate1140 bytes,
including the new900 bytes and existing240-byte material grip array.

There are334 returns,16 matching memory faults and one bounded nonreturn for
blocked spline nodes.1336 independent cdecl/debug-reset/route/section oracles
pass.1438 of1562 parent instruction starts are observed;124 remain unobserved.
All16 FTOL and12 CRT RNG starts are observed.79 starts are observed in each
lookup producer. The already-differing lookup remains270 versus267 bytes; two fault
cases and the bounded lookup loop retain private CPU differences, with identical fixture data, fault
addresses/widths and x87 state. No retired-stack differences were observed. All
normal parent returns agree in complete CPU/x87 state and live frame/arguments;
the helper is not upgraded or claimed matched.

Full queue, prior-source/data, native shared-zero, database/export and actual-index
audits are recorded with the batch. Relocation-aware function equality does not certify original
placement, a complete production link, native game acceptance or exact executable
equality. The unsourced coordinator22680 remains unfinished until reconstructed.

## Writable table layout shared with the spline loader

The Windows image stores 1,200 consecutive bytes starting at VA 0x4937C8.
The six signed lookahead offsets occupy 12 bytes. An operand at RVA 0x137C8
addresses their one-past-end location. Four alignment bytes precede the
28 decision records at VA 0x4937D8. The 56 speed limits follow at 0x493880,
and the eleven vehicle tuning records start immediately afterward at 0x493960.
The last tuning record ends at 0x493C78, exclusive.

Ordered writable contributions keep the three AI tables in race_ai_control
and the tuning rows in track_spline_load. The original PE has 42 HIGHLOW
operands pointing into this span. The AI controller at RVA 0x134E0 accounts
for 22, the spline loader at 0x14E40 accounts for 19, and vehicle setup at
0x196A0 writes the tuning field at offset 448. The production link checks
the complete file-backed span, each public symbol's owner and offset, and
the sequence of referenced fields within each of the three consumers.
