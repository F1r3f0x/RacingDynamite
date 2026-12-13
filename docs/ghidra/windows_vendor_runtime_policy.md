# Authorized pinned vendor runtime

On 2026-11-20 the user instructed: "Change that policy and allow it to use the
default libraries" and asked to stop spending time reconstructing those runtime
routines. This explicitly supersedes the earlier source-only CRT link policy.
Game reconstruction, all established matching evidence, layout assertions and
the prohibition on copying instructions from IGN_WIN.EXE remain in force.

## Runtime source and ownership

The default production path uses the existing pinned VC++ 4.2 toolchain's CRT
archives. It does not download another compiler or assembler. All 125 current
compiled owners request `LIBC` and `OLDNAMES` in their real .drectve sections.
The locked LIBC.LIB SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`;
OLDNAMES.LIB is
`2593c14f0b284df06d588bbfbd43d92b77d2ffb82708c026913108e1da0dbf9c`.
Thus this target uses LIBC, not an unverified switch to LEGO Island's LIBCMT.
Library basenames and full bytes must resolve through the compiler lock. LIB is
set to the pinned library directory; path-bearing, unknown, altered or disabling
default-library directives fail closed.

The original eight DLL import libraries retain their explicit authenticated
bindings and generated DINPUT/DPLAY support. Compiler-provided CRT instructions
are permitted vendor inputs, not source-reconstructed C and not instruction
payloads copied from the target executable. No replacement game helper or
modern compiler fallback is authorized by this change.

`link_production.py` defaults to vendor runtime ownership. It first retains the
strict reconstructed-runtime link as a preservation checkpoint, with default
libraries enabled. It then excludes the 62 reconstructed CRT owners from the
production image and links all 63 complete game owners with the vendor runtime
and real WinMainCRTStartup entry. The old CRT sources/receipts are retained;
future effort should target game reconstruction and authentic vendor layout,
not reimplement compiler-runtime routines supplied by the pinned archives.
`--runtime reconstructed` selects the checkpoint explicitly.

The baseline's 1155 complete source code bodies and the vendor image's 804 game
bodies are separate scopes. Vendor functions must not inflate reconstructed-C
match counts. The baseline continues to build every prior owner and enforce
every protected match, numeric/data recipe and layout assertion. Its result
is not substituted for the game/vendor image's own provenance audit.

## Four legacy source names

Game objects import 45 runtime names, of which 41 already have their standard
vendor spelling. Four project-era neutral names need canonical link bindings:

| Game-object import | Pinned vendor export | ABI / original RVA |
| --- | --- | --- |
| _Crt_New | ??2@YAPAXI@Z | cdecl scalar allocation, DWORD size / 0x694B0 |
| _Crt_Delete | ??3@YAXPAX@Z | cdecl scalar deletion, pointer / 0x694C0 |
| _Crt_SeedRandom | _srand | cdecl DWORD seed / 0x694D0 |
| _Crt_Random | _rand | cdecl integer return / 0x694E0 |

The link copies change only undefined COFF name records and string-table
metadata. All section payload bytes, sizes, flags, symbol values/classes,
relocation offsets/types and symbol indexes are checked unchanged. Defined,
nonexternal or auxiliary-bearing symbols and unsupported trailers are rejected.
No adapter instructions, call wrappers or byte patches are emitted. Canonical
vendor exports resolve the actual relocations, and the complete game-code audit
compares those unchanged bodies against the resulting image.

A fresh identity-first discard-only Ghidra session authenticated 72 responses and
4,198 bytes, including all four complete entries, the 404-byte original startup
and actual caller windows. Every returned byte independently agrees with the
original PE. Evidence is retained at `/tmp/ignition-vendor-runtime-evidence.json`,
SHA-256 `73202d2cd9c2d8abd77dda09363243145e3770f52e7367d11e74889fa131e839`.
The four functions and vendor WinMainCRTStartup each match the entire original
extent and all evidenced relocation operands from their pinned COFF members:
16, 14, 10, 42 and 404 bytes respectively. Those address correspondences are audit
evidence, never inputs for rewriting vendor instructions or replacing game code.

The original entry remains RVA 0x69950 in the target; the actual source/vendor
link entry can move until original layout is recovered. The five complete
entry checks do not claim full original vendor-code coverage or image equality.

The rotation dependency check also retains its full 39-byte _ftol hash and every
actual linked call operand. The vendor path requires LIBC:ftol.obj ownership;
the reconstruction path still requires crt_float_to_integer.obj. The archive
audit authenticates the entire relocation-free 39-byte code section, its public
entry, flags and original RVA 0x6950C. The library owner cannot exempt changed
helper bytes or another owner. This raises the bounded vendor entry audit from
five functions to six; it does not certify the remaining vendor code.

## Scoped maps and independent private-data proofs

LIBC legitimately contains repeated file-static names such as _wcsncnt in
separate archive members. They are not duplicate public definitions. Raw maps
are retained; the game audit excludes only LIBC's owner-scoped static table rows
from unqualified global lookup. Ambiguous public names, game statics and unknown
vendor owners still fail closed. The existing strict reader remains the default
for reconstruction checks. No source/function comparison is normalized or masked.

The prototype links with all 62 CRT source owners excluded. Its first audit
verifies 801 of 804 game bodies; three require independent bindings for private
numeric data in math3d, network and race_midpoint. Production uses the existing
COFF companion method, retaining every whole-contribution comparison, public
RVA anchor, semantic relocation check and runtime-byte comparison. Only the
map reader gains explicit vendor-static scoping. Addresses are not inferred
from instruction operands to pass the private game-data check.

## Acceptance and unfinished work

Tests cover altered/unpinned libraries, path injection, disabling directives,
metadata-only aliases, rebinding attempts against definitions, preserved payloads,
scoped private names, duplicate globals/game statics and the default runtime
selection. The normal completion, tests, fidelity/provenance/export audits,
actual-index gate and commit hook remain required.

The vendor result must bind archive hashes, actual member ownership, all game
objects, the exact alias metadata edits, independent private bindings, imports,
entry, output/map hashes and the strict reconstruction checkpoint. It is labeled
linked_vendor_unverified. Original vendor-region coverage/layout, complete
non-code layout, two clean identical rebuilds, original file equality and native
game smoke checks remain unfinished. No result here certifies release readiness.

## Raw linker debug metadata

The original 272-byte ANSI EXENAME overlay has three zero bytes between the
Unicode flag and the filename. Pinned LINK 4.20.6164 allocates the record at
linker VA 0x42A6CE. It writes offsets 0 through 8 and clears the filename
buffer starting at offset 12. Offsets 9 through 11 retain the heap contents.

Through revision `2ffcedbd`, the vendor producer overwrote these three bytes.
Two fresh builds of that revision agreed after the write, but their raw
reserved fields were `000300` and `000c00`. Their raw SHA-256 digests were
`f67bae04b7d2aeb66d133710a650bd5fb4ffe20c1398d97ec5617d3b73f89f86`
and `8e3aa0a440088b311a08dda1ef17985ccde2ec787d9dfcc168269cccb79c4a62`.
Those builds establish reproducibility only for the processed artifact.

The Linux primary link now runs the same authenticated LINK.EXE under a
source-built Wibo host. A generic drive mapping presents the build directory
at the recorded project path. LINK reads local input basenames and
`/ORDER:@order.txt`. The existing wall-clock source supplies the recorded
PE timestamp to that process. Wine still runs the compiler, PDB seed builder
and independent COFF evidence link. Game objects and the pinned LIBC and
OLDNAMES archives feed both primary and evidence links.

With the preceding revision's complete inputs, twelve fresh raw links
across two directories per response-file/direct and verbosity combination
produced SHA-256
`226c1d0b0a071a24ab7328e123b863181eb9e42da9778d74b387fc9621aaa048`.
This equals the previous processed image. The verifier now reads the entire
raw image, checks the authenticated reserved value, record bounds,
non-overlap and header fields, then rechecks its hash after the game and
runtime audits. A nonzero value fails validation.

The host recipe records its repository, revision, drive-mapping patch and
executable SHA-256 in `decomp/toolchain.lock.json`. The host build used
GCC/G++ 16.2.1, GNU binutils 2.47, CMake 4.4.5, Ninja 1.13.2,
Python 3.14.10 and libclang 23.1.5 on x86-64 Linux. Upstream pins mimalloc
and authenticates the embedded Wine DLL downloads. The recipe fixes build
path prefixes and uses the host source revision's timestamp for mimalloc's
compile-time diagnostic string. It disables mimalloc's process-wide host
allocator override. The drive patch maps the guest drive in `src/files.cpp`.
A separately hash-locked generic heap patch initializes fresh guest allocations
and realloc growth, preserving the existing payload. The first host's unchanged
upstream heap passed the twelve controls above, but a later independent clean
network build exposed a reused nonzero byte. The heap condition and renewed
controls are documented in [the reproducibility evidence](windows_linker_heap_reproducibility.md).
Neither patch inspects LINK's instructions, record offsets or output files.
The historical host and compiler identity remain unproven.

The vendor image also runs the existing game numeric, text, resource, import,
renderer, CDP, FPO and section-placement checks. Its game-order projection must
contain exactly every linked game function; only the authorized CRT-owned rows
leave that scope. The full original reconstruction recipe remains checked in
the baseline. Game raster relative placements and extents retain their strict
assertions. The raw map and its owner-scoped game view are both hash-bound.
Retired CRT source-order selectors are removed from the vendor response file,
not ignored as linker warnings. No game order selector is removed.

The later instruction to remove unused code requires cleanup after replacement
verification: remove redundant CRT implementations and obsolete checkpoint
plumbing, keep still-used game declarations, and preserve historical evidence
in Git. Retaining the checkpoint is a migration step, not the final architecture.

## Game constructor ownership

The retired startup owner also contained the game's registration of
Menu_InitModelDataThunk (RVA 0x2970). Removing that owner initially removed the
XCU slot, and the unchanged menu prefix assertion rejected the shifted data.
The vendor path therefore builds windows_game_initializers.c as a complete,
code-free metadata owner. It emits only the four-byte .CRT$XCU pointer with one
DIR32 relocation to the real menu function; section shape, public ownership,
payload and relocation are checked. The pinned runtime supplies the other ten
slots. The unchanged crt_tables.check_prefix checks all eleven DWORDs and all
three HIGHLOW relocations against the actual game/vendor callbacks. The vendor
audit additionally requires all eight boundary symbols and the game slot at
their original relative offsets and with the correct object ownership. No game
function changes and no constructor or layout assertion is removed.

## Keyboard thunk-group alignment

The original second import-thunk group starts with GlobalFree at RVA 0x77570,
is eight-byte aligned and contains 82 contiguous six-byte JMP thunks. Its last
GetDeviceCaps thunk begins at 0x77756, followed by four INT3 alignment bytes and
the keyboard table at 0x77760. These relationships and the full table already
have strict original and linked checks. Excluding the CRT owners shifted the
group start by two bytes and LINK emitted six padding bytes instead of four.

The vendor link copy raises only GlobalFree's COFF contribution alignment from
two to eight. It checks the native group endpoints, standard complete six-byte
SDK contribution, public owner, flags, IAT relocation and unchanged archive
indexes, symbol records and every payload byte. LINK supplies the alignment;
no padding instructions are written or copied. The unchanged keyboard adjacency
and all 114 import-thunk assertions remain mandatory. A development relink with
this metadata change passed all 48 game layout checks; fresh production and the
normal staged gate remain the acceptance path.
