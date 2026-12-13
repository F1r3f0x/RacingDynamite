# Kind1 copy frame and secondary-slot schedule

Owner graphics_resources,complete decomp/src/graphics_resources.c. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline da6b4ba has790 relocation-aware matches,298 differences,zero blockers
and42 unreviewed candidates. This batch covers604D0/499 and5F950/246,and preserves
the established5FE30/464 match. No source unit is split or compiler flag changed.

Identity-first discard-only Ghidra reads retain the complete copier and callers
in build/primitive-kind1-copy-ghidra.json,and the complete dispatcher/secondary
helper and callers in build/primitive-copy-context-ghidra.json. Independent PE
authentication is retained in the corresponding -authentication.json files.
All existing callee/global/range correspondences remain unchanged.

Thirty-two complete-owner C variants describe the real two-word frame,boolean
field tests,separate ID allocation paths,NULL block position and pair-counter
lifetime. None matches499 bytes;the closest498-byte variants still differ in
register allocation,load/store scheduling and loop address forms. The accepted
symbolic exception describes only the real eight-byte record-count/iteration
frame. Its offsets and all parameter fields derive from sizeof/offsetof on
checked C views. The four earlier empty ordering barriers are subsumed by the
actual native instruction sequence. No instruction blob,padding or new runtime
storage is emitted. Existing public types,qualifiers and assertions remain.

Copy first allocates/publishes36 bytes and copies the raw header. It tests live
storage4 before reading count0,even when storage4 is NULL. Vertex allocation is
count0*12 with32-bit wrap;only a positive signed count enters the three-word loop.
Source/destination roots reload at the observed sites. Non-NULL storage8 clears
its copied output field. The record count is then cached in the native frame.

Non-NULL storage16 walks the cached signed record count,adding each raw packed
length plus one,then allocates/copies every packed word. Pair allocation and
loop bounds use packed_count minus the LIVE count12,including rereads after
allocation and on each iteration. Each pair's first word is published before
the output root and source field reload for its second word. NULL packed storage
leaves the copied storage20 pointer untouched. Non-NULL storage24 clears its
output field. IDs always allocate from the cached record count,then copy live
IDs or explicitly zero them according to the pre-allocation source-pointer test.
The original unbounded chain helper receives output+32;no bounds/chain repair
or allocation-failure guard is introduced.

The pinned compiler changed the established dispatcher to an equivalent but
different two-byte CMP/Jcc encoding when the kind1 body changed. Eight condition
forms and16 real capacity-cache/counter-type forms did not preserve it. A narrow
symbolic memory-first CMP/JG inside the existing C prefix retains the original
ID-in-EAX contract,guarded by its full464-byte comparison. The rest of the C
dispatcher and complete compiler-generated switch table remain unchanged.

The same context perturbed the already-different secondary clearer. Its complete
246-byte original schedule is recovered rather than accepting incidental drift.
Nonzero scan uses the live secondary cursor,searches following slots,and may
publish a later hole. Clearing still uses the ORIGINAL selection. Exhaustion
allocates/copies/zeros an extra1000 slots,but deliberately never publishes the
new allocation or frees the old backing. Capacity grows1000 and cursor receives
the old capacity;the original table/selection are then reread and cleared. The
new allocation leaks. The final clear happens after POP EDI,which is retained
for fault-state fidelity. No original bug is corrected.

Native validation uses all complete production objects and real source-built
heap,constructors,copiers,table control and cleanup. Typed fixtures cover optional
vertex/packed/pair/ID/auxiliary fields,cached/signed/wrapped counts,NULL input,
and the secondary scan/leaking-growth behavior. Hardware-debug/guard-page checks
exercise original publication/read/write/partial-epilogue boundaries. These
component observations do not certify every alias/callback/unbounded-chain state
or whole-game execution. The older descriptor,text-mesh and resource-operation
cases remain in the same full source closure,without helper/service substitution.

Full completion and the actual-index staged gate must preserve all790 earlier
matches. Two differences become matches:792 relocation-aware matches,296
differences,zero blockers and42 unreviewed;745 new matched bytes bring the unique
total to188742. The121 code owners,1091 complete bodies/fragments,four numeric
data producers,five code-free metadata objects and114 imports remain. All467
non-code contributions and unrelated headers/sources remain unchanged;scoped
LABEL renamings retain their original offsets/targets. SQLite,exports and both
dashboards use the fresh common snapshot. Original executable layout,two clean
identical builds,native game acceptance and exact executable equality remain open.
