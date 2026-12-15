# Primitive name-list manager (byte match unfinished)

RVA60860 is the complete646-byte `Gfx_PrimitiveNameListOpNative` in the existing
`graphics_resources` owner. Its former unknown/analyzed inventory row is now
source-backed. The symbolic producer is645 bytes and **different**, not matched.
No original range is changed and no padding or opcode bytes are installed.

## Original evidence and dependencies

Identity-first discard-only project-local Ghidra inspection reads the whole body
and all six real callees. Independent PE authentication checks all1385 bytes
against original Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The whole646-byte routine SHA256 is
1eb84b4cc5448f726e623b47e611860499a6f47b763d7148d91fc22f74035e4d.
Ghidra entry xrefs,decoded complete inventory CALL/JMP targets and whole-file
entry-address patterns find no caller. This does not rule out computed callers.

All references already have authenticated identities: primitive control51FE98,
named control5203B8,GrowPointerTable5F560,FreeBytes5F8B0,AllocBytes5F4A0,
CopyNamedPrimitiveDescriptor60CF0,NamedPrimitiveOp60DE0 and
FreeNamedPrimitiveDescriptor611B0. No address correspondence,storage,header,
compiler profile or comparison policy changes. One original-order entry adds
this complete producer to the existing source-link recipe.

## Behavior and known bugs

NULL input accepts signed 0<=ID<capacity,including zero. It frees only the current
ID-list allocation,reloads the primitive root,zeros that slot,and lowers the
cursor under a signed comparison. It never decrements named reference counters.
Non-NULL explicit negative/out-of-capacity IDs reject. ID0 selects the current
cursor,grows the real pointer table and retries if necessary,then scans following
slots and publishes the next cursor before reading the input bytes.

Names are mutable,dot-separated strings. Each component scans all named slots
from zero against live capacity. After a character mismatch,the code accepts the
candidate if its character at that mismatch position is NUL. Thus named `a` can
match input `ab`;an empty candidate can match any component. Found IDs append to
an unchecked100-DWORD private stack list and their current reference counter at
+4 increments with wraparound. The table root reloads for the actual increment.

No match at the capacity boundary calls the real default descriptor copier,
increments its copied counter,and reads the separator byte. It writes a temporary
NUL,assigns the descriptor name to the current input suffix,then **restores the
separator before** the real named-operation call. The new name therefore includes
the remaining dotted suffix. It frees the temporary descriptor's actual owned
pointers and appends the returned ID without checking success. Copied owned fields
in the registered descriptor can consequently dangle;they are not repaired.

An empty initial or trailing component is still processed. Negative named
capacity skips lookup and creation,then proceeds through input components and
publishes an empty ID list. Allocation size is wrapped count*4+4;the positive
signed-count path copies DWORDs and appends zero. The old primitive list is freed
only after the new list is built and terminated. The root reloads before final
publication. Input,slots,names and counters remain unchecked and may alias.
The101st matched component overwrites the incoming return address with its ID;
the function can publish a101-entry list before returning to that overwritten
address. No capacity guard,rollback,reference repair or safer parser is added.

## Compiler evidence and concrete remaining difference

Six complete-owner C forms emit590..617 bytes. Plain/volatile count,whole frame,
volatile ID,explicit word-copy and scheduling-barrier forms do not match.
The documented symbolic exception preserves the484-byte local frame and four
saved registers through checked private views: count+16,descriptor+20,ID list+100,
return+500,input+504,ID+508. Existing77-byte descriptor and public layout checks
remain intact. There is no backing or new runtime helper for these views.

The original initial MOV [ESP+disp8(0)],0 is eight bytes;VC4.2 inline assembly
emits the seven-byte MOV [ESP],0. Fourteen displacement expressions and four
mixed C/assembly experiments fail to recover that encoding. Mixed forms either
use EBP-relative locals or add prologues and are rejected. Complete instruction
inspection checks all181 operations,branch targets after the one-byte shift and
all actual external targets. This is an instruction/target audit,**not** a strict
function match: the complete COFF extent still fails645 versus646. No byte is
padded,trimmed,patched or excepted from the production comparison.

The new definition is appended to the complete owner. All1107 earlier function
bytes and resolved targets remain unchanged;compiler-generated private LABEL
names may change while retaining the same complete COMDAT,offset,type and storage.
All467 earlier non-debug noncode contributions,public relative offsets,headers,
source bodies,assets and numeric data remain. All808 prior matches are protected.

## Validation and limits

A separate pinned-compiler observer links all real source objects and imports.
Its2518 normal cases check signed rejection,both DF states and all x87 control
modes on rejection,zero-slot deletion,prefix/empty-name acceptance,dot components,
wrapped reference counters,all1..100-component lengths,cursor holes,old-list
replacement,real table growth,four default-parameter outcomes and full-suffix
name creation. Hardware call observations check the484-byte stack,original call
roles,actual free arguments,four pointer-growth calls and88 named registrations.
The separator must already be restored at each real named-operation entry.

Nine real terminal faults cover source/candidate/slot reads,reference increment,
readonly temporary separator publication,unterminated input,named table access,
readonly final root publication and101-entry return-address corruption. Physical
stack,PC,access kind/address,registers and prior publications are checked. Wine
reports the final return to address1 as a read access violation at EIP1,ESPentry+4;
this is the observed host exception report,not a new production fault policy.
These supplement16805701 prior normal cases and88 terminal scenarios,for totals
16808219 and97. All prior native observations remain required. The304 tests,
fidelity,DB audits,exports and fresh actual-index regression gate also pass.

Full completion records808 relocation-aware matches (unchanged),297 differences
(+1),zero blockers and25 unreviewed (-1). Unique matched bytes remain191117.
SQLite history remains append-only;SQL/JSON exports and both dashboards share the
current snapshot. The source link retains/verifies1108 complete bodies from121
code owners,four numeric producers,five code-free metadata objects and114 imports.
All previous relative-layout groups remain checked. The manager's original extent
and alignment bytes are not claimed equal. Its missing encoding byte,297
differing functions,unsourced code/metadata,absolute layout,two clean identical
builds,native game acceptance and exact executable equality remain unfinished.

The [reviewed C manager](../ports/primitive-name-list.md) retains the original prefix lookup and separator restoration. The supplied oversized input reproduces the original publication and terminal fault in emulation.
