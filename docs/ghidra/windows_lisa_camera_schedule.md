# LISA camera and visibility matrix schedules

## Visible object collection

The scene call at VA 0x446727 takes no arguments. With camera word 0xA4
zero, [Lisa_CollectVisibleObjects](../../decomp/src/lisa3d.c) advances one
cell before reading each template row. A positive word selects a square
of that side length, shifted forward by a third of the side (integer
division before rotation). A negative word visits no cells. A stale head
skips the whole chain. A filtered head or stale child still allows later
children. Region zero disables filtering, and tag zero passes every region.

The collector saves the raw count at camera offset 0x64 and compacts the
list in place, leaving the unused tail intact. At 0x4493CE the original
skips the right comparison when the projected right edge reaches the left
bound. Rejection therefore requires **both** horizontal misses. A sphere
entirely off one side can survive. Either vertical miss rejects it,
including equality. The [native caller](../../tests/lisa_collect/caller.c)
checks this asymmetry and compaction with an identity matrix.

The [collector review](../../tracking/behavior/0x48e70.json) compares grid
reads and external writes at the scene call. Both emulated bodies call the
original matrix routine. The native control uses the linked C routine.
These tests do not establish pixel equivalence or race completion.

## Visibility matrix in C

[Lisa_BuildVisibilityMatrix](../../decomp/src/lisa3d.c) reads the active
camera's pitch, yaw and roll at offsets 24, 32 and 40. The negative radians
factor reverses the angle sign. The collector passes a pointer to nine stack
words at VA 0x4492DB and pops the argument itself. Each coefficient is
scaled by 16384 and truncated toward zero in row order. For example, a pitch
of 900 with zero yaw and roll gives +16384 in word 5 and −16384 in word 7
(counting from zero). Roll cosine and both products of pitch sine with the
yaw terms round through binary64. Computing roll cosine first keeps VC4.2
from also spilling roll sine.

The [review](../../tracking/behavior/0x4b340.json) compares the original
call with the compiled C body for single and combined rotations, including
output overlapping the input angles. The [native caller](../../tests/lisa_matrix/caller.c)
checks identity and the pitch sign. These checks cover the matrix boundary
only. The collector's object tests, exceptional x87 inputs and precision
differences between emulated and physical trigonometric instructions remain
outside this review.

## Historical matching

For the current C owners see the [camera](windows_lisa_camera_viewport.md)
and [scene](windows_race_graphics_scene.md) reviews. This note describes
historical instruction matching.

Existing lisa owner,complete production decomp/src/lisa3d.c. Scope is viewport
RVA471E0/146 and visibility matrix4B340/294. Authenticated original SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first discard-only numeric/instruction/caller evidence is retained in
build/lisa-camera-numeric-ghidra.log. Existing readonly numeric definitions are
unchanged. Original code operands authenticate viewport factors47ADD0..47AE00,
half47AE08,radians47AE68,scale47AE90 and negative scale47AE98. The source-private
COFF identities are bound to those exact addresses; they are not historical names.
The viewport group is60 adjacent bytes. The three matrix cells are independent
original locations,not a guessed contiguous original24-byte span. No original
instruction bytes,extra numeric backing,header or existing assertion is replaced.

## Complete frames and compiler evidence

Baseline9180b5f has824 relocation-aware matches,281 differences,zero blockers
and25 unreviewed candidates. Four fresh complete-owner mixed C/assembly controls
and volatile-result trials retain all28 owner matches. Viewport emits140/178 bytes;
visibility matrix emits302/326. Complete sources/objects/reports remain in
build/lisa-camera-C-trials. No trial is adopted as a match.

The existing x87 exceptions now include their complete prologues and stores.
Viewport's two FILD argument reads precede its original unused DWORD reservation
and ESI save. The camera root is captured only after the first real ftol call.
All five stores retain the captured pointer,interleaved live extended arithmetic
and their actual low signed64 result words. Width/height restrictions,clamps,
null success or reordered publication are not introduced. The20-byte frame view
asserts the untouched word,saved ESI,return and both caller slots; it adds no storage.

