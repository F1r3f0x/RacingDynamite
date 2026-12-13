# Complete sprite packing release matching

Authenticated standard Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline cadaa39:767 relocation-aware matches,319 differences,zero blockers and44
unreviewed. Owner graphics_resources, complete graphics_resources.c; all78 owner
routines protected. Root618B0/419, original SHA256
7563059eb087b1961ce5aac8901e5ed29574c2f1a9354e62ed943d5842fb0072.
No existing header/type/qualifier/assertion, storage, correspondence, compiler flag,
original range or code-order policy changes. Historical modeled receipts do not
establish current matches or original/native game equivalence.

## Authenticated schedule and callers

Identity-first read-only Ghidra reads in build/gfx-packing-release-ghidra.json and
independent PE authentication in -authentication.json cover all748 bytes: complete
release and complete329-byte image caller, with calls4613C0 and46146C. There is no
exhaustive indirect-call claim. The initial height load precedes three register
saves. Signed height and width must each be1..256. Descriptor is reloaded before
global page head, then pixels are captured even when the head is null. Both masks
are formed before the first page test. Page/container/leaf/bucket misses retain
five native return paths; first container, leaf and bucket dereferences remain
unchecked. Height for bucket lookup is the initially captured value.

Leaf successor is captured before singleton tests. Nonsingleton unlink reloads
previous and later successor/previous, then frees the leaf. Singleton leaf removes
its container; singleton container first frees aligned page pixels, rereads page
links, repairs neighbors/global head and frees page. Bucket successor is read
after those frees. Without a captured predecessor, descriptor height is reread
without revalidation and used in wrapping table arithmetic. Bucket, container and
leaf frees then occur in order. Original live reloads, masks, cached pointers,
partial frames, unchecked faults, incidental EAX and DF are retained. No descriptor
clear, record/name free, ownership repair, rollback or new validation is added.

## C trials, context preservation and documented exception

Baseline C emits413 bytes. Fifteen whole-owner C combinations try early page-miss
returns, both explicit masks, a live page-next address view and separate bucket
branches. The best reaches419 bytes but differs19 bytes in argument/head scheduling
and scratch registers. Eleven further valid forms separate successor lifetimes
and reread descriptor, including a volatile caller argument; none matches. Full
sources/commands/objects/reports remain in -candidates and -register-valid-candidates.
An earlier malformed field-renaming trial set is discarded and is not evidence
of a compiler limitation.

The symbolic whole-function schedule uses existing named globals/callees and a
checked28-byte borrowed saved/local/caller frame; sizeof/offsetof derive stack
locations. It defines no data and contains no copied instruction blobs, filler,
guessed addresses or weakened comparisons. Initial insertion of its assertion
regresses established C capacity290 and shrink133 despite the new root matching.
Four complete-owner declaration/assertion-placement trials retain the full
assertion. Keeping that new assertion after all existing C bodies preserves both
old complete tuples; no existing assertion or function is removed/rewritten.
Focused adopted comparison:69 matches/9 differences, all68 old owner matches
preserved. No failed context is adopted or recorded as success.

## Validation boundary

Full completion, required tests/fidelity/audits/export checks, both dashboards,
normal staged gate and fresh source-to-linked/native checks remain mandatory.
Native fixtures use actual heap/aligned-free/byte-free and packing dependencies.
Hardware observations resume real instructions; explicit fixture mutations are
not arbitrary concurrency, malloc interception or service models. Wine fixtures
are distinct from original/native game execution. Other different/unreviewed
code/data, original absolute layout, two clean identical builds and exact
executable equality remain unfinished.

## Measured results

Full queue:768 relocation-aware matches,318 differences,zero blockers and44
unreviewed;184551 unique matched bytes. One new419-byte match; all767 prior
matches retained. All120 code owners compile and retain1089 complete bodies.
No compiler blocker was present or newly resolved.

The preservation audit checks all1089 old function/reference tuples:1084 remain
identical, including both previously regressed capacity290/shrink133 tuples.
Only the new root, two already-different unchanged-C bodies and two raw-identical
already-different bodies with renamed private references change. The latter bind
to identical section/offset targets. All runtime data bytes/flags/relocations,
public data and COMMON storage remain identical. One full function is replaced,
its full new assertion is appended, one module state and one database note are
appended. Existing profiles, ranges, correspondences, code-order rows, types and
assertions remain protected; matching history stays append-only.

Fresh native execution passes5259 cases and12211285 independent checks, retaining
all previous tests and24 previous fault processes. The new344 direct release
calls cover all256 head/interior/tail/singleton page/container/leaf/bucket choices,
32 live mutation fixtures,24 signed-dimension rejections in both DF states and32
page/container/leaf/bucket search misses with unchanged full fixture records. All
heights1..256 and widths1..256 occur across the structural grid. Hardware entries
prove544 actual byte frees in independent expected order and40 actual aligned
frees. Thirty-two controlled mutations test late height publication, live page
links after aligned release, bucket successor after page free and captured versus
fresh leaf links. Dangling heads, leaks and cycles induced by those fixtures are
observed before observer cleanup; production performs no repair. All fixture
allocations/frees use actual source heap/aligned helpers.

Five terminal faults bring the total to29: the initial height read before three
register saves, null first container/leaf/bucket dereferences, and an unchecked
late height/table write after two real frees. Actual PCs, fault directions/
addresses, registers, saved frame words and preceding publication/free effects
are checked, then the process exits without repair/resumption. Guarded table
height is supplied at the actual page-free entry; this is a controlled fixture
mutation, not concurrency or heap interception.

The expanded packing group contains eight complete matched bodies across1345
bytes:1286 function bytes and59 original CC linker-gap bytes. Every original
relative start and gap agrees after independently verified relocation target
normalization, with zero differing bytes. The previous network4109-byte, floating-
point2016-byte and forwarder142-byte groups remain equal under the same scope.
Absolute original placement and exact executable equality are not established.

Required284 unit tests, fidelity, database audit/export checks and clean diff pass.
Full completion refreshes authoritative SQLite, SQL/inventory/registry and both
dashboards. The normal gate rebuilds literal staged inputs; fresh production/
native links prove all1089 retained bodies and114 original import lookups, all67
selected body proofs, shared/numeric storage and private bindings. Ignored build
evidence retains valid/discarded trials, declaration-placement experiments, fresh
actual-index/native/layout checks and a final postcommit receipt. All routines in
this eight-body packing group now match, while other different/unreviewed code/
data, original section/layout recovery, two clean identical builds and full native
game acceptance remain unfinished.
