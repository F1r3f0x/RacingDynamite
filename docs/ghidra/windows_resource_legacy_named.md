# Legacy named-resource manager

`Gfx_LegacyNamedPrimitiveOpNative` occupies the complete539-byte original region
at RVA `0x60F90` in the existing `graphics_resources` owner. Historical name and
filename are unknown. The former analyzed/unsourced entry gains a complete
producer;the distinct646-byte primitive-list manager60860 remains unfinished.

## Authenticated original and dependencies

Identity-first,discard-only Ghidra inspection through the project-local launcher
reads all539 entry bytes and complete bodies of its six actual callees. All1304
bytes agree with independent PE reads of target SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The original region SHA256 is
`3b4153830d297745e0c123de5ef4249589bd58964d8be9d4993497a033167a75`.
Ghidra reports no entry xrefs;decoding complete inventoried code finds no direct
entry CALL/JMP. Whole-file address-pattern scans do not rule out computed calls.

All addresses are existing correspondences: named control5203B8 with cursor+0,
capacity+8 and records+12;AllocBytes45F4A0/21,GrowPointerTable45F560/133,
FreeBytes45F8B0/18,CopyAllocatedString460480/72,CopyPrimitiveParameters460D70/102
and the real NamedPrimitiveOpNative460DE0/419. No globals,header layouts,storage,
new address binding,source split,compiler profile or comparator rule is added.
The460DE0 callee remains different;its execution is a real source dependency,
not a claim of original equivalence for that entire transitive closure.

## Original behavior and bugs retained

NULL descriptor enters removal when **ID>0 OR ID<capacity**. Positive IDs bypass
capacity validation;zero/negative IDs can also index the records root. There is
no NULL-record check. The code frees the record's name and parameter pointers,
reloads the root/slot,frees the record,then clears the entire records root rather
than its slot. The old slot retains its freed pointer. Cursor lowers to the ID
only when its signed old value is greater. Only ID<=0 with capacity<=ID rejects.

For non-NULL descriptors,explicit nonzero IDs require 0<ID<capacity. ID0 grows
when cursor>=capacity,then delegates to the actual419-byte460DE0 operation with
the same descriptor/ID0;it does not recurse into this legacy entry. With room,
it measures a nonempty source name through at most128 bytes,then scans a cached
records root under a live signed capacity. NULL slots and NULL name pointers are
skipped. Character comparisons run until mismatch or the measured length,but
the final test uses the **name length**,not the matched-character count. Thus
it selects the first live named record even on mismatch or an empty candidate.
Those apparently useless reads still fault and are preserved. A hit leaves the
allocation cursor unchanged,including when the hit is slot0.

NULL/empty input names or no live candidate select the current cursor and advance
the cursor across subsequent occupied slots. They do not first validate that the
chosen slot is empty. The selected slot allocates77 bytes when NULL;replacement
frees name,zeros that field,frees parameters and zeros that field. The root and
slot are reloaded before a forward19-DWORD/one-BYTE copy. The copied name and
parameters are cloned by real source helpers. Owned fields at+37/+41 remain
copied input bits;this function does not repair them. Self-aliasing replacement
therefore copies the already-zeroed name/parameter fields. No hash-pair insert or
remove is added to the legacy non-growth paths. Incoming DF and x87 state are
not sanitized;the REP copy retains its native direction and fault schedule.

## Complete production producer

Six complete-owner C forms emit505..530 bytes. Plain/volatile private frame,
struct frame,volatile length,byte qualifiers and ordered word-copy variants still
have different extents and schedules. The adopted symbolic exception emits all
539 bytes with real symbolic calls and native branches. A checked36-byte ABI view
derives four saves,two original private DWORDs,return and two arguments;existing
packed77-byte descriptor and parameter+33 checks remain. The pinned compiler
rejects nested-member offsetof as an enum constant;the equivalent sum of the two
checked component offsets is used. No check is removed or weakened.

No opcode arrays,original archive bytes,extra padding,shortened regions,alternate
callees or comparison exceptions manufacture this match. Every prior1106 code
body and806 match is preserved;the additional authenticated order row covers the
whole539-byte producer. Numeric data,headers,public offsets and old mappings are
unchanged. Full completion records807 relocation-aware matches,297 differences,
zero blockers,26 unreviewed and190698 unique matched bytes.

## Native and workflow scope

A separately compiled observer links every complete production owner and real
metadata/import component. Its3564 new normal cases cover signed rejection,
NULL/empty names,all parameter packet outcomes,new/replacement records,lookup
mismatches and NULL holes,128-byte measurement boundaries,slot-zero hits,cursor
scan bounds,positive/zero/negative removal,whole-root clear,self-aliasing and
actual growth delegation. Real allocating/freeing paths run with DF clear;
no-call paths exercise both DF values and all three x87 precisions/four rounding
modes/both incoming stack depths. Copied ownership words and surrounding slots
are checked. Hardware execution observations bind168 actual root free calls in
argument/return-PC order and32 real growth delegations with their original
caller stack and arguments. The observer changes no production helper result.

Twelve real terminal access violations check original instruction PCs,access
addresses,DF,stack,registers and prior publications: unchecked positive/negative
removal,NULL removal record,replacement header,allocation publication before
source copy,name-zeroing before a parameter read,name measurement,candidate-byte
comparison,candidate header,backward REP read fault after its first write,and
the fully matching string/parameter helpers after all77 descriptor bytes publish.
The copied owned fields remain visible at those last two child faults.

Together with16799133 prior normal cases and62 faults,the new totals are16802697
and74. The304 tests,fidelity,database audit/export checks,preservation/layout
audits and normal fresh actual-index staged gate remain required. Matching history
is append-only;SQL/JSON exports and both dashboards share the current snapshot.
Diagnostic linking retains1107 complete code bodies from121 owners,four numeric
producers,five code-free metadata objects and114 imports. Successful diagnostic
linking is `linked_unverified`,not original absolute layout or whole-game execution.
Memmove373/334,matrix11 differing bytes,297 other differing results,remaining
unsourced code/metadata,two clean identical builds and exact image equality remain
unfinished.

## Subsequent complete callee match

The419-byte60DE0 operation is now matched in its complete owner;see
windows_named_primitive_operation_match.md for current producer/context/native
evidence. Earlier differing-callee statements describe the earlier batch. No
legacy,hash,pair,copy or countdown producer loses its established match.

The [reviewed C manager](../ports/legacy-named.md) preserves first-live selection, removal of the table root, forward record copying and the delegation path under ordinary cdecl entry conditions.
