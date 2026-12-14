# Settings callback event and publication schedules

The byte-matching trials below are historical. See the
[behaviorally reviewed C callback](windows_menu_restore_settings.md#behavioral-acceptance-in-c)
for the current port and its tested fault and alias behavior.

Existing menu owner,complete decomp/src/menu.c. Original callbacks are
RVA4740/65 (restore settings) and4790/109 (reset ghosts). Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh identity-first discard-only Ghidra reads authenticate both full regions,
real defaults/File_Delete callees,the callback table,the complete1940-byte
controls dispatcher and3307-byte Menu_Tick,seven NUL-terminated paths and the
1431-byte serialized settings backing. PE virtual-tail zeros are distinguished
from file-backed bytes; no file contents are invented for BSS.

Both callbacks read only the low event byte from entry ESP+8. High bits are
ignored;0x106 and0x80000006 activate them. The previous full-DWORD C predicate
incorrectly rejected those events. The public two-DWORD cdecl callback type is
retained. Reset uses an actual volatile byte view of that existing event slot;
the pinned compiler emits the original MOV AL,CMP AL and complete109 bytes.
Seven actual File_Delete calls remain in original order,with individual argument
cleanup,ignored results,and the live control pointer loaded after the last call.

Restore saves the three unaligned DWORD settings at offsets587/58B/593 in
EBX/EDI/ESI,executes the real defaults child,loads the live control pointer,then
restores the three fields and publishes control byte1. Its native65-byte sequence
also retains incoming EAX high bits for non-triggering events. Thirty-six
complete-owner C diagnostics test event views,local/declaration/definition order,
register/volatile qualifiers and real control-pointer liveness. Some C forms
produce65 bytes but allocate ESI/EDI/EBX or EBX/ESI/EDI instead;ordinary volatile
pointer reads can move after the restores. A measured empty assembly compiler
barrier retains pointer-read order but still has the wrong register allocation.
The adopted typed symbolic assembly exception reproduces those observed register,
fault-prefix and read/store schedules. Three actual DWORD-size checks reuse the
existing packed field identities. No dummy runtime local,opcode payload,padding,
header/profile/extent change or relaxed comparison is introduced.

The new shared settings correspondence is the sole existing1431-byte aggregate
at4BF580. The native preserved-word operands minus checked member offsets and
Menu_Tick's two complete1431-byte File_Write arguments establish the same base.
No new storage is emitted. Seven existing pooled writable path names are bound only after
complete NUL-terminated bytes and actual PUSH operands agree at47EAC8,47EAB4,
47EAA0,47EA8C,47EA78,47EA64,47EA50. They are CAPETHOR,MOOSEJAW,GOLDRUSH,SNAKEISL,
YODELPEA,TOKYOBUL,LOSTRUIN under GHOSTS with .GST suffix. Existing correspondences,
all other code/data,headers,profiles and layout assertions remain protected.

Full comparisons,source/native execution and actual-index/link checks must bind
current compiler objects and append genuine results to the database and both
dashboards. The real defaults child remains different596/578 bytes;full menu,
original absolute layout and exact executable equality remain unfinished.

The strict full workflow rejects the old initialized-zero definition once its
real address is known:it overlaps the adopted zero-region backing. Replace only
that existing definition with its exact typed extern,and add the711th canonical
label at4BF580. Its1431-byte serialized extent and all53 packed-field checks
remain unchanged. This removes the old1431 zero bytes plus one natural alignment
byte at the start of the menu writable contribution;the remaining contribution,
its134-minus-one old data labels and relocation addends retain relative identity.
No code,capacity,padding producer or second settings object is introduced. Native
checks must exercise this shared backing and preserve existing zero-region views.

## Native scope and final gates

The fresh source-native observer links all1112 production bodies and real defaults,
File_Delete,remove and Win32 services. The isolated build fixture owns its GHOSTS
directory;no original asset or source tree path is used for deletion. Across both
callbacks,all256 low bytes,four high-word patterns,twelve masked x87 controls,
empty/seeded stacks and both DF values for non-triggering events,98112 calls pass.
Triggering successful calls use DF0. All nonvolatile registers,ESP/return word,
full1431-byte settings,complete existing page-runtime object,control canaries and
physical x87/control/status/tags are checked. Non-triggering cases additionally
check caller-clobbered registers and independent eight-bit CMP flags. Item is an
invalid unread pointer. Eight control aliases include preserved fields,the live
control-pointer cell and defaulted/unclassified settings bytes.

All672 real File_Delete entries preserve seven-call order,full path bytes,individual
return/argument frames and ignored-result continuation. Ninety-six real defaults
entries check the three cached DWORDs before execution. An independent original
instruction semantics walk derives100 ordered numeric default writes from all99
authenticated original instructions for DF0;no code bytes are emitted. Complete
post-child memory matches this model. File fixtures exercise present/missing,
readonly,held-without-delete-sharing and directory paths;the surviving failure
and all later deletion outcomes are checked. No API,callee or instruction patch
substitutes for production behavior.

Thirteen unique original-PC guarded scenarios cover all eight restore memory
sites,the first three reads again under DF1,and both reset control accesses after
real deletions. Independent partial settings/publication state,saved registers,
actual12/0-byte frames,return/event words,pre/post GPR/flags and physical x87 are
checked. Two additional DF1 scenarios stop at the first real defaults/File_Delete
entry;the differing defaults child is not certified for successful DF1 execution.
The successful cumulative run has17268317 normal cases and545 terminal scenarios.

The normal staged/commit gates must rebuild current source and retain all847 older
matches,1110 other complete bodies,461 untouched non-code contributions,and the
remaining writable contribution after its exact1432-byte zero-prefix migration.
All340 tests pass. Immutable historical layout scripts remain unchanged;a cloned
19-script graph updates only the exact canonical-label count710 to711 and adds a
strict1431-byte relative-settings binding. All old labels/assertions remain;LISA
gaps11/15/1/3 stay different. Final actual-index/link/native artifacts and hashes
are bound in build/menu-settings-event-final-receipt.json. The queue has849
relocation-aware matches,260 differences,zero blockers and21 unreviewed entries;
201201 unique code bytes match. This is not exact executable equality or native
whole-game acceptance.

The observer diagnostics initially caught incorrect assembly snapshot byte offsets
and a missing explicit x87-control setup;both were corrected before any pass claim.
The test numeric oracle is ordinary writable fixture data so the existing strict
COFF companion mapper can prove its supported readonly-only displacement without
moving later PE sections. No production setting,layout assertion or verifier is
changed to accommodate the observer. Rejected observer binaries remain diagnostics.


## Defaults child follow-up

The [complete defaults schedule](windows_menu_defaults_schedule.md) supersedes the
596/578-byte child limitation above. The complete578-byte child now matches and
preserves the original nine/seven-DWORD REP runs in both directions. A separate
new lane completes12288 real DF1 restore-parent calls and checks205 additional
fault scenarios. The historical legacy settings lane's two DF1 first-entry stops
and zero successful DF1 child calls remain true for that lane. Canonical backing,
the two callback matches and all old layout assertions remain unchanged;exact
executable equality and whole-game acceptance remain unfinished.

## Restore frame metadata and complete-owner C/C++ controls

The current source-only inventory and default-library policy supersede the old
combined source/runtime totals above. This follow-up owns menu.c and the complete
65-byte restore callback at RVA0x4740; its real defaults dependency remains the
matched578-byte body at0xC810. No production source, header, signature, frontend,
compiler option, data cell, address binding or layout assertion changes here.

An identity-first, discard-only Ghidra read authenticates all five callback
extents, the complete controls dispatcher, view-distance callee and defaults
child, plus their incoming references. The35 retained responses at
build/menu-resource-owner-controls/original-evidence.json have SHA256
c65a2a7c813faf63103e62065bc2f0a51091645dd27e196d038416d034cd01c3.
Every memory response is independently checked against the authenticated PE.
The restore entry is referenced by the resource-table cell at0x47DF7C. It calls
real defaults at0x40475D; the other defaults caller is at0x409434.
The complete restore instruction fingerprint is
c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe.

Twelve complete-unit compiles test the current C parent, the complete parent
without the five resource callbacks, and complete five-callback owners under C
and C++. Controls cover raw linkage, explicit game C linkage, existing definition
order versus original RVA order, and the retained assembly reference versus
ordinary restore C. The pinned SDK declarations remain outside experimental game
C linkage. No omitted parent data or unresolved decorated identity is invented.
An independent audit repeats273 full-range comparisons from the actual objects.
The unmodified parent retains107 matches and7 differences. Removing the family
changes numeric/storage contributions and loses seven accepted matches at
0x3DF0,0x4380,0xC520,0xCD60,0xE690,0x101F0 and0x115B0. Reference families
match all five functions under C and qualified C++; raw C++ has five unresolved
decorated identities. Both ordinary restore forms remain65 bytes with24 differing
bytes, first at offset12. No owner split, frontend change or C replacement is
adopted. The initial experiment driver incorrectly tried to disassemble an
undefined parent reference; its failed receipt is retained, the defined-symbol
check was corrected, and all twelve real compiles and the independent audit
finished successfully. These failures do not establish original handwritten
assembly or historical source language; both remain unknown.

The authenticated original restore FPO row is(0x4740,65,0,2,0x0309). Its first
nine bytes load AL from entry ESP+8, push EBX, push ESI, compare AL with6, and
push EDI. The single return pops EDI/ESI/EBX and returns without stack arguments
being removed. Thus the record describes zero local DWORDs, two parameter DWORDs,
three saved registers and no EBP use. The current naked compiler placeholder and
the previously linked image instead contain(0x4740,65,0,2,0): code already matches,
but the prologue/register metadata does not.

The existing tools/menu_background_frames.py producer now derives this additional
frame from the complete original instructions and requires the unique overlapping
original FPO record to agree. Every complete code extent and relocation-aware
reference must match before conversion. Binding operates only on a link-only copy
of the complete menu object, with the original compiler record and sole DIR32NB
owner relocation checked first. It preserves all other existing frame bindings.
The added callback changes only its two flag bytes from00 00 to09 03. Original
compiler objects remain untouched; this is semantic debug metadata generation,
not an executable patch or source-match gain.

The producer additionally rejects overlapping placeholders and any change to
symbols, section ownership or foreign payloads, including runtime data aliased
onto a debug record. The linked check requires the original callback position,
menu.obj ownership and one exact original frame; missing, duplicate, overlapping
or altered records fail closed. Focused tests exercise authenticated prologue
and epilogue decoding, metadata-only COFF fixtures, exact changed-byte scope,
placeholder and alias rejection, linked ownership and every FPO field. No fixture
emits original game instructions. Full workflow, actual-index, production-link,
audit, export and test gates remain required. Relocation-aware matches, C/C++
source recovery, native acceptance and literal executable equality remain
separate milestones.
