# Complete C sprite-handle schedule

Existing graphics_resources owner,RVA5C830/207 bytes. Baseline00c64b8 has818
relocation-aware matches,287 differences and zero blockers. The complete original
fingerprint is77a47f976fb496d9826b327cdf81fa38f527ee1a1fb3ce7085124b6ab39a0ec7.
Target SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first discard-only inspection covers all95 original resource functions,
complete inventoried callers,the20-byte real handle dispatcher and467-byte HUD
release parent. build/sprite-handle-authentication.json independently authenticates
143 reads and89 direct inventoried calls/jumps. All69 handle instructions occupy
the full207 bytes. ImageOp's actual complete extent remains329 bytes; an extra
419-byte adjacency read is inspection only,never a new region or truncation.
Indirect-call discovery is not claimed complete. Existing dispatch/storage/type
and backend evidence remains in windows_gfx_handleop.md and the image-operation
evidence; its historical behavioral harness is not a matching receipt.

Seven fresh whole-owner C trials are retained under build/sprite-handle-c-trials.
The baseline and repeated control emit192 bytes. Direct cursor decrement alone
emits186; unrolling alone emits213; changing only release-cursor syntax does not
recover equality. Five explicit volatile scratch assignments plus direct volatile
pointer decrement emit207 bytes and match every original instruction/reference.
This is ordinary vintage C,with no new assembly,pragma,profile,helper,address,
storage,header,range,code-order change or removed layout assertion.

The source copies descriptor words1..5 one at a time,in order,after zeroing only
scratch word0. Words6..15 remain live unchanged scratch state. A direct decrement
of the existing volatile cursor emits the original single memory read-modify-write,
then its reread supplies the pop address. A new handle is cleared before the child
call or later fault. Existing zero-ID handles reject before descriptor/cursor
consumption. The actual matched image operation receives the late handle ID and
real scratch address. The result is stored to the handle even when zero; origins
are then read separately from live source words6/7. The selected pointer is returned
even on backend rejection. No rollback,bounds,ownership repair or scratch-tail
sanitization is introduced.

Deletion uses its earlier captured ID in the actual image call,then zeros the
handle,reloads the live cursor,stores the handle there and performs the original
memory increment. Aliases can replace cursor contents before that increment.
The original restore of EDI before the final origin store/free-list store remains
part of complete instruction equality,including fault-time stack distinctions.
Existing12-byte handle,64-byte descriptor,word/field/pointer and backing assertions
remain. Original allocation capacities are not inferred from new tests.

Whole-owner comparison records90 matches and five differences. All89 previous
owner matches survive. TGA loader633A0 and secondary operation5F7B0 remain different
and change compiler allocation despite unchanged source statements. Two other
raw-identical functions rename only scoped code labels at unchanged offsets.
All runtime data,flags,relocations,public offsets,headers and policies must remain
identical. These changes do not qualify the historical compiler identity.

## Validation scope

Workflow completion and normal staged/commit hooks rebuild complete owners,
protect every818 HEAD match,validate all adopted metadata recipes,and append real
reports to SQLite before exporting both dashboards.312 tests,fidelity,DB audit,
export checks and whitespace checks remain required. Fresh production and native
links retain all1108 complete code bodies,four numeric producers,five code-free
metadata objects and114 imports; no production callee is replaced.

The prior native regression suite is rerun against current objects,including the
real image and packing graph. Its16858995 normal cases and141 terminal fault
scenarios retain their existing scope; they do not constitute new exhaustive
sprite-handle or HUD-release coverage. A separate sprite-handle observer remains
unfinished and supplies no validation claim for this batch. Complete original
instruction/reference equality establishes the new function match. Captured
literal actual-index objects are linked and checked again.

Function equality and bounded native observations do not establish arbitrary
concurrency,unmasked FP behavior,full game acceptance,original absolute layout,
remaining data/metadata,two clean identical builds or exact executable equality.
Five owner differences and every other different/unreviewed result remain unfinished.
