# Sprite pixel-copy frame and complete-unit preservation

The [sprite descriptor copy in production C](../ports/resource-lookup.md) has a behavioral review. The matching trials and source status below are historical.

This batch belongs to the existing graphics_resources owner, with unchanged
geputget.h, public interfaces, compiler flags, ranges, address correspondences,
backing storage and original layout assertions. The new match is
Gfx_CopySpriteDescriptorPixels at RVA612A0 (61 bytes). Its complete-unit consumer
Gfx_CopySpriteDescriptor at612E0 retains its established114-byte match through a
documented symbolic assembly exception. Neither routine calls another function.
The original Windows translation-unit filename remains unknown.

## Authenticated evidence and compiler limitations

Identity-first, read-only Ghidra evidence is retained in
build/gfx-pointer-table-cursor-ghidra.json, with original instructions and callers.
The separate authenticated PE inspection in
build/gfx-pixel-frame-original-and-context.txt includes all eight affected
original extents and37 direct caller sites. The existing descriptor fields are
width+4, height+8, pixels+16 and stride+20. All earlier type assertions remain.

Pixel copy captures source/destination pixel pointers before testing signed
height. It reloads live signed width after every byte and live height after every
row, advances each cached row pointer by its own live stride, and preserves the
original EBX/ESI/EDI/EBP save/restore order. EAX retains source. It neither clears
DF nor adds bounds, ownership, NULL or allocation checks. The borrowed28-byte
frame asserts every saved-register/return/argument offset and32-bit pointer width;
argument displacements follow the two observed stack phases, without storage.

Earlier complete-unit C forms in gfx-resource-c-scheduling-trials and
 gfx-pixel-direct-trials failed to retain the original register/cache schedule.
The fresh gfx-pixel-frame-trials compare12 frame/placement/assertion variants.
Seven gfx-pixel-consumer-trials test C condition/goto arrangements: the promising
pixel frame still reverses the descriptor consumer's CMP/Jcc pair, or changes its
extent. Goto variants also lose a protected kind4 copy. No failed variant is
installed. Two gfx-pixel-descriptor-native-trials isolate the final symbolic
consumer and a rejected extra-frame variant. Only the literal consumer preserves
all strict protected comparisons. Commands, full-TU sources, logs and objects are
retained with each experiment; no compiler/comparator change is involved.

The preserved descriptor consumer copies16 DWORDs with REP MOVSD on all paths.
Zero/negative/out-of-capacity IDs and NULL records select the existing default.
Only live records return zero and clear destination words6/7, after restoring
EDI/ESI. The three default exits retain the captured ID in EAX. Caller DF remains
unchanged, including backwards copying. Existing default and image-control
addresses authenticate all five DIR32 references. Both complete symbolic bodies
use mnemonics, actual fields and labels; no instruction blob, byte directive,
padding, helper replacement or truncated extent is used.

## Context changes and correction to the earlier trial guard

A raw COFF function/reference tuple can differ solely because referenced
section-local LABEL names changed. That is not a lost strict match. The earlier
windows_gfx_resource_c_scheduling.md used raw-tuple trial counts as regression
counts; those numbers overcounted actual losses. This is a correction to that
interpretation, not a change to the production comparator or recorded run history.
Fresh trials use the existing strict placed_region/compare_function path for
all protected functions. LABEL placement is proved by the existing complete
section/offset checks; foreign symbols still require authenticated bindings.

The final producer has seven changed physical function/reference tuples out of
1087. Five contain changed instruction bytes: the new pixel leaf and four
unchanged-source, already-different siblings (5F7B0/235,5F950/240,60150/398 and
61210/131). The latter retain their lengths but change CMP/Jcc/SIB/register
scheduling; they remain unfinished reconstruction. CopyPrimitiveDescriptor5FE30
and the matched232-byte FreePrimitiveCurrentFields60060 only rename local labels
at the same offsets. The descriptor consumer's entire previous tuple is retained.
The other1080 tuples, all runtime data/COMMON, original assertions, headers,
source ownership, compiler flags and address/range mappings remain unchanged.

Independent96 table-loop C trials under gfx-table-loop-trials improve pointer
growth5F560 from seven to six differing bytes in the best133-byte candidate,
without matching. That production routine and named initialization60B50 remain
unchanged and different. No previous match is downgraded to admit a leaf change.

## Verification scope

The fresh paired probe executes actual original and resolved compiled bodies
against114 cases:85 returns,29 faults and84 independent whole-region data
oracles. It covers all29 pixel and43 descriptor instruction starts. Full GPR,
EIP, flags, fixture/global/stack memory and ordered accesses/faults agree. Cases
include signed zero/negative dimensions and IDs, live/null/default selection,
separate positive/negative/zero strides, overlapping and identical source/output,
DF in both directions, partial source/destination page faults, inaccessible
controls/defaults, saved-register push faults and return-read faults. Explicit
return-phase protection is fixture setup, never fault repair. There are no modeled
callees or source fallbacks. This probe uses emulation, not native game execution.

Full workflow completion, preservation audit,243 unit tests, fidelity and database
provenance/export checks, fresh complete production-link retention/layout/import
checks and the normal actual-index gate accompany this batch. SQLite remains
authoritative; matching history is append-only and both dashboards are generated
from its current snapshot. The expected delta is one61-byte relocation-aware
function match; the recorded fresh result determines the actual counts.

Different/unreviewed routines, original absolute executable layout, complete
non-code reconstruction, two clean identical builds, native game acceptance and
exact executable equality remain unfinished. A relocation-aware match does not
certify a byte-identical executable.
