# Complete sprite packing assignment matching

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline c312d01:765 relocation-aware matches,321 differences,zero blockers and44
unreviewed. Owner graphics_resources, complete graphics_resources.c; scope protects
all78 owner routines. Edited root61530/350, original SHA256
028b7432fafcd6c13a8ea0d675bda862a30ca19e99fbd6a3ec3e9a4344f9c394.
No header, existing type/qualifier/layout assertion, global storage, compiler flag,
correspondence, original range or code-order policy changes.

## Fresh evidence and original schedule

Identity-first read-only Ghidra root/caller reads are retained in
build/gfx-packing-assignment-ghidra.json. Independent PE authentication in the
corresponding -authentication.json checks all679 bytes and the sole recorded direct
call461493 in the complete329-byte image operation. No exhaustive indirect-call
claim. Historical packing-storage analysis remains useful instruction-derived
context; its retired compiler/model/behavioral receipts do not establish matches.

The complete350-byte original reserves72 local bytes, saves EBX/ESI/EDI/EBP and
captures descriptor before the last two saves. It reads height twice, rejects
nonpositive first height, second height greater than256 and width outside1..256.
Initially empty buckets use the cached second height; exhausted lists read the
page head before a fresh height. Real bucket creation retries after a fresh
positive-height test and does not roll back changes on later rejection.

Each gap search captures the container, reads live width before live children,
then calls the real gap helper. Zero scans the live bucket successor; minus1
selects prefix insertion, other nonzero pointers select interior insertion.
Both paths allocate24 bytes through the actual allocator and execute six DWORD
REP MOVSD from the live template. ESI captures the template address before the
allocator. No CLD precedes either copy. This differs from the prior scalar-copy
C schedule and must preserve incoming DF and partial-copy effects.

Prefix stores live width as end, computes pixels from captured container pixels
plus live new-node start, repairs the live first child's previous pointer and
publishes container children last. Interior stores the captured predecessor's
end as start, reads width before rereading predecessor end, computes pixels,
then calls the real link helper with the captured predecessor/new node and live
successor. All arithmetic wraps32 bits. No allocation/pointer/dimension repair.

After insertion, sixteen DWORD REP MOVSD snapshot the descriptor into the
original local frame, again without CLD. The node local is reloaded, destination
is pushed, the snapshot address is formed, node pixels are read and the snapshot
argument is pushed before descriptor pixels/stride256 are written. The actual
pixel-copy leaf runs with those source/destination arguments. The two native
returns retain original incidental registers/flags and stack effects; no status
value, free, rollback, ownership field or extra validation is introduced.

## Compiler trials and assembly exception

The existing full-owner C emits362 bytes. Six complete-owner C alternatives
retain all66 prior owner matches but fail the350-byte extent: aggregate/template
memcpy358, split aggregate/memcpy376, split scalar424 and while-scan aggregate380.
All complete trial sources, commands, objects and comparisons are retained in
build/gfx-packing-assignment-candidates. Existing volatile source/view qualifiers
remain in those trials. No failed result is adopted as a match.

The symbolic whole-function producer retains the authenticated schedule and named
callees/globals. Its checked96-byte borrowed frame specifies four saved words,
node/predecessor locals, the64-byte snapshot, return address and descriptor;
the view defines no storage. sizeof/offsetof derive every local/caller stack
displacement and copy count. Existing field layouts and assertions remain intact.
No instruction blobs, filler, guessed address or comparison changes are used.
Focused complete-owner comparison:67 matches/11 differences, new350-byte match,
all66 old owner matches preserved. Release storage remains different.

## Validation boundary

Full completion, tests, fidelity, database audit/export checks, both dashboards,
normal actual-index gate and fresh source-to-linked/native checks are required.
Native fixtures retain actual allocation, page/bucket/gap/link/pixel/release helpers.
Hardware observations resume real production instructions; no service models,
substitute callees or copied original code. Native synthetic memory fixtures under
Wine are distinct from original execution or complete native game acceptance.
Remaining differing/unreviewed code, absolute image layout, two clean identical
builds and exact executable equality remain unfinished.

## Measured results

Full comparison:766 relocation-aware matches,320 differences,zero blockers and44
unreviewed;183859 unique matched bytes. One new350-byte match, all765 old matches
preserved. All120 complete code owners compile and retain1089 complete bodies.
No compiler blocker was present or resolved by this batch.

The preservation audit checks every old function/reference tuple:1082 remain
identical. Seven tuples change: this root, four already-different unchanged-C
bodies through compiler context, and two raw-identical already-different bodies
whose renamed private references resolve to identical section/offset targets.
All runtime data bytes, flags, relocations, public definitions and COMMON storage
remain unchanged. One complete function is replaced, one module state is appended
and one existing database note is extended. Profiles, ranges, correspondence and
all code-order rows remain identical; matching history remains append-only.

Fresh native execution passes4594 cases and12021010 independent checks, with all
prior tests retained. New standalone packing coverage makes396 direct calls:
260 dimension fixtures cover every height and width1..256 plus all four1/256
corners;24 signed-dimension rejections run in both DF states;16 four-insertion
chains exercise interior insertion, middle deletion, gap reuse and prefix repair;
24 retry fixtures change height to0/257/-1 at the real bucket helper, retain its
side effects, then successfully reuse and release the created packing state.
Eight allocation-entry mutations verify the later live width reload.

Hardware observations prove348 full local snapshots at real pixel-copy entry:
all16 words, snapshot/destination addresses, rewritten fields, saved registers,
source/destination cursors and DF. Nineteen terminal fault processes include the
fifteen previous faults plus first/partial template copies and two partial local
snapshots. They inspect actual REP PCs, registers, counts, untouched suffixes,
frame words and insertion/publication state, then exit without repair/resumption.
For the template fault fixtures, a hardware stop supplies an inaccessible source
span to the actual REP instruction; snapshot faults use a caller descriptor
straddling a protected page. These are controlled fixture mutations, not claims
about allocator failure or native concurrency.

The normal staged gate rebuilds literal index inputs. Fresh production/native
links independently bind all1089 source bodies, retain114 original import lookups
and preserve initialized numeric/shared storage. Selected dependency proofs cover
67 complete bodies. Existing normalized network4109-byte, floating-point2016-byte
and forwarder142-byte groups retain all original relative starts/gaps with zero
differing bytes; this is not original absolute placement or exact image equality.

Required284 unit tests, fidelity, database audit/export checks and clean diff pass.
Authoritative SQLite, SQL/inventory/registry and both dashboards are refreshed by
full completion. Ignored build artifacts retain complete trials, literal index
objects, fresh link/native/private/layout checks and the final postcommit receipt.
Release storage, other different/unreviewed code, original image layout, two clean
identical builds and native game acceptance remain unfinished.
