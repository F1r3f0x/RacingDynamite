# Menu group header initialization and triangle stream count

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline d9ef97c:772 relocation-aware matches,314 differences,zero comparison
blockers and44 unreviewed. Root1E90/110 belongs to complete menu.c; all114 owner
routines are protected. Original root SHA256:
28442adb0e8b84aa9d459f2617121a03b0ea6158ada61db81852e0acc1e07450.

Fresh identity-first read-only Ghidra reads authenticate the complete root and
1078-byte Menu_AddItemGroup caller. Its direct call at401ACD targets401E90.
The original saves EBX, reads group count, saves ESI, then reads group table.
It writes selected count0, reloads table then count, writes selected current1,
reloads count then table, loads mesh argument, and writes selected previous0.
These reloads and store order allow aliases and intermediate faults; no local
cached group pointer or safety checks are added.

Only after the header writes does it read mesh[1] then mesh[0], even for a
nonpositive total. TEST is followed by the authenticated NOP at401ED7 and the
wrapping three-word vertex-offset LEA before the conditional branch. Positive
streams advance44 bytes while the cached signed total exceeds returned count.
Each low byte is zero-extended and compared signed against17 and20; tags below17
or equal20 terminate traversal. Other tags count; no validation or terminator.

Eight complete-menu C variants try explicit reloads, initialization timing and
early pointer arithmetic with unconditional volatile header reads and signed
tag comparisons. They remain107/108 bytes; failed context regressions are retained
as failures. The adopted symbolic function retains all110 original bytes, typed
field/record offsets, and a checked16-byte borrowed two-save caller frame. The
new assertion is at EOF; no prior types, qualifiers, headers or assertions change.
The original NOP is evidence-backed; no filler, raw opcode, copied code, trimming
or profile/compiler option changes are used.

Three original absolute operands establish g_menuGroupCount at47C048 (root+2,
+28,+44), and three establish g_menuGroups at47C044 (root+9,+22,+50).
Original eight initialized zero bytes are independently authenticated. Actual
C definitions retain their existing exact volatile types, bytes and ownership;
the correspondences introduce no storage or inferred allocation bounds.

Notification4380 retains its complete raw99-byte body and established$T28655
zero binding at original479140. An enum-based stack offset added one compiler
identifier and reused$T28655 for a different constant; that candidate is rejected.
The adopted stack displacement is a named macro, checked against the complete
borrowed frame at EOF. All public field/record offsets remain typed expressions.
The unchanged full1528-byte readonly contribution still places$T28655 at1080;
old historical aliases remain undefined. No private mapping is added or changed.

Native source-built diagnostics, fresh full completion, preservation/layout audits,
required tests, authoritative SQLite exports, both dashboards and normal staged
gate remain required. Different/unreviewed functions, remaining metadata, original
absolute layout, two clean identical builds and game acceptance remain unfinished.
Relocation-aware function matching is distinct from exact executable equality.

Validated result:773 relocation-aware matches (+1),313 differences,zero blocked,
44 unreviewed;185141 unique matched bytes (+110). All772 prior comparison rows
remain complete matches. Across1089 compiled bodies,1066 complete code/reference
tuples are unchanged. Besides the root,21 already-different bodies change compiler
instruction allocation despite unchanged C text; one tuple only renames private
references at identical section offsets. Fifteen non-code references also rename
private labels at unchanged offsets. The full writable/readonly payloads, flags,
public definitions, COMMONs, all prior assertions/qualifiers/types, headers,
compiler commands, original ranges/order rows and old correspondences are intact.
Those21 differing bodies are not newly claimed as original matches.

Fresh pinned production/native links retain all1089 complete code bodies from120
owners, three full numeric producers, four code-free metadata objects and114
original imports. Independent controlled private-data and linked-code proofs cover
every body; all71 selected roots/helpers, including this root, retain individual
full linked-byte proofs. Prior normalized menu513/packing1345/network4109/CRT-FP2016/
forwarder142-byte spans and all adopted initialized/zero storage proofs still pass.
Original absolute placement remains different.

The separate observer retains all245240 prior fixtures and adds528 root fixtures:
256 byte-tag forms,128 mixed streams including positive wrapping vertex offsets,
16 nonpositive totals with huge offsets,64 group-header aliases into mesh storage,
and64 controlled mutations. An ordered model predicts all three header stores,
global selection and cached/live mesh state before independently counting tags.
Hardware observations verify1584 real header-store boundaries and852 tag entries,
including saved/caller/register state. Sixty-four mutations alter table/count after
the first or second store, cached total/base at first tag, or live mesh fields
before their reads. Real instructions resume; no helper or service is replaced.
All245768 fixtures and13376162 checks pass. The retained selection fixtures
use actual linked fixture addresses for aliased output values; their independent
ordered model now predicts2188 triangle and5800 point entries in this layout.

Eight new terminal guards prove first table lookup, first header store, second
header store after the first write, third header store before an invalid mesh is
used, count read after all stores, unconditional vertex read when total is zero,
second tag read after one counted record, and a fresh table lookup fault after
publishing the first write. Actual PCs, read/write/address, partial registers,
saved/caller state and preceding writes are verified without fault repair. All41
prior terminal probes also pass, for49 total. This executes the source-built
observer under Wine; it does not execute or certify the original game.

Evidence is retained in menu-group-count-ghidra/-authentication and
menu-group-count-data-ghidra/-authentication; eight complete-owner C trials,
focused/candidate/final build/link/native/preservation/layout logs and the normal
index capture are retained under build. menu-group-count-final-receipt.json binds
actual staged compiler/support artifacts, fresh final link/native checks,284 tests,
current SQLite/exports/both dashboards and the commit. Original layout, remaining
313 different/44 unreviewed functions, metadata, two clean identical builds,
complete native game acceptance and exact executable equality remain unfinished.
