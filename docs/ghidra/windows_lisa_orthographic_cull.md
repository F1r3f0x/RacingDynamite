# Windows orthographic visibility collection

Declared ownership: existing `lisa` production owner, full `decomp/src/lisa3d.c`.
Affected ranges: complete572-byte culler RVA48C30 and shared coefficient use in
complete1531-byte collector RVA48E70. Original source filename is unknown.

## Authenticated evidence

Read-only identity-first Ghidra sessions authenticate IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/lisa-orthographic-ghidra.json` contains the full572-byte read, decompile,
all three call xrefs and64-byte caller windows. Calls at422F0D,428847,435CDA
belong to collision resolution, vehicle raycast and the complete road-reset
root. `build/lisa-orthographic-data-ghidra.json` authenticates the entire1531-byte
collector, shared binary64 coefficient, full184-byte row template, full10368-byte
offset table in three reads and loader-zero visible-list pointer.
`build/lisa-orthographic-original.json` records all172 decoded starts; there
are four genuine calls to the private ST0 `_ftol` entry46950C/39 and no other
callee, no instruction table or excluded byte region.

## Recovered semantics and storage

Camera168-byte and spatial-object42-byte layouts retain their existing assertions.
The culler caches camera63C5F0 and visible-array pointer63C5CC for the entire call.
It clears camera+96, converts pitch/yaw times binary64 0.01, then camera Z/X
through real `_ftol`. Z-row offsets, row origin and grid stride are read while
X remains live on the x87 stack, before the fourth conversion. Pitch/yaw and
cell-address arithmetic wrap32 bits; signed coordinate division256 truncates
through zero. There is no range clamp or guessed allocation capacity.

It starts template index3, preincrements the grid cursor for each cell, rejects
null or invalid-self heads and traverses linked children even after an invalid
child. A rejected head suppresses its entire chain. Regionzero chooses the
unfiltered path once. The filtered path accepts signed16 tagzero or equality
to the live32-bit region, reloading the region for each nonzero tag comparison.
A filtered-out valid head still has its children examined. The visible-array
pointer is loaded once, not once per row. Row counts and skips reload the mutable
template and grid stride. Sentinel-5000 terminates; nonpositive lengths skip.
Head publication stores count before pointer; child publication stores pointer
before incrementing count. Final camera+100 receives visible count and EAX is0.
Unchecked pointer aliasing, invalid links and cycles remain unchecked.

Four bindings reuse actual existing storage: row template499FA0/184,
offsets49A058/10368, visible-array pointer63C5CC/4 and coefficient47AE40/8.
The existing collector's function-local0.01 cell becomes one canonical external
const `rotation_to_template` shared with the culler; no second coefficient or
mutable backing is introduced. Authenticated original44906D/44907B FMUL operands
use the same47AE40 cell as448C40/448C55. All existing global bindings remain.

## Windows C port

The [production walk](../../decomp/src/lisa3d.c) keeps the no-argument
cdecl interface. A stale head hides its chain, while a stale child only
skips that child. The region gate is chosen once. Changing the region
after the first publication affects later filtered comparisons but leaves
an unfiltered walk unfiltered. Redirecting the global output pointer at
that point does not move the remaining writes.

The [review](../../tracking/behavior/0x48c30.json) binds the
[differential cases](../../tests/lisa_cull/run.py) and
[native caller](../../tests/lisa_cull/caller.c). They check count and
list writes in order, including the prefix before a bad child link faults.
The runner enters at the original call instructions with synthetic state
and stops on return. Full parents, cycles, protected stack faults and
instruction scheduling remain outside this review. The historical frame
and byte comparisons below apply to earlier implementations.

## Historical native producer and previous C limit

Commit f2f8a21 introduced a complete vintage C list/row traversal with a private
ST0 inline-assembly setup. Its554-byte COFF was different from original572,
including the native12-byte local frame versus16 C local bytes, four additional
saved-register DWORDs, volatile-register/flags/fault states and interior schedules.
The private conversion and ordered external accesses were checked independently,
but that C result did not establish byte or complete machine-state equivalence.

No exhaustive impossibility of an ordinary C lowering is claimed. The exception
addresses the demonstrated complete-unit frame, scheduling and fault-state gap.
The former assembly exception replaces that complete culler body
with named phases, semantic globals/array references and measured local homes.
`LisaCullFrame` has template index0, reused remaining-count/grid-cursor home4
and filtered remaining count8, total12 bytes. Two new assertion groups enforce
that frame alongside all three retained camera/object/scalar assertion groups.
Each native stack home is addressed after the16 saved-register bytes. The whole
172-instruction572-byte extent remains strict and isolated in one COMDAT.

Four original one-byte NOP instructions at448D17,448D63,448DD4,448E45 appear
at their authenticated interior instruction positions, before the corresponding
pointer publication or next-row load. They are original instructions, not added
alignment, after-body padding, a copied opcode payload or an extent repair.
Their historical compiler/scheduling reason is unknown. No raw instruction bytes,
emit directive, original archive code, address guess, profile override, comparator
change, code-range remapping or source-lane original fallback is used.

The complete-unit native candidate is572 bytes and matches every byte after the
existing verified relocations. All98 older Lisa instruction arrays remain
unchanged; five older reference lists rename compiler-private constants/labels,
whose identical cell/label definitions must be audited. Every source datum,
canonical binding, existing header/assertion, old range and fingerprint remains.
The original shared coefficient promotion from f2f8a21 is retained unchanged;
this follow-up introduces no global/data binding or mutable/readonly storage.

The first native trial and full owner comparisons are retained under
`build/lisa-orthographic-native-candidates/`. Current identity-first read-only
Ghidra full572-byte/caller evidence is in
`build/lisa-orthographic-native-ghidra.json`; no analysis change is saved.
Native game execution, complete callee closure, executable layout and exact
executable equality remain unproven.

## Historical C execution evidence (f2f8a21)

`/tmp/probe-lisa-orthographic.py` loads the entire freshly compiled culler and
real39-byte `_ftol` from their complete production units, without service models
or source-lane original-code fallback. The focused receipt is
`build/matching/5df989025835452593992d708ba31e7c/lisa-orthographic-probe.json`.
Its212 paired cases comprise153 returns,53 access faults and six bounded cycle
prefixes. All172 original culler/16 FTOL starts and165 C culler/16 FTOL starts
execute. Ordered nonstack external memory accesses, full data/fixture state,
fault addresses/sizes and physical x87 state agree.132 independent ordered-list
and count oracles pass;823 real FTOL entries execute. Cases include signed tags,
invalid self links, rejected heads with valid children, zero/negative row lengths,
mutable region/stride/template, cached camera/visible pointers, count aliasing,
preincrement cells, float/div256 boundaries, control words and guarded count,
head/child/output/tag/link/grid/final stores. Internal C stack homes and volatile
registers/flags differ; this is execution evidence, not byte equivalence.

`/tmp/probe-road-reset-real-cull.py` removes the culler model from the previous
complete4210-byte road-reset root probe and loads the real C culler and FTOL from
three complete units. Its287 cases pass:221 returns,48 access faults,18 divide
faults,170 independent root and704 wheel oracles; all1125 root/16 FTOL starts
execute.239 real culler and1195 real FTOL entries execute. A synthetic empty
spatial grid exercises actual table/row traversal and count publication. Normal
final root GPRs/flags, physical x87, ordered nonstack accesses and full external
state agree. Internal culler register/flag/frame states are intentionally outside
that comparison. Four other boundaries remain modeled: ground query251 calls,
mesh155, log127 and final update227. This closes the actual road-reset-to-culler
edge under those fixtures; native/full-game execution is still unproven.

For that historical C batch, both scripts rerun against its full and actual-index builds;
receipts bind their complete object and manifest hashes. Full completion,
all existing-match protection,171 repository tests, fidelity/provenance/data
and SQL/dashboard export audits, fresh production-link diagnostics and the normal
actual-index commit gate are required independently of these focused probes.

## Native producer execution and completion scope

The fresh focused manifest is build/matching/6967d361c4d942b7beb7606aab11fc00.
`/tmp/probe-lisa-orthographic-native.py` loads complete source culler572 and real
FTOL39 from complete pinned units, with no models. All188 original and188 source
starts execute in224 cases:153 returns,65 access faults,6 bounded cycle prefixes,
132 independent ordered-list/count oracles and847 real FTOL entries. Compared
state now includes every observed GPR/EIP/flags, the complete stack, ordered
external accesses/faults, full fixture/global bytes and physical x87 state.
New readonly-frame and unreadable-return-address cases distinguish the prior C
frame producer. The prior semantic cases/mutations/guards remain intact.

`/tmp/probe-road-reset-native-cull.py` retains complete road-reset4210, culler572
and FTOL39 source bodies from three complete production units. All287 cases pass:
221 returns,48 access faults,18 divide faults,170 independent root/704 wheel
oracles,239 real culler and1195 real FTOL entries. All1125 root/16 FTOL and85
culler starts execute in this empty-grid caller fixture; the direct probe covers
all172 culler starts. Full instruction-by-instruction GPR/EIP/flags, all ordered
stack/external memory accesses, fault/exception records, complete stack/global/
fixture bytes and physical x87 agree. Four boundaries remain controlled models:
ground query251, mesh155, log127 and final update227. No original code is used as
source-lane fallback or installed in production objects.

Fresh final full and actual-index builds must rerun these probes, audit all98
older Lisa instruction arrays and98 other runtime units, unchanged data/COMMON/
address bindings, equivalent private reference identities and every prior match.
Full comparison,171 tests, fidelity/provenance/history/export audits and normal
staged hook are required; link remains incomplete and needs fresh diagnostics.
These are relocation-aware code matches and bounded execution observations,
not native game acceptance, complete callee closure or whole-image certification.
