# Windows spatial-grid raycast body

Current follow-up: the complete parent now matches958 source/original bytes via
a documented native-frame exception. See
[native-state evidence](windows_menu_spatial_raycast_state.md). Earlier930-byte
C results below are retained discovery history. Candidate storage remains
undefined and its total extent unproved.

Owner `menu`, complete production `decomp/src/menu.c`; authenticated Windows
RVA `0x12FC0`, 958 bytes / 256 instructions. Target SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first, read-only original code, all four callers and the complete
height helper are in `build/spatial-raycast-body-ghidra.json`.
Original initialized/loader-zeroed state and the notification-zero consumer are
in `build/spatial-raycast-state-data-ghidra.json`. No Ghidra changes are saved.

The complete raycast computes the unchecked cell index with signed hardware
division, runs both real register-only candidate kernels with a continuing EDI
cursor, selects a pair, publishes a wrapped cross-product normal and transforms
three vertices into its shared result. It returns a pointer to a 64-byte result;
EDX is incidental, not a second public return word. The four callers push X/Y/Z
and clean twelve bytes. A miss sets result.kind=-1 and retains every other result
field. The height helper consumes the pair only, although the native caller also
pushes legacy X/Z words; the C call retains those words through an explicit
caller-cleanup function-pointer signature.

All candidates are retained in the original order. Multiple candidates use an
asymmetric score: negative height differences are negated, nonnegative differences
are squared with wrapped32-bit products. Triangle kinds outside40..79 have
priority; within a class a strict signed score comparison retains the earlier tie.
One candidate skips all height/score calls and leaves score/cursor scratch stale.
Geometry normals and world coordinates use modular integer arithmetic. World Y
is local vertex Y minus object Y; X/Z add the object's translation. Original
unchecked indices, stale state and integer faults are preserved rather than
repaired.

The independently evidenced fixed cells are end cursor VA004C53D8 (four bytes),
result VA004C53E0 (64 bytes), and consumed scratch VA004C542C (88 bytes). Every
field corresponds to original loads/stores; neither intervening gap is owned.
They are canonically menu-owned, loader-zeroed objects with checked types and
field offsets. This adds156 source zero-fill bytes, not an original section/
link-placement recipe. Candidate base VA0063A170 is referenced as an incomplete
external byte array: its total allocation remains unproved and no storage or
capacity is invented. Production linking must retain that concrete prerequisite.

The new body uses typed C for selection and publication, with documented inline
assembly only for the native signed divisions and private kernel register ABI.
It calls the complete source-built kernels and height helper, with no production
stub, original-instruction payload, padding, range trimming or weakened compare.
The kernels still emit104 versus105 original bytes because the inert native NOP
is not added as padding. The height helper and parent body remain different.

The appended declarations rename compiler-private menu symbols without changing
prior instruction bodies or initialized runtime data. Their section offsets,
contents and reference addends must be audited. The existing notification binary64
zero still comes from original VA00479140, authenticated by FCOM at004043A5;
its matching correspondence follows the actual current private symbol, not an
unrelated zero. All established matches must survive full and actual-index builds.

The current complete source parent emits930 bytes, versus958 original; the
comparison remains different over the whole extent. This source reconstruction
does not establish original
candidate-buffer extent, exact function bytes, full link/layout, native game
acceptance or executable identity.

The root also establishes four previously unmapped canonical spatial-grid globals:
CellH at004C53C8 (IDIV412FC6), CellW at004C53B8 (IDIV412FE1),
Cols at004C53CC (IMUL412FD6), and Cells at004C53D4 (MOV412FEF).
These match existing source ownership and original operand addresses; they do not
allocate duplicate storage or change comparison rules.


## Fresh bounded component evidence

The paired probe executes the actual complete parent, both private kernels and
height helper from one complete production menu unit. It uses no callee/service
models or original-code fallback in the source lane. All425 cases agree in
ordered shared writes, complete fixture storage, memory-fault accesses, processor
exceptions, return value/nonvolatile ABI, height-call count/legacy arguments and
unchanged full physical x87 state. There are396 normal returns,21 memory faults
and8 real integer-division exceptions. General register/flags/EIP/private-stack
or native OS fault-timing equality is not claimed for these differing bodies.

Independent live-storage, geometry, selection and ordered-write oracles cover
395 cases:7 misses,31 single-candidate paths and357 multiple-candidate paths.
The complete campaign observes868 height calls. Cases cover kind-class boundaries,
positive/negative scores and wrapped products, earlier ties, default score threshold,
unaligned cells/tables/objects/meshes, zero/overflow divisors, guarded table/row/
object/mesh/vertex reads, final lookahead, candidate-page protection, candidate/
object aliasing, six x87 controls and four initial stack depths. The additional
normal alias fixture is direct paired evidence, outside the independent oracle.
Candidate fixture mappings establish only test storage, never production capacity.

All113 pre-existing menu instruction bodies are unchanged. Sixty-one referenced
compiler-private names shift with identical definitions/offsets and relocation
addends; initialized runtime data remain identical. The only new owned storage is
the proved156-byte zero-fill state. The private notification zero is now actual
$T28626 at the same readonly offset1080 / original479140, replacing the dead
$T28543 spelling. Existing matches and all98 other runtime units must be retained
by complete and actual-index rebuilding.

Production linking must be diagnosed afresh: the new incomplete candidate-array
reference is an honest unresolved storage prerequisite if LINK retains it. No
static buffer is invented to make that diagnostic pass. The parent, kernels and
height helper remain unfinished byte reconstruction, despite bounded semantic
agreement. Collision-parent/game integration, general aliases/reentry/concurrency,
original section placement and executable equality remain unproven.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.
