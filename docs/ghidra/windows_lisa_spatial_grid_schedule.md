# Reviewed object-grid C port

The earlier assembly exception below is historical. The complete function is now
assembly-free C under the behavioral gate. See [allocation order, evidenced wrap
behavior, native caller boundary and exclusions](../ports/lisa-object-grid.md)
and [the reviewed contract](../../tracking/behavior/0x46ca0.json). Historical
instruction schedules and byte counts do not constrain the C compiler's private
frame or register allocation. The retained evidence below is not a new verdict.

# Complete spatial-grid allocation schedule

Owner lisa,complete production decomp/src/lisa3d.c,RVA46CA0/230 bytes.
Baselinefa15cf7 has819 relocation-aware matches,286 differences,zero blockers
and25 unreviewed candidates. Target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original full-function SHA256 is
ca772f7e95767b59526b76066e1ad804e0f8a502188f6cf13e0ecbd043e61618.

Identity-first discard-only Ghidra inspection is retained in
build/lisa-grid-schedule-ghidra.log. Independent PE authentication checks all five
complete reads,the78 original instructions,real calloc and both inventoried
callers. No analysis changes are saved; absence of other inventoried calls does
not exclude indirect/uninventoried consumers. Existing lifecycle and dynamic-object
evidence establishes globals,the42-byte object layout and existing allocation graph.
No new address correspondence,code region,capacity,header or compiler option is added.

## Compiler evidence and exception

Twenty fresh complete-owner C trials are retained in
build/lisa-grid-schedule-C-trials and lisa-grid-live-counter-C-trials. They vary
countdown versus indexed traversal,live height,explicit publication increments,
early counter lifetime and height-publication placement. They emit229..234 bytes
rather than230. All23 established LISA matches survive. No C trial is adopted.
The baseline231-byte source emits an extra unsigned loop guard and a different
register/read/store schedule. Matching extents alone would not resolve that.

The documented exception uses symbolic assembly to retain the native argument,
allocation/publication and fault-frame schedule. LisaGridFrame describes only
four saved registers,return and three existing arguments; it allocates no runtime
storage. Every field,width,32-byte frame and42-byte record size remains asserted.
The complete230-byte COMDAT agrees with all original instructions and actual
callee/global references. No byte directives,padding,helper substitution,original
object insertion,truncation or comparator change is used.

Width is read before any save. Height is read after EBX/ESI saves; its global
publication occurs between width's CDQ/mask and final signed division correction.
Both dimensions use wrapping add255 followed by signed division by256. Grid
allocation uses their wrapped product. Object count is read from the caller slot
after the first real calloc,before its argument cleanup; two later allocators
receive the cached count,count+5 and42-byte record size as originally ordered.
No count clamp,overflow repair or early allocation-failure return is introduced.

The free-list and grid globals are reread after all three allocators. Owned-list
root/count are also late reads. The count advances twice,objects are published,
then count advances once before next-slot and count publication. All three owned
entries are attached before any null-result branch. Failures return-1 without
rollback. Only a signed-positive count enters the native countdown. Slots receive
successive42-byte object addresses; the terminal FFFFFFFF word is stored even for
zero or signed-negative counts. EAX is cleared and EBP/EDI restored before that
store. This partial-fault state is part of the complete match,not an added guard.

## Validation scope and remaining work

Focused whole-owner comparison has24 matches and75 differences. All23 old LISA
matches remain. Removing the C body changes compiler allocation in42 other LISA
bodies whose source statements are unchanged; they remain different. Two other
raw-identical bodies rename scoped targets. Runtime non-code contributions,all
public offsets,other production sources,headers,existing assertions and policies
must remain unchanged in the full and literal actual-index audits.

The new native observer uses real HeapInit,calloc,malloc and free,with all1108
complete production bodies linked. Its6048 cases combine six nonnegative widths,
six heights,seven object counts,twelve masked x87 controls and two incoming stack
depths. It checks dimension/count/publication results,all logical grid zeros,
every42-byte object,every free-list entry/sentinel/four trailing slots,owned-list
canaries,ABI and FP state,then frees the actual allocations and validates the heap.
DF is clear. Negative/overflow counts,forced API failures,asynchronous mutation
and new terminal-fault probes are outside this observer's scope. Complete original
instruction/reference equality establishes the function match; bounded native
observations do not replace it. The full prior native suite is rerun with current
objects. Historical successful receipts do not validate this batch.

Workflow completion,312 tests,fidelity,DB audit,export checks,the staged rebuild
and normal commit hook remain required. SQLite history stays append-only and both
dashboards are exported together. Fresh source-built production links retain121
code owners,four numeric producers,five code-free metadata objects and114 imports.
The cleanup/grid pair can recover its original342-byte relative span,334 complete
code bytes and eight natural linker alignment bytes. Original absolute placement,
285 other differences,25 unreviewed candidates,remaining metadata,two clean
identical builds and full native game/executable equality remain unfinished.

Independent inspection of resource rotation5EA20 in this batch retains its
complete282-byte output and11 arithmetic operand differences. The existing
zero-displacement/x87 compiler constraints remain concrete unfinished work; no
rotation source,profile,data,mapping or result is changed by this batch.
