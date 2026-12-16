# Menu model stream loading

`Menu_LoadModelChunks` (original RVA `0xFFE0`, 397 bytes) has a complete,
assembly-free C body in the existing `decomp/src/menu.c` owner. Its signature
remains caller-cleanup `int32_t(const void *, const uint32_t *, const uint32_t *)`.
The measured pinned VC4.2 command is `/TC /O2 /Gy /Z7 /G5`. The C body is
401 bytes; registers, instruction selection and image layout are not acceptance
requirements. No helper, storage, header or build owner moves. Obsolete assembly
frame offsets were removed; canonical sprite/pointer size checks remain.
Other function bodies are unchanged.

## Observed behavior

The function creates the `Script Player` pool using the original 14-byte
NUL-terminated name, publishes its ID, and returns `-1` on failure before
dereferencing the supplied inputs. It copies at most sixteen nonzero sprite words, leaves the
remaining destination words untouched, and reads the next source word before
checking capacity again. A seventeenth-word first fault therefore follows
sixteen publications. Overlapping inputs retain their live reads.

The stream recognizes `li00`, `li01`, `li02`, `li03` and `lixx`. Unknown tags
return `-1`; lengths and pointer advances remain unchecked and wrap at 32 bits.
The capacity globals are not reset. Child parser failures are ignored, and the
chunk length is read again after each child returns.

Four raw `Mem_Alloc` calls request signed size A divided by four with truncation
toward zero, size A, size B, then `li00_count * 12`. Capacity and pool reads stay
live. Returned pointers are published, including NULL on failure; previous
allocations and pool state remain attached. No calloc or error cleanup is added.

Before any `li01`, the real descriptor parser copies the stack word left by the
preceding allocation into both sequence fields. Native controls require that
value to be an actual return site immediately following a CALL to `Mem_Alloc`.
Code addresses are normalized only after checking that relationship; those
fields are not zeroed or replaced with a fixed address.

The actual scene CALL at original VA `0x40CB40` supplies texture pages as lookup
and shade pages as sprite input. Native fixtures copy the two shade pointers
and retain the other fourteen sprite words. A synthetic `li03` B-index of seven
reads that retained word. This establishes the caller binding and retention
behavior, not that ordinary assets use that index.
[Complete caller authentication](../../build/menu-model-load-next/whole-scene-caller-authentication-v1.json).

## Reviewed controls

[The contract](../../tests/menu_model_load/run.py) compares 203 identical-input
cases against the authenticated original, repeated independently: 197 returns,
four first faults and two cycles stopped after eight observable helper calls.
It executes real original size/model-parser helpers; creation and allocation
responses are controlled services. Independent checks cover lookahead/tails,
all tags, allocation order, ignored child failure, partial workspace failure,
live pool/capacity changes, signed division, backward traversal and post-child
header reloads.

There are 120 native whole-scene scenarios: five profiles across twelve masked
x87 modes and empty/two-value stacks. Actual files, heap/pool helpers, texture
and shade loaders, mipmap construction and eleven real dynamic objects execute.
Each runs original, repeated original, then C. Checks include allocation
records, expanded model fields, pointer relationships, camera/object state,
caller ABI, stack guards and live x87 values. Another 24 direct full-pool cases
preserve incoming DF=1 and return on exhaustion without dereferencing null
arguments. They check leaf ABI, unchanged model state and seeded x87 tail. Only the whole
caller's target CALL operand switches to the authenticated 397-byte reference.
All 26 reference operands and actual linked bodies, caller and writable name
are bound before execution.

The function-scoped mutation changes descriptor allocation from `count * 12`
to `count * 16`. It changes 45 model final states and fails native C case 1,
field 45, after two successful original controls. The real allocation record
supplies the first difference.
[Reviewed result](../../build/model-load/0bd56d90005c4a9f9658fe9b13570177/result.json).

Earlier preparation failures remain retained: a worklist-form assertion, absent
expanded-proof source path, observer-only delete-symbol link error, reversed
caller-table expectation and stale assembly enum in a compile-time check. These
were corrected before review without weakening validators, timeouts or target
behavior.
[Caller expectation correction](../../build/menu-model-load-next/scene-v2-caller-arguments-review.json),
[compile correction](../../build/menu-model-load-next/formal-v1-compile-review.json).

## Limits

These scoped controls share current production dependencies; they are not a
native comparison of both complete original programs. Arbitrary malformed
native assets, child heap failure, huge allocations, unmasked traps, private
argument-home/code aliases and concurrent mutation are excluded. DF=1 native
coverage is the full-pool early return. Faults and bounded cycles do not establish
recovery or termination. Heap addresses, uninitialized bytes, FP instruction/data
addresses and fault PC/register context are not semantic comparison fields.

The separate `a698688` whole-game pair predates this conversion; see
[game smoke coverage](../game_smoke.md). No pixel, timing, audio, physics,
multiplayer, progression or exhaustive asset fidelity is claimed. Live progress
comes from `python tools/port_status.py`.
