# Resource name-list formatter and neighboring managers

RVA `0x607D0` is the complete137-byte `Gfx_FormatPrimitiveNameList` in the existing
`graphics_resources` owner. Historical name and filename remain unknown. The
complete adjacent managers at `0x60860` (646 bytes) and `0x60F90` (539 bytes) are
inspected and remain analyzed/unsourced. Only the formatter is reconstructed.

## Original identity, instructions and callers

The project-local discard-only Ghidra launcher checks program identity before
reading complete regions and requesting entry xrefs. Independent PE reads bind
all requested bytes and complete inventoried caller contexts to target SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The formatter SHA256 is
`6be61c7c03f1ee9b4fe133754cbf5132e1ab2cd642317f4b3c25dbfaa16e028f`.
Its137 bytes include every instruction and normal exit,without exterior alignment.
No Ghidra entry xref or decoded inventoried direct CALL/JMP targets the formatter.
Whole-file entry-address pattern checks do not establish absence of computed calls.
The separate CRT memmove caller observations remain bound in the same inspection
receipt; no CRT instructions or archive object are installed.

All formatter references name existing views: primitive control `0x51FE98` and
its capacity/records at +8/+12, and named control `0x5203B8` with its records at
+12. A primitive slot holds a DWORD ID list; each ID selects a named descriptor,
whose name pointer is at offset0. There are no calls, new address correspondences,
storage definitions, public type changes or compiler profile changes.

## Preserved native behavior and bugs

The formatter reads its signed ID before allocating one four-byte private slot,
compares the live capacity before saving ESI/EDI, and accepts only 0<ID<capacity.
An invalid ID writes output[0]=0. A valid ID loads its ID-list slot but tests the
**uninitialized private DWORD** to decide whether to format. A zero gate writes
only output[0]=0. It is not a NULL-ID-list check, and the slot load still occurs
before the gate branch. A nonzero gate first zeros output[0], then unconditionally
processes the first list ID, even if that ID is the zero terminator.

One signed32-bit cursor is shared by output and every source-name read. The
second name starts at name[output_length], including any separator, rather than
name[0]. This can skip an earlier NUL and read the defined bytes beyond it. At
each new component the code reloads the named records root, fetches the record
and its name pointer even when the cursor has reached255, and only then skips
the byte-copy loop. It advances the ID pointer and checks the next DWORD once.
Every additional component writes a dot and increments the cursor without a
255-byte bound; the final NUL is equally unchecked. Names, output, ID words and
roots may alias. No bounds, initialization, corrected name cursor, NULL guard,
ID validation for component IDs or safer string helper is introduced.

The zero/invalid-ID output store occurs after restoring both saved registers but
before releasing the four-byte private slot. The active path's final store occurs
before those restores. These stack/register distinctions also hold at faults.

## Complete production producer

Five complete-owner C forms emit140..143 bytes. They add a saved register and
change the scratch-test/slot-read/byte-copy/exit ordering; the original while
form also duplicates the live next-ID read. Signed/unsigned cursor and volatile
name variants remain different. The documented symbolic exception emits all137
bytes with verified DIR32 targets. Its checked24-byte private ABI view records
two saved registers,the untouched gate,return and original two arguments; it
adds no runtime data or invented padding. The original live scratch read is
preserved rather than expressed as a C undefined-value equivalence claim.
There is no instruction blob, comparison exception, altered extent or lost check.

The neighboring646-byte primitive-list manager uses existing allocator/growth,
default/copy and named-operation callees. The539-byte legacy named manager has
unsafe signed-ID validation and clears the entire records root on its removal
path. Their full behavior and producers remain unfinished; their original code
is retained as evidence, not counted as reconstructed or matched.

## Validation scope

Full completion and the normal fresh actual-index gate preserve all805 earlier
matches and1105 complete code bodies. The new137 bytes raise the relocation-aware
count to806 and unique matched bytes to190159. Differences remain297,blocked
comparisons zero,and unreviewed candidates fall from28 to27. Original source
order covers1106 complete code bodies from121 code owners;four numeric producers,
five code-free metadata objects and114 imports remain checked. Existing headers,
data,public offsets,original assets and unrelated source are unchanged.

A separate source-linked observer explicitly seeds the observed incoming scratch
word before the call. Its2864 normal cases cover zero/nonzero/high-bit gates,
signed invalid IDs,three x87 precision/four rounding modes,both DF and incoming
x87 depths,the first zero component,1..32/255/256/257/300 components,source names
with NUL at0/1/7/254/255/256/300,post-NUL reads and separators beyond255. Independent
byte-sequence slicing generates228 immutable expected-output fixtures. Closed-form
output/name overlap,output/ID alias and publication into the live named root are
also checked. Original uninitialized state is tested as controlled incoming bits;
no assertion treats arbitrary caller stack contents as initialized application state.

Ten real access-violation cases check original PCs,access kind/address,ESP,saved
registers,DF and preceding output: invalid/zero-gate stores,the pre-branch slot
load,initial output publication,NULL ID list,NULL named record,source read,the
post-limit record fetch,separator overflow and final-NUL overflow. These supplement
all16796269 prior normal cases and52 prior terminal scenarios,for totals16799133
and62. Existing full tests,fidelity,database/export and preservation/layout audits
remain required. The database history is append-only and both dashboards derive
from the same current snapshot.

This137-byte component match is not complete game execution or original absolute
layout. Memmove remains373 versus334,matrix5EA20 still differs by11 bytes,297
other differing results remain unfinished,and two clean identical builds plus
exact executable equality have not been established.

## Subsequent legacy-manager reconstruction

The legacy539-byte entry60F90,analyzed but unsourced in this formatter batch,
is now separately reconstructed as `Gfx_LegacyNamedPrimitiveOpNative`;see
`windows_resource_legacy_named.md` for current full-region/compiler/native proof.
The646-byte60860 manager remains analyzed and unsourced. The formatter's own
137-byte producer,private gate and every existing match remain unchanged.

## Subsequent primitive-list source reconstruction

The646-byte60860 manager now has a complete645-byte symbolic producer;see
windows_primitive_name_list.md. It remains different because the initial stack
store omits one original zero-displacement byte. Earlier unsourced statements
describe the earlier batch;strict byte matching remains unfinished.

The [reviewed C formatter](../ports/resource-names.md) preserves the incoming scratch word under the pinned compiler, the slot read before the branch and the shared cursor. The current contract records which aspects of the original frame it covers.
