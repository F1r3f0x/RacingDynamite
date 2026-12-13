# Windows DirectInput keyboard initialization matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner: complete decomp/src/input.c; original source filename unknown.
Baselinebd62b85:731 relocation-aware matches,353 differences,zero blockers.
Affected complete region: Input_InitNative55AC0/406. Fresh project-local read-only
Ghidra calls get_program_info first, checks identity, reads the complete body,
original callers, keyboard GUID, format and timer cells. See retained
build/input-initialization-ghidra.json/-ghidra.log and -preflight.log.

The original36-byte local area contains a20-byte DIPROPDWORD and16-byte GUID;
EDI is saved below it. The GUID's first DWORD is read before local allocation.
DirectInputCreateA receives instance,version300,global output and null outer.
CreateDevice,SetDataFormat,SetCooperativeLevel(flags6) and SetProperty(numeric1,
20/16/0/0/32 descriptor) require exactly zero HRESULT. Each failure returns0
without releasing or clearing published interfaces. Live interface/window loads,
output aliasing and unwritten successful outputs retain original behavior.
Acquire publishes acquired1 then clears it only on negative result; initialization
continues and ultimately returns1 even if acquisition failed.

The original fills16 character DWORDs withFFFFFFFF, clears the end byte,
clears64 press-event and64 held DWORDs, then interleaves256 byte-edge/DWORD-repeat/
byte-latch clears. The three REP operations inherit DF; the scalar loop advances
forward regardless of DF. No CLD, clamping or fault repair is introduced. The
original reads two caller slots late and publishes repeat values/epoch and clears
both timer fields. Several original callers supply no arguments; their existing
caller-slot behavior is retained, not repaired into new defaults or a new ABI.

Original code operands bind keyboard GUID479548 and data format478760. The six
format fields are24,16,2,256,256,pointer477760. All256 pointed16-byte records
contain GUID pointer479518,offset=index,type=8000000C|(index<<8),flags0. The
479518 GUID and479548 keyboard GUID agree with the existing semantic C fields.
These four correspondences come from original instructions and decoded numeric
metadata; no address is inferred from candidate instruction operands. Format and
objects reside in original readable executable .text; current source const data
is readonly non-code. Final original section placement remains unfinished.

Twelve complete-unit C variants remain416 or420 bytes: declaration order and
code-free barriers do not recover the complete register/stack schedule. The
unbarriered compiler additionally distributes volatile byte-array clears into
two REP operations before the repeat-counter loop. Original interleaving/fault
order and inherited-DF writes are not inferred from that C output. All candidate
commands, logs, object/input hashes and honest comparisons are retained in
build/input-initialization-c-trials.json. The documented symbolic exception
recovers the complete406 bytes. A private52-byte frame view checks property4,
GUID24,return40 and late arguments44/48; all36-byte area and SDK vtable/field
constants derive from existing named types/offsetof/sizeof. No backing, padding,
byte directives, copied instructions, guard, CLD or substitute API is introduced.
Existing headers, qualifiers, assertions, function ranges and flags remain.

The four semantic data components total4152 bytes: two16-byte GUIDs,256 sixteen-
byte object records and one24-byte format. The original and compiled numeric
fields and257 pointer relocations are independently audited, including the
linked pointers. Their source const data is not a recreated original executable
section recipe. Existing timer COMMON storage is retained; its original file-
backed placement and the original executable's full layout remain unfinished.

Required full completion must preserve all731 established matches and add406
unique code bytes:732 relocation-aware matches,352 differences,zero blockers,
175276 matched bytes. Paired original/source execution uses complete pinned
external DirectInput/COM input fixtures, not production substitutes or native
DirectInput/game acceptance. Preserve HRESULT0-only failures, unwritten outputs,
live pointer replacement, Acquire failure continuation, late caller arguments/
clock, all cleared state and callback-visible partial fault publication. Final
staged gate, required tests, fidelity/provenance/export, code/data and production-
link/layout audits must pass. Original absolute data/layout, other unmatched/
unreviewed routines and exact executable equality remain unfinished.

## Placement of the keyboard format in the production link

In the authenticated Windows image, both input initializers (RVAs 0x55ac0 and
0x55c60) push VA 0x478760 before calling SetDataFormat at VAs 0x455b5a and
0x455cfa. The descriptor ends immediately before the DirectInputCreateA thunk.
Its final pointer names 256 object records at VA 0x477760, four bytes of INT3
padding after the GetDeviceCaps thunk. Each record's first DWORD points to the
key GUID at VA 0x479518. All 257 pointer fields carry HIGHLOW relocations.

VC4.2 compiles the array and descriptor together in the input translation unit.
A data_seg pragma isolates them from the two GUIDs. LINK ignores an ordinary
data section in its order file. The link recipe changes only COFF section
metadata on a copy of input.obj to make the compiler's eight-byte-aligned
contribution an orderable RX .text COMDAT. Its order key is the first external
after the section definition, g_nativeKeyboardFormat. The compiled section
payload, symbol offsets, all relocations and all function contributions stay
intact. The link checks both neighboring thunks, padding, every scalar and
pointer field, and the HIGHLOW sites against the recovered layout. The
historical build mechanism and absolute placement are still unknown.
