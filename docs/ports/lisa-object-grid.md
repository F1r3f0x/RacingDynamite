# LISA object-grid allocation

`Lisa_InitSpatialGrid` (RVA `0x46CA0`) owns three allocations: grid heads,
free-object slots and 42-byte object records. This is the renderer's object
index; it is distinct from the menu triangle/surface index used for raycasts.

Both dimensions wrap after adding 255, then divide by 256 toward zero. The
wrapped product requests grid-head words. The menu requests `(2000,2000,11)`;
race scene initialization requests `(51200,51200,1500)`, giving 200 columns and
200 rows. The object count is read after the first allocator and then cached.
The next requests are `(count+5,4)` and `(count,42)`, with 32-bit size arithmetic.

There is no early allocation-failure return. After all three calls, the
function reloads the grid and free-slot globals and the ownership root/count.
It publishes the object pointer, next free slot and advanced ownership count,
then attaches all three pointers before checking for null. Failure returns
`-1` without rollback. The menu caller ignores that return; the race initializer
routes `-1` to its fatal out-of-memory path.

A signed-positive count fills the free slots with successive 42-byte object
addresses. Every successful path writes a terminal `FFFFFFFF` word at the
wrapped `slots+count*4`, even for zero or signed-negative counts. No count
validation or overflow repair is introduced. The pinned original CRT's calloc
also multiplies modulo32: count `80000000` requests 20 logical slot bytes and
zero logical object bytes; its sentinel overwrites slot zero. Native controls
exercise this bounded overflow rather than attempting huge allocations.

## Evidence and limits

The complete original 230-byte body and all call/data operands are authenticated
against the game hash. The C body uses the pinned VC4.2 `/TC` command. Direct
original/C controls compare shared reads, writes, allocator requests, final
state, normal ABI and first-fault prefixes. They include dimension/count wraps,
all three allocation failures, state redirection during allocation, ownership
aliases and faults. Compiler-private frame slots, fault-time register restore
order and integer condition flags are outside that comparison.

Native original and candidate controls use real CRT allocations, zero checks,
all object/free-slot entries, the sentinel and four trailing slots, ownership
canaries, heap validation and preserved registers/stack/FP state. The matrix
covers three masked x87 precisions, four rounding modes and empty/two-value
stacks. The actual menu push/call/cleanup span runs at its linked address with
a temporary RET at its reviewed continuation, restored before exit. The [C caller review](../../tracking/behavior/0x29a0.json) supersedes
the original fixed offsets. The grid fixture authenticates the 575-byte
Windows reference and verifies the complete linked C caller against its
relocated object. The argument pushes and cleanup still match Windows.
The first replay stopped at the old length check (570 versus 575 bytes).
The [refreshed fixture](../../tests/lisa_grid/native_calls.py) derives the
span from the unique grid call relocation. Recheck its safety if the
compiler changes the argument sequence or cleanup. This intentionally
excludes the full initializer's asset loading, earlier setup and later calls.
It is not a full-menu or race-finish claim. The paired whole-game checkpoint
at `fb8f379` predates this allocation conversion.

A function-scoped 41-byte-stride mutation must fail differential and native
controls. Native forced allocation failures, unmasked FP exceptions, arbitrary
concurrency/aliases, private-stack aliases and exception recovery are excluded.
Revisit uncovered caller effects with a full game run of the accepted candidate;
revisit allocation-failure continuation with controlled caller error injection.

[Production C owner](../../decomp/src/lisa3d.c),
[original-layout declarations](../../decomp/include/lisa3d.h),
[menu caller](../../decomp/src/menu.c) and
[race caller](../../decomp/src/race_scene_init.c) retain the shared storage and
call interfaces. [Authenticated original body/operands](../../build/lisa-grid-next/authenticated-reference.json)
and [original race-call inspection](../../build/lisa-grid-next/race-caller-review.json)
support the argument and failure-path descriptions.

The [frozen differential controls](../../tests/lisa_grid/oracle.py) cover 863
cases; 276 reject the deliberately wrong stride. The
[native fixture](../../tests/lisa_grid/caller.c) checks 6,120 cases and 24 actual
menu call-boundary executions per passing image. The original reference and C
both pass; the mutation fails on its third native case at the free-slot check.
[Retained original/C/mutation controls](../../build/lisa-grid-next/native-2ba28e803dd8468db78bc80b45bef30f/summary.json).

[Historical installed-source result](../../build/lisa-object-grid/1d289621f8734ccebb546879c03dce2e/result.json) and
[behavioral verdict](../../tracking/behavior/0x46ca0.json) record their respective source,
fixtures, cases and measured compiler command. The final controls include the
entire adjacent shared-state region affected by the tested ownership alias.