Matrix reserves24 bytes,loads the camera and first angle before saving ESI,and
loads its output argument after the first converter call. It retains nine real
ftol calls,the three original binary64 spills at4/12/20,all FSIN/FCOS/FXCH ordering,
and the final discarded working value. The36-byte four-byte-packed frame view
asserts every save,spill,return and argument offset. The original mixed body
spills through a different compiler frame; typed symbolic assembly now reproduces
all294 bytes. No instruction blobs,source/library object insertion,padding,
extra helpers,range trimming or comparison relaxation is used.

## Readonly numeric evidence and adoption

The five existing source-private definitions retain all84 semantic numeric bytes,
readonly flags,source offsets and initializers. Five evidenced global correspondences
unblock their complete consumers; they are not new source storage or guessed
original allocation bounds. The60-byte viewport group preserves adjacency; the
three independent matrix locations do not establish its final section placement.

Tools/lisa_camera_numeric.py authenticates original readonly bytes,all complete
fresh owners and pinned hashes,all five actual source-private definitions,no
pointer/foreign/duplicate backing,exact21 DIR32 targets/addends,and both complete
consumers. Completion and the actual-index gate require it. Once adopted,the
component cannot disappear from the index. Eight negative/provenance tests cover
changed/truncated bytes,storage flags/classes,foreign/duplicate/relocated backing,
operand order/addends/kinds,stale manifest and missing recipe. Existing comparisons
and all previous adopted metadata requirements remain unchanged.

## Verification scope

Whole-owner comparison has30 matches and69 differences. All28 previous owner
matches survive. Compiler allocation changes44 other LISA bodies whose source
statements are unchanged; they remain different. Five raw-identical bodies rename
scoped targets. Full and literal actual-index audits preserve all824 prior matches,
467 runtime data contributions,public offsets,other source bodies,headers,existing
assertions,profiles and code order. SQLite history is append-only; both dashboards
and SQL/JSON exports derive from the authoritative database.

The new native observer executes real source/ftol with all1108 production bodies
retained and independently linked-code verified. An exact binary-rational oracle
models every original arithmetic rounding under24/53/64-bit precision and all four
rounding directions,then signed64 truncation and low32 publication. It supplies96
signed dimension pairs including extremes,odd integers,standard sizes and64 seeded
pairs,each under12 controls,two incoming stack depths and both DF values:4608 calls.
Another48 calls alias the first camera store with the actual canonical pointer
cell and check all168 bytes before restoring fixture state. Matrix coverage is
explicitly limited to signed-zero angles:960 aligned/unaligned/output-input alias
cases check the exact16384 identity matrix,all fixture bytes,ABI and FP state.
It does not independently numerically certify arbitrary nonzero transcendental
inputs. Complete instruction equality remains distinct from that bounded scope.

Fourteen new terminal access violations cover width/height before any save and
each of the five stores,under both DF values. They check original PCs,accesses,
GPRs,stack/CW/TOP and exact preceding stores. All real callees execute; no modeled
converter,service replacement,original-code fallback or byte patch is supplied.
The5616 new normal cases and14 faults are rerun with the entire prior native suite
against current objects. Unmasked FP,arbitrary reentry/mutation and native game
acceptance are not certified by these fixtures.

Workflow completion,320 tests,fidelity,DB/export checks,staged rebuild and the
normal commit hook remain required. Fresh production links retain121 code owners,
four numeric producers,five code-free metadata objects and114 imports. The existing
lifecycle span plus viewport now recovers1602 relative bytes:1563 complete code
bytes and39 natural alignment bytes. Matrix's separate294-byte region remains
strict. The826 matches and195130 unique matched bytes do not establish original
absolute layout,279 remaining differences,25 unreviewed candidates,all remaining
metadata,two clean identical builds or exact executable equality.
