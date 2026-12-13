# Pinned runtime ownership of the random stream

Affected module: crt_random. Original RVAs: 0x694D0 (10 bytes) and 0x694E0
(42 bytes). Shared writable DWORD: VA 0x4BB08C, initialized to one. The target
SHA-256 is 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The user's default-library authorization permits removal of the redundant C
implementation; historical source and comparison receipts remain in Git.

## Authenticated instructions and callers

A fresh identity-first, discard-only Ghidra session captured both whole bodies,
the complete state initializer and incoming code/data references, including real
caller windows. All 1,080 memory bytes from 23 responses independently agree
with the authenticated PE. Evidence: /tmp/ignition-vendor-random-evidence.json,
SHA-256 16d0450fba0248252ee629951d996235531da9d518892d2a2998c7f90baec999.
The earlier instruction/caller analysis remains in windows_crt_random_matching.md.

The setter reads its one stack argument, stores one DWORD and returns. The
42-byte generator reads and writes that same state, retains unsigned wraparound,
and returns the original masked/shrunk high word. Track loading calls the setter
with four-byte caller cleanup; menu, AI, scalar-math and LISA callers use the
no-argument generator. There is one shared stream with the original initial
state and no introduced synchronization or per-thread state.

## Complete archive producer

The locked LIBC.LIB hash is
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
Its rand.c COFF member hash is
334e2bdfcb379f4166d6cfd8082573837088f1cb1e8f187010e128e477aeccd1.
The member has exactly the two isolated public COMDATs _srand and _rand,
one four-byte writable data contribution _holdrand$S191, and two FPO records.
The FILE record names rand.c; this is the vendor member's filename and does
not assert an original game translation-unit filename.

The ownership recipe contains semantic numeric initialization, complete native
extents, ABI names and archive provenance. The build extracts the entire member
unchanged. It does not compile a substitute RNG, copy instructions from the
original, trim a section, manufacture code COMDATs or select a matching prefix.
Both complete functions and all three DIR32 state operands must match, and the
entire compiled and original data contribution must equal the numeric initializer.
Unknown code/data, extra functions, changed archives, ambiguous members, missing
bindings, wrong original bytes and partial ranges fail closed.

The module and inventory point to the runtime recipe. Fresh reports distinguish
vendor_archive producers from source compilation, while the existing protected
match gate still requires both RVAs to match. Source matching and archive-backed
matching counts are reported separately; the two existing matches are not two
newly reconstructed C functions. Game-facing seed/random declarations remain,
while the unused public seed-variable declaration and redundant implementation
are removed. No duplicate source archive is added.

The public header uses the reconstruction name CrtRandomSeed for its verified
32-bit unsigned seed argument. That typedef is consumed by the setter declaration
and introduces no storage. Removing the old extern without this API type changed
VC4.2's private identifiers and some register choices; the unchanged preservation
gate rejected nine matches. Complete-unit trials with the used seed type retain
all code and references of 346 functions in menu, race, network, LISA and the
wreck owner. No dummy declaration, instruction padding or comparison exemption
is retained. The type describes the native DWORD ABI, not an inferred original
source-level type name.

## Checkpoint linking and independent writable-state evidence

The transitional mixed checkpoint binds only the two authenticated neutral
imports to their canonical _srand/_rand spellings. Link copies change undefined
COFF names only; all code/data payloads and relocation sites/types remain intact.
Object-basename order preserves the checkpoint's prior data-owner ordering when
a runtime recipe lives outside decomp/src. Production still excludes all CRT
checkpoint owners and uses the actual default archive selection.

The archive's private state has a real COFF FILE scope rand.c in the independent
COFF-debug companion. An explicit recipe-backed initializer permission requires
runtime ownership, exact writable data flags, offset zero, the whole contribution
size and hash, no data relocations and exact initialized bytes in both images.
The existing complete-program displacement/relocation comparison, independent
public anchors and full function rechecks remain mandatory. Its address is never
inferred from instruction operands. Ordinary game private data retains the
readonly-only rule; a caller cannot authorize a game source this way.

These proofs preserve the RNG matches and remove its manual implementation.
They do not certify original final placement, whole-executable equality, compiler
identity or native game execution. The remaining CRT owners continue through the
same migration rather than further manual runtime reconstruction.

The mixed checkpoint also uses the existing semantic IMAGE_DEBUG_MISC.Reserved[3]
producer before the unchanged strict debug check. The new input-argument layout
exposed LINK 4.2's uninitialized reserved bytes there too. It changes only the
three SDK-reserved overlay fields; after generating zero, the development image
has exactly the preceding checkpoint's SHA-256
742c6487cb0804d5b8e7054fb66a8a78d50cc8a4e5a67157b98e6e7cd0696c60.
No runtime section, CodeView field or FPO byte is modified by this producer.
