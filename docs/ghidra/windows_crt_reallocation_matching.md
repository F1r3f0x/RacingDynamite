# Windows CRT reallocation

This batch owns realloc RVA77190 (424 bytes) in the existing complete crt_heap
unit and __sbh_resize_block RVA6b6a0 (200) in the existing complete crt_small_block
unit. It also checks shutdown6aed0 (58), region creation6af40 (368), region
release6b0b0 (94) and page decommit6b110 (215) while preserving every prior owner
match. Original filenames are unknown. The preflight covers all routines in both
production units, their headers and the new private resize contract. Authenticated
whole instructions and seven direct inventoried caller contexts are retained in
build/crt-reallocation-owners-original.txt and its callers JSON. The original two
new entries and their three caller contexts are independently retained under
build/crt-realloc-dependency-next-. The read-only Ghidra session in
build/crt-reallocation-ghidra.json/log checked program identity before inspecting
both new entries. Actual stack movement, operands and calls take precedence over
inferred decompiler locals.

realloc(NULL,size) calls real malloc, including its zero-size behavior. A nonnull
block with size0 calls real free and returns NULL. Other sizes retain the original
ceilingffffffe0,16-byte rounding and aligned-size new-handler retry policy. Small
blocks attempt resize/new-small-block allocation only when the aligned size is
strictly below the shared threshold. Equality therefore transitions to the native
heap even though malloc accepts equality into the small-block allocator. Moving
copies min(old allocation paragraphs*16, aligned new size), including old rounded
padding, and frees the original only after successful allocation/copy. Native
blocks use the authenticated HeapReAlloc IAT64c2f0; no malloc-copy-free replacement
is used for that path. Failure keeps the original allocation and uses the actual
new-mode flag and captured new-handler policy.

The resize helper returns0 for an unchanged paragraph count, rather than reporting
in-place success; realloc therefore moves such a small block when possible. Shrink
updates its length/free-unit byte and invalidates largest-free to f1, without moving
the cached cursor/run. Growth checks every newly claimed map byte and the page
sentinel boundary, updates the length and free-unit byte, and adjusts the cached
cursor/run only when that cursor lies inside the expanded allocation. A cursor
consumed through the sentinel resets to map start with run0. Growth does not reset
largest-free. Original unchecked inputs and8-bit free-count arithmetic remain.
No new validation, zero-size special case, metadata repair or substitute helper is
introduced. Existing region/page layout assertions and volatile fields are intact.

The complete424-byte realloc matches all genuine callee/IAT operands. A common
exit preserves the shared epilogue, and the inline minimum expression reproduces
the copy/free argument-register lifetimes. The resize helper has the original
200-byte extent but ten differing operand/condition bytes (compare reversal and
commuted LEA inputs). Type/declaration/operand-order experiments as complete units
did not eliminate them; the helper remains unfinished. No new volatile qualifiers,
artificial reads, register-binding assembly, masks, copied code bytes or extent
changes are used to claim a match.

The private prototype stays in crt_sbh_resize.h, included after public lifecycle
entries in the small-block unit and after existing entries in the heap unit.
The shared crt_small_block.h is unchanged. This preserves unrelated startup SEH
symbol identity while keeping the original complete translation units. Region
creation's index declaration precedes its pointers to retain its established
368-byte code generation. Region release and page decommit now match their whole
94/215-byte extents. Focused owner comparisons protect every HEAD match plus these
two newly matching routines and realloc; no regression is accepted. Startup retains
its previous404-byte extent and one instruction-byte difference, rather than the
unresolved compiler-generated scope name caused by the rejected shared declaration.

The native suite in build/crt-reallocation-preserved-native/result.json links the
two entire real production objects plus Kernel32 with /NODEFAULTLIB.25352 cases
and6386032 assertions pass: two thresholds, allocation/resize size matrices,
rounded-padding preservation, unchanged/shrink/native transitions, NULL/zero
behavior, ceiling rejection with zero/one/two new-handler calls, and original-payload
retention on failure. It also decommits/recommits real pages before allocating,
zeroing and resizing again. Direct helper cases use a real allocated region/page
with caller-prepared map/cache inputs, cover all old sizes1..120 plus boundaries,
obstacles and cursor positions, and check every map/sentinel byte, free count,
largest bound, cached run and empty-page count. No production helper or backing
state is replaced.

All2092 existing heap/sentinel initializer bytes across seven records agree with
the original file or PE loader zeros, including all three actual source DIR32
references. build/crt-reallocation-data-check.json binds both audited objects.
The startup initializer audit retains64 bytes across14 records, including the real
scope record at47afe0; it requires a complete matching owner extent length before
placing any local label. No new static backing is introduced. These checks do not
establish complete section/link layout, original-binary differential execution,
the remaining resize instruction bytes or executable equality.
