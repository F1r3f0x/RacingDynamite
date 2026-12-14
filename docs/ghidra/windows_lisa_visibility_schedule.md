# Spatial bucket unlink native schedule

Removal is now covered by the [point particle review](windows_particle_integrator_2e860.md#two-frames-of-a-point-particle).

## Historical assembly review

Owner lisa_object_visibility,complete production
`decomp/src/lisa_object_visibility.c`,RVA47150/112 bytes. Baseline dcce452 has
814 relocation-aware matches,291 differences and no blockers. This batch replaces
the existing111-byte differing C body with a complete112-byte symbolic assembly
exception. No function,range,address correspondence,backing storage,header,
compiler profile,comparison rule or original asset changes.

## Authenticated original and compiler evidence

Identity-first discard-only Ghidra inspection is retained in
build/lisa-visibility-ghidra.log. The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The complete112-byte body has41 decoded instructions and original SHA256
14d67fc9d73ef8c4289f7959cd0bc8e21f7a07ec0196f693022dfce6a2d147a4.
All32 direct inventoried callers are inspected in full,including each ordered
code range and4096-byte chunk of large callers; xrefs retain other analysis
references without claiming complete indirect-call discovery. Independent PE
checks in build/lisa-visibility-authentication.json authenticate all37 reads
across the unlink and small-block-owner inspections. One incidental zero-region
read is checked against the original writable PE virtual-zero extent rather
than misrepresented as file-backed data. It supplies no new correspondence.

Eight fresh complete-owner C trials are retained in
build/lisa-visibility-c-trials/results.json. Baseline,/G4 and /GB emit111 bytes;
/G5 emits115. Moving the grid multiplication before the X read emits107 bytes;
after it emits111. Both cell-first/cache forms emit112 but differ in105 bytes.
None is adopted. Earlier19 complete-unit C trials remain documented in
windows_race_immediate_raster.md. Candidate CPU flags are experiments,not
historical build identities; the established matching profile remains unchanged.

## Preserved reads,arithmetic and writes

The entry loads its caller argument before saving ESI/EDI. Runtime state other
than1 returns zero without reading the object or grid. State1 reads the object,
then Z and X,in that order. Signed division by256 truncates toward zero using
the original bias and arithmetic shift. The column multiplication occurs after
the X load/CDQ and before its bias. Multiplication/addition/cell addressing wrap
in32 bits; there is no bounds or null-pointer check.

The cell read precedes its address calculation. Head removal reads the target's
unaligned link at+38 and publishes it to the cell. Non-head removal first reads
the head link for its comparison,then reloads that same link on the loop path;
each subsequent iteration compares the next node's link before advancing. No
malformed-chain repair is introduced. A predecessor link is written before the
separate descriptor-state clear. Aliases and access violations retain that order.
The native incidental EAX return is zero; ECX/EDX/ESI/EDI and flags follow the
actual instruction schedule. EBX/EBP,DF and x87 state are untouched.

All existing32-byte descriptor,42-byte object and field-offset assertions remain.
The new borrowed entry-frame view asserts the four-byte caller argument offset
and eight-byte entry view. Operand offsets derive from the existing named Lisa
types; the cell scale derives from pointer width. These are existing typed views,
not recovered original allocation capacities. Assembly uses named source symbols,
semantic labels and ordinary instructions,without byte directives,padding or
original-code substitution. The two grid operands retain their existing evidenced
VAs63C5B8 and63B5EC.

## Validation scope and limits

Focused pinned-compiler comparison covers the whole production owner and all112
original bytes plus verified relocations. Whole-queue completion and the normal
staged/commit hooks rebuild all complete owners,protect all814 HEAD matches,
validate adopted storage/import/order recipes,append actual matching reports to
SQLite,and refresh both dashboards and SQL/JSON exports. Required unit tests,
fidelity,DB audit,export drift and whitespace checks remain mandatory.

The native observer links actual complete production objects and all real support
and imports. Its independent signed-magnitude coordinate oracle,wrapped-cell
fixture and byte snapshots exercise13596 normal cases:13552 coordinate/column/
head-or-predecessor/DF/x87-depth cases,28 inactive-state cases with a null object,
and16 descriptor aliases onto object X or link fields. All12 valid masked x87
precision/rounding controls occur. Fixture sizes are observer bounds only.

Thirty-two separate native access violations cover both DF values for16 stages:
state,object,Z,X,columns,grid pointer,cell read,target head-link read,head-cell
write,initial predecessor read,repeated predecessor read,lookahead read,target
predecessor-link read,predecessor write,and state clear after either publication.
The repeated-read case changes page protection at a hardware instruction
breakpoint after the first successful read; it does not replace a helper or resume
an access violation. Checks retain original PCs,registers,stack saves,access kind/
address,DF,x87 state and partial publication. Every prior native case is rerun
against fresh source-built objects. Actual-index compiler outputs are retained
and linked again,with all1108 code bodies and114 imports independently checked.

A relocation-aware function match and these bounded fixtures do not prove full
game behavior,all corrupt-list/asynchronous cases,original absolute layout,
remaining metadata,two clean identical builds or exact executable equality.
