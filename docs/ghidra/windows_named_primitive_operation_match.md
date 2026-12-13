# Complete named primitive operation

RVA60DE0 is the complete419-byte `Gfx_NamedPrimitiveOpNative` in the existing
`graphics_resources` owner. It was already reconstructed and different;this batch
replaces its405-byte C producer without adding a function,row,owner or code range.
The earlier registration work is historical in windows_named_resource_registration.md.

## Authenticated instructions and callers

Identity-first discard-only Ghidra through the project-local launcher reads the
whole routine,all eight direct callees and complete inventoried caller regions.
Independent PE authentication checks all9105 requested bytes against Windows
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The419-byte original SHA256 is
fdff044c6897fa75554edde628d92840899d25f9d31c864a79936f31f1eb1260.
Ghidra reports five callers;decoded inventory control flow verifies seven CALLs:
4609E1,460B27,46103B,46333B,463500,464AF2 and468701. Both extra complete caller
regions are explicitly read. Their owners60860,60AF0,60F90,63250,633A0,63CD0 and
68300 remain distinct routines;their reconstruction status is not inferred from
this callee match.

The producer uses existing named control5203B8,pair control520370,77-byte packed
descriptor and eight actual source callees:GrowPointerTable,HashResourceName,
RemoveNamePair,FreeBytes,AllocBytes,CopyAllocatedString,InsertNamePair and
CopyPrimitiveParameters. No address correspondence,backing,public header layout,
compiler profile,range,comparison policy or link-order recipe changes.

## Native behavior retained

NULL descriptor removes only 0<ID<capacity. A live record's current name is hashed,
its index entry removed,and its name/parameter pointers freed in order. The root
and slot reload before the record free and again before the zero-slot store.
An empty slot still calls the real free wrapper with NULL. Cursor lowers under
the original signed comparison. The root itself is retained,unlike the separate
legacy manager. Missing names still fault inside the real hash helper.

Non-NULL ID0 captures the cursor,grows and retries when cursor>=capacity,then
advances the live cursor across subsequent occupied slots. Explicit negative or
out-of-capacity IDs reject. A captured slot receives unchecked77-byte allocation;
the root/record reload before the19-DWORD/one-BYTE REP copy. Replacement captures
its old record,hashes/removes its index entry and frees current prefix pointers
without zeroing those fields. The copied name is cloned,hashed and inserted into
the real pair index before the parameter packet is cloned. Owned words at37/41
remain copied input bits. Original NULL-name faults,partial publications,aliases,
raw signed/wrapped state,zero-ID sentinel anomalies and resize-count inflation
remain. No validation,rollback,ownership repair,DF change or replacement helper
is added.

## Producer and compiler context

Six fresh complete-owner C forms emit405..449 bytes;declaration/input caching,
volatile record,struct/word copy and empty scheduling-barrier variants do not
match. One cached-input form also regresses two earlier matches and is rejected.
The symbolic producer matches all419 bytes using a checked28-byte cdecl view:
four saves,return,two original arguments,existing16-byte controls and parameter+33.
There are no copied opcode bytes,data opcodes,extra padding or lost assertions.

Placing the new definition at its former source position changes one SIB byte
in the matched82-byte countdown60AF0. Five equivalent C countdown forms fail to
retain that encoding and are rejected. Moving the definition to the end of the
same complete translation unit,with its ordinary declaration at the former
position,retains **all807 prior matches** and leaves the countdown C unchanged.
The existing authenticated linker order still supplies original region order;
internal COFF section numbers are compiler identities,not source-linked RVAs.

All1105 other prior bodies remain byte-identical. The already differing469-byte
TGA633A0 producer has nine context bytes changed by consistent EBX/EBP renaming
within offsets177..1A7;its C source is unchanged and its original479-byte extent
still fails strict comparison. This context effect is explicitly audited and
recorded,not labeled a new match. All other old code/reference tuples,headers,
numeric contributions and public relative offsets remain. Section correspondence
is checked by complete COMDAT ownership when the definition order changes.

## Native and completion scope

A separately compiled observer links all real production objects and imports.
Its3004 new normal cases cover signed rejection,zero IDs,insert/replace/delete,
empty/high-bit names,five packet outcomes,cursor holes,growth/retry,empty-slot
removal,and recursive pair growth/count inflation. Real source heap and all eight
callees execute. Hardware observations verify original caller PCs,arguments,
stack,free ordering and insertion after name publication but before parameter
cloning. Forty-eight pointer-growth calls execute;four nine-entry resize batches
retain the observed64-slot/count26 state and count17 after removal. Zero-ID counter
state is checked before fixture reset. Allocating paths use DF clear;control-only
paths exercise both DF and all x87 precision/rounding/depth configurations.

Fourteen real access-violation scenarios cover slot reads,NULL/guarded old names,
allocation before copy,readonly allocation publication,old-parameter reads after
free,cursor scanning,string/hash/packet helpers and pair remove/insert ordering.
Original PCs,access kind/address,physical stack,registers and prior publications
are checked. These supplement16802697 prior normal cases and74 terminal scenarios,
for totals16805701 and88. The full304 tests,fidelity,database/export and strict
actual-index regression gate remain required. The source image and a controlled
COFF-debug link companion independently retain/verify all1107 production bodies.

Full completion records808 relocation-aware matches,296 differences,zero blockers,
26 unreviewed and191117 unique matched code bytes. SQLite history is append-only;
SQL/JSON exports and both dashboards share the current snapshot. The diagnostic
link still uses121 code owners,four numeric producers,five code-free metadata
objects and114 original imports. Memmove373/334,matrix11 differences,unsourced
code/metadata,original absolute layout,two clean identical builds,native game
acceptance and exact executable equality remain unfinished.
