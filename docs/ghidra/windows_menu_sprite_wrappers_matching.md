# Menu sprite request wrappers

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline16fe126:775 relocation-aware matches,311 different,zero blocked and44
unreviewed. Original menu ownership, complete menu.c, all114 owner RVAs protected.
Roots B7A0/47, B7D0/66 and11B10/47 call real Gfx_DrawDispatch at456D20.
The originals load x before local allocation, shift by8 with wrapping machine
arithmetic and execute an authenticated NOP at root+10. The plain wrappers allocate
12 bytes, then form their point at local offset0 and pass a null transform.
The transformed wrapper allocates20 bytes, copies scale/angle DWORD bits without
x87 operations, places transform at0 and point at8, and calls the same dispatcher.
Original zero-displacement ESP LEAs have an explicit disp8 encoding. Complete
pinned compiler/source experiments are required; no padding, copied bytes, lost
assertions or weakened comparisons may be used to force those encodings.
Whole-owner comparisons validate the adopted C/profile candidate. The normal
actual-index gate independently rebuilds it at commit. Other code/data, original
layout and executable equality remain unfinished.

The complete-menu processor experiment tries G3/G4/G5/GB. Four default-processor
private-frame forms remain different. The G5-nop0-order0 complete-owner C form
matches all three wrappers and retains every established match. Its12/20-byte
private spans retain the actually untouched local word; Point2D remains8 and
GfxSpriteTransform remains8. No public type is enlarged, no local is initialized
as filler, and no opcode/padding is supplied to manufacture a match. G5 emits the
original NOPs and displacement forms. This is a qualified candidate for this
complete owner, not proof of the historical compiler/profile identity.

Fresh original reads also cover display3B10/165, sound3D40/96, cheats9EF0/185 and
preview10930/149, their callers, DrawDispatch25, DrawSpriteNative145 and the
28-byte cheat pointer table. Compiled addends plus unchanged decoded original
instruction prefixes authenticate14 newly exposed global correspondences.
The history base is4C4E84: the original4C4E88 operand equals symbol+4, matching the
unchanged items offset. Its view is68 bytes, not the adjacent400-byte vehicle table
at4C4CB0. The available-count address4BE858 is independently bound by the unique
MOV-immediate11 store in both complete bodies at their actual differing offsets.
No later unmatched instruction is treated as an address oracle.

Twelve unchanged typed zero views now use the existing canonical loader-zero
region: palette pointer, sound request, history, resolution, camera, item pointers,
two menu flags, vehicle state, vehicle sprite table, first-frame flag and available
count. All676 earlier labels and1634848 logical zero bytes remain;688 labels share
one backing. Existing initialized zero definitions and32/68-byte COMMONs are
removed only for these evidenced aliases. Mutable startup tables64 and the readonly
cheat pointer table28 retain their source definitions. Headers, qualifiers, old
assertions and all other original correspondences are preserved. Original game
allocation bounds are not inferred from typed view sizes.

Display, sound and preview also become complete matches under G5. Cheats remain
185 bytes but differ in20 instruction bytes after their first130 bytes. Four C
ordering forms still differ and regress the notification producer; none is adopted.
The original pointer-read/publication ordering remains unfinished for that routine.
The current notification keeps its complete99-byte match and authenticated zero
at readonly9+1080 under the already existing$T28660 name; no private map is changed.

The completed comparison has781 relocation-aware matches,305 different,zero
blocked and44 unreviewed, preserving all775 previous matches. Six new complete
bodies contribute570 unique bytes: the three wrappers plus display165, sound96
and preview149. Unique matched code totals185875 bytes. No blocked function is
reported as reconstructed, and the differing cheat routine remains unfinished.

The preservation audit checks119 other complete owners' code/data/reference
sections and symbol definitions unchanged; only compiler debug/timestamp metadata
may differ. In menu's initialized section10,88384 becomes87848 bytes after the
ten evidenced zero definitions move to shared backing. The audit verifies the
entire surviving payload, every public offset and every private relocation target
under explicit measured deletions/alignment insertions. Logical definitions total
532 bytes; removal of16 alignment zeros and regeneration of12 natural alignment
zeros account for the536-byte physical decrease. Two COMMONs32/68 also become
undefined typed views. All old headers, types, qualifiers, assertions, ranges,
address correspondences and historical DB rows remain. No original allocation end
is inferred from this compiler-storage accounting.

A fresh pinned-LINK production diagnostic has120 code owners,three numeric
producers,four metadata objects,114 original imports,no unresolved/duplicate
symbols and all1089 complete bodies independently verified against their actual
objects/private bindings. All688 zero labels retain their authenticated relative
placements. The two adjacent wrappers form114 bytes:113 code plus the original
single CC gap,with zero differences after verified relocation normalization.
Earlier background208,geometry513,packing1345,network4109,CRT-FP2016 and
forwarder142 normalized spans remain checked. Absolute placement still differs.

The existing full native regression suite is rerun against this batch's fresh
production objects:262512 cases,20842662 checks and61 terminal fault processes.
Its75 selected roots/helpers and all1089 linked bodies retain independent object
verification. This suite exercises prior reconstruction dependencies; it does not
claim dedicated execution coverage of the six new roots. An unfinished sprite
observer in ignored build storage is experimental and supplies no acceptance
claim. Display/preview/game execution and additional sprite/audio runtime coverage
remain unfinished. The284 repository tests,fidelity audit,append-only provenance
check and synchronized SQLite/SQL/inventory/function exports/both dashboards are
required alongside the independently rebuilding actual-index gate. Successful
production linking remains linked_unverified; two identical clean builds,complete
original layout and exact executable equality are not established.
