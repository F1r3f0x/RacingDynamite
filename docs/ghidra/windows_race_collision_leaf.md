# Vehicle collision triangle leaf

Direct owner `race_collision_leaf` covers the complete1106-byte root at RVA28730.
Identity-first read-only/discard Ghidra evidence is retained in
`build/race-collision-leaf-ghidra.json`; independent authenticated PE disassembly
accounts for285 instruction starts and two direct callees, private FTOL and the
existing orthographic culler448C30. The sole direct caller4248E2 in24570 pushes
racer index, FTOL(Z), FTOL(Y), FTOL(X), receives a shared packet pointer and checks
its first signed word against300. Original filename/language/TU are unknown.
The data/caller reads in `build/race-collision-leaf-data-ghidra.json` independently
bind the500.0 cell and complete caller window. Original code SHA256 is
`c4587ed6b493c7f1d44a01bb04c503128fe90a25382671b9b73d820dac167783`.

The routine publishes a camera at the selected racer's X,Y+500,Z, sets850 in its
first rotation field, copies the selected200-byte configuration's projection
fields and converts its depth through the compiler-private FTOL interface.
It then invokes the real orthographic culler and traverses the resulting live
count through a cached pointer. Object-list and count addresses are captured
after culling; later changes to the global camera/list pointer do not replace
those cached addresses during traversal.

Signed16 object kinds300..349 qualify. The racer word at274 selects radius600
when zero, otherwise900. Point translation, absolute values, edge products and
restoration retain32-bit wrap. INT_MIN absolute value stays negative. Native
signed division and its overflow fault are preserved. A near-height flag becomes
true when absolute translated Y is below190; it is deliberately not reset per
object. Later eligible objects can use that retained flag. The projected X/Z
triangle parity test stops at the first containing triangle in each object;
later objects can replace a previous hit. On an overall miss only result word0
becomes-1, leaving its fifteen-word tail and scratch untouched as observed.

Canonical state `g_raceCollisionLeafState` at4C57D0 is a non-owning796-byte
consumed address window in the existing whole shared-zero backing. Packet64,
X/Y/Z offsets64/104/784,44-byte triangle stride,12-byte vertices and the existing
packed42-byte spatial object fields use named types/assertions. Unconsumed gaps
carry no guessed buffer meaning/capacity. This introduces one shared label and
two address correspondences. The sole new initialized datum is semantic C
double500.0 at479E10, eight bytes. Existing code/data owners remain intact.

## Complete C trials and native frame exception

Two complete vintage C candidates retain explicit wrapping arithmetic, ordered
volatile packet/scratch accesses and actual production callees. The first emits
1103 bytes; a second with observed cached camera/racer pointer groups emits1055,
versus1106 original. Neither is a match. The complete sources and manifests are
retained as `build/race-collision-leaf-C1.c`, `build/race-collision-leaf-C2.c` and
the build paths below; no historical original C source is claimed.

* C1: `build/matching/c1bad7e025834852891bc84ba4279144/build.json`
* C2: `build/matching/7977e6584e76457cb697b8e7df69f921/build.json`

The concrete protected-frame counterexample is retained in
`build/race-collision-leaf-C-frame-counterexamples.json`: both C producers first
fault writing entry ESP-4, while the original first faults writing entry ESP-8.
All use the same authenticated original, protected page and valid incoming stack.
This is an observed fault-state difference, not an accepted mismatch or permission
to pad a COMDAT. Ordinary C also does not fix the original caller-argument-slot
writes and physical register/flag schedule.

The retained source therefore uses a documented native frame/access symbolic
assembly exception after those measured whole-C failures. It names actual C
storage/callees, enum offsets derived from named frame/entry types, and preserves
the two authenticated scheduled NOPs. No instruction arrays, emits, invented
padding, range trimming or added guards are present. The default pinned profile
emits the full1106-byte isolated COMDAT with68 verified references resolved. Function
matching is relocation aware; executable equality is not implied.

The56-byte consumed frame contains object0, triangle4, edge8, triangle-index12,
translation X/Y/Z16/20/24, cached visible-list cursor28, object-index32, radius36,
sticky-height40, cached count-address44, any-hit48 and saved mesh52. The20-byte
incoming view has return/X/Y/Z/index0/4/8/12/16. Original X/Y argument slots are
temporarily translated and restored; Z is retained in a register during the loop.
All285 starts have a consistent propagated ESP depth. Header assertions preserve
the full frame, entry and shared data layout.

## Paired component observations

202 paired fixtures pass:190 returns,10 memory faults, one signed-divide overflow
and one5000-instruction cyclic-culler observation without return. Production has
no cycle limit. Three actual compiled production functions run: this leaf,
the complete572-byte orthographic culler and39-byte FTOL. There are no service
models or original-code fallback; executable pages in the source lane are cleared.
All285 parent and16 FTOL starts are covered;153 of the culler's172 starts are
observed in this component (its separate complete native culler proof remains
independent). Four typed compiled-data records10568 bytes authenticate, including
the existing complete visibility templates and offset table.

The932 independent oracles cover cdecl preservation, restored arguments, full
packets including stale miss tails, real culler counts and camera equations.
Kind/radius/height/parity boundaries, sticky-height order, first-triangle and
last-object selection, INT_MIN wrap, signed metadata, filtered spatial chains,
live count/cache changes, result/object aliasing, protected frame/argument/return
and six x87 control words are included. Ordered data reads/writes, all compared
memory, GPR/flags/ESP, x87 state, stack and normalized PCs agree in both lanes.

Full queue completion, old-function preservation, shared-data native observation,
DB/export audits and the normal actual-index gate remain mandatory. Different or
blocked code is unfinished; no complete link/layout, exact executable equality
or full native-game behavior is claimed.
