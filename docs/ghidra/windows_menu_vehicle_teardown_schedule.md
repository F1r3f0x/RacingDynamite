# Vehicle-sprite teardown schedule

Owner menu;complete original73-byte Menu_DestroyVehicleSprites at RVA10D20.
Target SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only Ghidra instructions,original direct caller and both
real direct callees are in build/menu-vehicle-teardown-ghidra.log. Independent
PE authentication binds six reads,26 root instructions and the inventoried
Menu_Shutdown call. The existing400-byte50-pair table and model-data view remain
canonical zero-backed storage;no allocation bounds or new storage are inferred.

Ten complete-menu C trials establish the source schedule. Five pointer forms
recover73 bytes but move cursor initialization ahead of the pushed model.
Caching a handle in a new local recovers the exact instruction schedule,but the
added compiler symbol renumbers unrelated private literals and fails the HEAD
regression gate. That candidate is rejected. Three readonly per-use views permit
the optimizer to retain each tested handle as its argument without a new local;
all three retain both notification/lap matches and the73-byte target schedule.
The shared table declaration and other users retain their volatile views.

The first candidates' remaining two reference-byte differences identify a wrong
callee:the original calls Crt_Delete4694C0 rather than raw free4693B0. The existing
complete14-byte wrapper always forwards to real free,including NULL. Reusing
that declared source API and the per-use view makes the complete73-byte function
relocation-match. No assembly,compiler override,header,mapping,address or
comparison change is used. Existing public/private data identities remain.

The model pointer and table entries remain stale after release. The second
handle is read after the first real backend call,so live mutation and duplicate
handles retain original behavior. A match is not whole-game acceptance.

Fresh full comparison records837 matches,268 differences,no blockers and25
unreviewed entries. All836 established matches remain;73 new unique matched bytes
bring the total to199200. Pinned production linking retains/verifies all1108
complete source bodies and114 imports. The73-byte body,following15-byte matched
view-distance leaf and eight natural CC bytes recover the original96-byte relative
span. All prior layout assertions remain,including both known failing LISA gaps.

The cumulative native observer links every real production object and independently
checks all1108 bodies. New2304 cases span12 masked x87 controls,both DF/depths,
null/real1536-byte model allocations,eight handle layouts and three free-queue
placements. A separate live-state model predicts every table/handle/queue byte,
control hint,return and callback argument/order. Execute breakpoints observe every
real delete/free/handle-dispatch entry while the real callees continue. The actual
installed sprite backend and image deletion execute;all five source callees
relocation-match. Duplicate handles,zero image IDs,invalid signed image IDs and
free-queue feedback into the table preserve original stale pointers and live reads.

Ten protected read faults verify the original model/first/second-slot PCs at the
first/last rows,saved ESI,stack,other nonvolatile registers,DF and all seeded x87
state. Hardware execute breakpoints protect table pages only after earlier reads;
no code is patched. Six additional terminal real-callee-entry observations stop
before dereferencing guarded fixture pointers. They are distinguished from normal
completed calls. The cumulative suite requires17080973 normal cases and270 terminal
scenarios before final reporting. All340 repository tests,provenance/database/
export audits and normal staged/commit gates are required. Final literal-index
link/layout/native evidence is bound by build/menu-vehicle-teardown-final-receipt.json.
Original absolute placement,two clean identical images,remaining reconstruction
and full game acceptance remain unfinished.
