# CDP register ABI and writable dispatch metadata

The [current Windows CDP review](../formats/cdp.md) covers the C header
parser, public wrapper and decoder. The register interface and compiler
constraints described below refer to the original and archived builds.

## Historical matching evidence

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline7aa6d43:783 relocation-aware matches,303 different,zero blocked and44
unreviewed. Menu owns decoder99ABC/217,wrapper12610/48 and packed34-byte stream.
Original decoder source filename remains unknown. Fresh identity-first Ghidra
reads cover both complete bodies,all256 dispatch entries,the saved stream slot,
real callers and affected literal consumers.

The decoder receives its stream in EAX,preserves six other general registers
with PUSHAD/POPAD,and returns EAX0/1. The old pinned C body is252 bytes and uses
cdecl;its legacy GNU-only attributes are inactive in VC42. This register ABI and
byte/WORD modular loops justify the symbolic assembly exception. Ordinary C
initializers generate the writable dispatch table:opcodes0..245 target the literal
handler at body+152;246..255 target+28,40,49,58,67,76,92,111,130,161. Every target
is an authenticated instruction boundary in the complete217-byte body. No original
instruction bytes,data blobs or pointer bytes are copied into the production
source. The metadata producer owns the256-pointer table with a const/volatile target
view;the cells remain writable. Pre-existing decoder declarations generate no
local storage/instructions in the naked body and retain compiler context.

The saved-stream definition retains its exact volatile pointer type and gains an
explicit null initializer. The complete code-free C producer places it immediately after the table at+1024;
the source view is1028 writable bytes. A conditional header view declares only the
external code address as a byte array in this producer;the real function remains
defined solely in the complete menu owner. Accepted function-pointer arithmetic
initializers in the first candidate lost every addend under pinned VC42 and were
rejected. The explicit address view preserves every actual DIR32 addend. The complete initializer and all256 actual
DIR32 function references/addends require independent validation against original
metadata and the entire matching decoder. The table remains mutable and live.
Original odd absolute addresses499B95/499F95 and the decoder's non-executable
writable .data placement remain layout work;source code currently compiles to a
normal executable function contribution.

Four complete-menu wrapper C forms use a volatile result and cached stream local,
plus an EAX register-call boundary. All naturally generate the original48-byte
body,including the8-byte frame and full zero-displacement stack accesses. No
padding or forced instruction encoding is introduced. Public signatures,stream
fields,qualifiers and prior assertions remain;the existing EOF assertion also
checks saved-stream pointer and WORD widths.

Compiler context renames the notification zero to$T28654 at readonly9+1080. Its
original FCOM operand remains479140 and the entire1528-byte readonly contribution
is unchanged. Historical$T28655 is now the pooled0.01 at readonly9+1088. Original
page-frame FADDs40ABBF/40AD56 use479200,whose full binary64 value agrees. Timer
routines originally materialize the same value using two immediate DWORD halves;
their differing source functions are not upgraded by this correspondence. No
other current code owner defines the new/requalified private names. Old matching
runs retain their original source/config/evidence hashes;all established matches
must still pass fresh complete comparisons.

Validation records785 relocation-aware matches (+2),301 different,zero blocked
and44 unreviewed,with186456 unique matched bytes (+265). All783 old matches
are preserved. Of1089 code bodies,1057 instruction/reference tuples are identical;
32 menu tuples change,including private reference renames and compiler-context
changes in already-different bodies. All464 pre-existing non-code contributions
retain full bytes,flags and normalized reference identities. No context difference
is promoted to a match.

All304 Python tests pass,including20 dispatch-span acceptance/rejection tests.
The diagnostic link retains/verifies all1089 complete source bodies and114 imports
with no unresolved or duplicate symbols. It verifies all1028 linked CDP data bytes,
256 HIGHLOW fixups and both complete consumers from independent source/map anchors.
Native checks retain the previous262512 cases and61 terminal fault scenarios,plus
the1475 header cases and11 terminal faults. New decoder coverage adds1248 cases
and176004193 checks:all256 opcodes,both inherited DF states,direct register and
real wrapper calls,preserved registers,zero-byte/WORD count wraparound,frame/loop
edges,closed-wrapper returns,source/output/header overlaps and8 live dispatch or
saved-stream mutations. The decoder compares complete140000-byte arenas and1028
control bytes against an independent semantic model. Malformed decoder terminal
faults and complete game execution remain untested. Literal actual-index outputs,
current exports,preservation/layout checks and the normal staged gate are retained
with the batch receipt;native observers do not substitute any production callee. Production support now retains120
complete code owners,four complete data producers and five code-free metadata
objects;the CDP producer is linked once and contributes no instructions. Relocation-aware matching and this
metadata span do not certify original absolute layout,two identical clean builds,
native game acceptance or exact executable equality.


The debug numeric-span batch requalifies these two contextual names as$T28657
(zero,readonly9+1112) and$T28658(0.01,readonly9+1120). The explicit32-byte
readonly insertion moves both old cells by32 without changing their bytes or
original addresses479140/479200. Fresh complete-owner/object and original-data
reads are in windows_menu_debug_schedule.md and build/menu-debug-authentication.json.
The CDP recipe changes only these two exact names; all original numeric/operand/
readonly/absence-of-relocation/complete-consumer checks remain mandatory. The
217-byte decoder,48-byte wrapper,1028-byte writable span and all256 source
function-pointer addends are unchanged. Historical names above describe the
earlier source context,not interchangeable aliases for other private cells.
