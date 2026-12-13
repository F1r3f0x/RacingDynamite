# Complete sprite packing bucket matching

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline6f0e2d6:766 relocation-aware matches,320 differences,zero blockers and44
unreviewed. Owner graphics_resources, complete graphics_resources.c; all78 owner
routines are protected. Root616C0/273, original SHA256
6da9083d32b7bd4186fb626b6fb5fe0fc099a6d769e332c98805b6d9686700ed.
No existing header/type/qualifier/assertion, global storage, correspondence, flag,
original range or code-order changes. Historical modeled/retired compiler receipts
are not current byte-matching evidence.

## Original instructions and callers

Identity-first read-only Ghidra root/caller reads are retained in
build/gfx-packing-bucket-ghidra.json. Independent authenticated PE comparison in
-authentication.json covers all623 bytes, including the complete350-byte caller
and its recorded direct call4615F6. Indirect calls are not exhaustively excluded.

The original reserves one local word, captures initial page after two saves,
then saves EDI/EBP. Null initial page and exhausted traversal use two distinct
real page-allocation sites, reload the global head and return to the initial
page test. Nonnull page reads children before the live caller size argument,
then calls the real gap helper. Zero advances through live page next; minus1
selects prefix, other nonzero pointers select interior insertion. There is no
size, allocation, pointer, cycle or newly-created-page fitness guard.

Both insertion paths capture the template source address before actual24-byte
allocation and execute six DWORD REP MOVSD without CLD. The allocated node is
stored in the original local. Prefix reloads the caller size after allocation,
stores it as end, reads page pixels before node start and computes the wrapped
start<<8 pixel offset. It repairs the live first child's previous pointer and
publishes page children last. Interior rereads the predecessor end around the
start store, adds the live size argument, reads node start before page pixels,
then calls the actual link helper with live successor. No clearing or repair of
arbitrary template fields is invented.

After insertion, actual8-byte allocation occurs before rereading the caller size
and saved node. The table slot is formed with wrapping size*4+base and its old
pointer is read before any bucket store. EBP/EDI are popped, bucket next is
written, ESI is popped, node is written, EBX is popped and table publication is
last. These partial epilogue/fault states and the returned bucket pointer remain.
No cleanup/rollback, cached size, restored aliases or clean failure is introduced.

## Complete-owner C trials and documented exception

Prior C emits226 bytes and caches size across real calls. Eleven whole-owner C
forms try aggregate/memcpy/scalar templates, split insertion allocation and a
volatile caller size. Six further forms try explicit original page flow and a
volatile node local. All17 protect prior owner matches but emit217..300 bytes,
with none matching273. Label forms reach264/268; local-node forms285/300. Complete
sources, commands, objects and reports remain in build/gfx-packing-bucket-candidates
and -frame-candidates. No failed C result is adopted.

The symbolic whole-function producer retains named callees/globals and the full
schedule. A checked32-byte borrowed frame derives local/caller displacements and
copy/allocation sizes through sizeof/offsetof; the view defines no backing data.
All prior assertions remain. No original instruction bytes, filler, guessed address,
weakened comparison or policy change is used. Focused comparison records68 owner
matches/10 differences, with all67 old owner matches preserved. Storage release
remains different and the complete game/executable goal is not achieved.

## Validation boundary

Full completion, tests, fidelity, database audit/export checks, both dashboards,
normal staged gate and fresh source-to-linked/native checks are required. Native
fixtures retain real allocation, page/gap/link/packing/pixel/release dependencies.
Observer hardware stops resume actual production instructions; supplied fixture
mutations are explicit and do not claim arbitrary native concurrency. Synthetic
fixtures under Wine do not establish original native or complete game execution.
Other different/unreviewed code/data, absolute layout, two clean identical builds
and exact executable equality remain unfinished.

## Measured results

Full comparison records767 relocation-aware matches,319 differences,zero blockers
and44 unreviewed, with184132 unique matched bytes. Delta:one complete273-byte
match; every766 prior match retained. All120 complete code owners compile and
retain1089 complete bodies/fragments. No compiler blocker is newly resolved.

The preservation audit checks every complete prior function/reference tuple:
1084 remain identical; the new root and two previously different unchanged-C
siblings change with compiler context; two other already-different bodies retain
raw bytes and only rename private references proven to target identical section
offsets. All runtime data bytes/flags/relocations, public data and COMMON backing
remain identical. One full function, one module-state append, one database-note
append and this evidence document change reconstruction inputs. Profiles, ranges,
correspondences, all code-order rows and existing assertions remain protected;
matching history remains append-only.

Fresh native execution passes4915 cases and12108694 independent checks, retaining
all prior CRT/file/graphics/menu/LISA/track/network tests and nineteen previous
fault processes. New standalone bucket fixtures make353 direct calls:257 empty
page fixtures cover sizes0..256,16 three-insertion chains cover interior gaps and
tail insertion,16 page fixtures distinguish the supplied nonglobal initial page
from exhausted-list page creation, and32 allocation-boundary mutation fixtures
retain zero/negative/high-bit/maximum-size node ends while rereading late table
indices. Real helper entries:361 gap,353 node allocation,353 bucket allocation,
297 page creation and48 link. Forty caller-size changes and32 live slot changes
verify allocation-boundary reload/publication order.

Five additional terminal faults bring the total to24: first/partial template
reads in each insertion branch and an inaccessible late table read after node
insertion and real bucket allocation. Hardware stops supply guarded source spans
to the actual REP instructions and a wrapping guarded table index in the real
caller argument. Actual PCs, registers, remaining counts, saved frame words,
untouched suffixes, insertion state and unchanged uninitialized bucket words are
checked; faults exit without repair/resumption. Those supplied fixture mutations
do not claim allocator failure or arbitrary concurrency. Standalone fixture
cleanup calls actual free/aligned-free through observer-owned lists; it does not
certify the still-different release helper. Existing integrated release calls
remain active in the retained packing tests.

Fresh diagnostic linking now proves all six complete packing functions at their
original relative starts across894 bytes:850 function bytes plus44 original CC
linker-gap bytes. Normalization uses independently verified original relocation
targets and finds zero differing bytes. This new relative span is additional to
the existing normalized4109-byte network,2016-byte floating-point and142-byte
forwarder spans. Original absolute placement still differs and no original final
section/link layout or exact executable equality is claimed.

The normal staged gate rebuilds literal index inputs. Fresh production/native
links independently bind all1089 complete bodies and114 original import lookups,
with all67 selected root/helper proofs and existing numeric/shared storage checks.
Required284 unit tests, fidelity, database audit/export checks and clean diff pass.
Full completion refreshes authoritative SQLite, SQL/inventory/registry and both
dashboards. Ignored build evidence retains all17 full-owner C trials, actual-index
objects, new native/layout/private-binding reports and a postcommit receipt.
Release storage419/413, other different/unreviewed code/data, absolute layout,
two clean identical builds, complete game acceptance and exact executable equality
remain unfinished.
