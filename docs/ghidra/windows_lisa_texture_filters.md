# Windows texture filters

For the current qualification see [the C filter and palette reviews](../ports/lisa-texture-cube.md).
The earlier machine-code comparisons below are historical.

## Target, boundaries and placement

The primary `IGN_WIN.EXE` SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x00400000`. Local doctor/fingerprints and fresh Ghidra disassembly
were checked on2026-10-30. Authentic active Ghidra program identity is the user's
operating assumption, not an automated identity-endpoint check.

| Reconstruction | RVA / VA | Bytes | FPO local DWORDs / argument slots |
| --- | --- | ---: | --- |
| Lisa_FilterTexture2x2 | 0x47FB0 / 0x00447FB0 | 575 | 11 / 7 |
| Lisa_FilterTextureBlock | 0x481F0 / 0x004481F0 | 1069 | 21 / 8 |

The respective complete extents have SHA256
`c2a1dafad6cd5449efcb166ed91a0fa82127000ccd8260a505ac07ae34228268`
and `e6d76b82caafa2d4908b3c93418f0fad5276780945e21e31f7d0a21f605cf9d3`.
The verifier checks FPO, complete disassembly coverage, final RET, absence of
calls/floating-point instructions and actual lookup references. Both have one
known call site in the pending nine-slot mipmap generator RVA47280, at VA4474BC
and4474E4 respectively. Legacy Ghidra names are hypotheses; no DOS provenance is
transferred. Original translation-unit names and compiler remain unknown.

These scalar texture leaves belong to the direct Lisa C89 module and share one
262,144-byte RGB64-to-palette lookup at VA004CDD18. The mapped original bytes are
zero BSS, checked independently. The source owns this backing once; forthcoming
RVA475C0/47280/48620 consumers/initializer must reuse it. No invented nearest-color
initializer is introduced. Actual initializer48620 and its disk-cache behavior
remain pending. Tests supply an explicitly identified lookup fixture.

## ABI and preserved behavior

Both public interfaces are cdecl and void: source, destination, signed width,
signed height, signed common row stride, four-byte RGB/padding palette and an
unused DWORD. The block filter adds a signed sample distance as slot8. The first
function's decompiler displayed only six arguments, but actual caller cleanup and
FPO establish seven slots. Argument7 is never read. No incidental EAX return
value is inferred from scratch registers.

Each output pixel accumulates four palette RGB samples. The first leaf uses the
current/right/bottom/bottom-right neighbors, duplicating boundary samples. It
emits **every** width/height pixel, not a half-sized image. The second leaf uses
four diagonal samples at the supplied distance with the original edge branches.
All three sums add8 and the previous pixel's channel error, clamp to0..1023,
then form a six-bit/channel lookup index. The chosen palette byte is written
before the three feedback channels read that chosen color. Feedback is
`(clamped_sum - 4 * chosen_channel) / 2`, truncating toward zero; it resets at
every row. The fourth palette byte is opaque and never read by these bodies.

The block filter retains an original lower-edge bug: when `y+distance >= height`
but `x+distance < width`, its lower-right sample reads **row zero**, while the
lower-left sample uses the last row. Its last-column lower-right branch uses
the last row. The assembler branch at VA44849D..4484C0 confirms this distinction.
An independently computed red-only palette/lookup fixture proves that replacing
this branch with conventional clamping changes output. No fix or behavior toggle
is added because the reconstruction preserves the original behavior.

Named channel arrays, row/neighbor coordinates and uint32 address wrapping replace
register/stack offsets in production. Volatile source/palette/table/output access
preserves tested live alias effects, including writing a palette byte before
feedback reads and modifying the lookup used by future pixels. Original argument
slots are used as mutable pointer scratch: 2x2 updates source/destination as it
advances, block updates destination per row. Volatile pointer parameters retain
these incoming-slot mutations with the current GCC ABI, and emulation compares
their final/fault-prefix values. This compiler-dependent storage choice is
separately tested, not claimed portable C caller-frame behavior. Private stack
aliases and concurrent mutation remain outside the contract.

Nonpositive heights return without memory access. Nonpositive widths perform
the original row/pointer progression without pixel access. Signed strides,
distance-zero/negative distances and selected wrapped-distance fault paths are
retained; no new size/pointer guards or successful game-child substitutes exist.
The behavior compiler is the established provisional32-bit GCC/x87 C89 build;
original compiler/ABI packing directives/build settings remain unidentified.
The palette entry is exactly four byte-sized fields; whole-module compilation
enforces its direct production use. EXACT annotations express preserved behavior,
not passing raw/instruction/linked equality.

## Validation

Run `uv run tools/verify_lisa_texture_filters.py --record`. It compiles the entire
production Lisa translation unit and links a focused DLL. Both complete original
bodies execute directly, with no child-call boundary inside either leaf.

Emulation passes117 2x2 pairs and166 block pairs. Full256KiB caller storage,
full256KiB lookup, ordered byte writes, access-fault operation/address/size,
pointer argument-slot mutations, cdecl stack/nonvolatile GPRs and raw CW/empty
x87 stack are compared. The respective17/18 faults include source/destination/
palette guards, read-only output and one selected wrapped-distance fault.
All100/148 nonfault pairs also match an independent coordinate-based pixel oracle
for every caller/lookup byte. Palette extremes and the original edge-bug fixture
include12 masked FP modes; the original bodies contain no FP instructions.

Native Windows passes684 2x2 pairs and1,128 block pairs, across12 masked FP modes.
Every nonguard fixture includes actual execution of both images, original
HIGHLOW relocation to30000000 and forced rebuilt DLL relocation. Both sides
compare all512KiB against each other and separate independently generated
coordinate-oracle FNV checksums. The native set includes both full256x256 images,
signed/zero strides, source/output/palette/lookup overlaps and the original edge
bug. FNV supplements full paired bytes and is not treated as a collision-resistant
provenance hash; the archived artifacts themselves receive SHA256 tracking.
The native caller checks scalar CRT FP control; raw CW/GPR/argument-frame checks
belong to emulation, not this native host. No hardware entry counters are claimed.

The archive preserves the DLL, probe, generated cases/oracle checksums, result
log and exact host/compiler/command manifest. Full125-contract completion,
fidelity audit, synchronized exports and staged hook checks are required before
commit. Compilation, emulation and native evidence are recorded separately for
each verified RVA; no instruction or linked match is recorded as passing.

## Limits and next work

This proves two texture leaves with supplied lookup/palette/input storage. It
does not prove actual table initialization/cache, mipmap/span-table allocation,
asset loading, menu resource initialization, full scene rendering or game parity.
Native fault/guard behavior, arbitrary pointer/private-stack/global aliases,
concurrency, unmasked traps/FPSW and original compiler/Windows95 compatibility
remain unproven. Incoming-slot storage is tied to the tested behavior compiler.

Next reconstruct span-table child475C0 and parent47280, then resource initializer
CA60 and genuine frontend orchestration. Initializer48620 also belongs to the
race texture path. Startup, interactive native menus/input/presentation, complete
audio/music/audibility and representative playable races still need acceptance
in a rebuilt standard Windows game. The goal is active and incomplete.


## Current VC4.2 prototype qualification

The header now retains the three top-level volatile pointer-object qualifiers
already present on the definitions. This removes VC4.2 C++ overload-resolution
failures without changing the seven/eight-word call interfaces or either body.
The current production frontend remains C; complete C++ compilation alone does
not establish original language or qualify private data identities. See
[the paired whole-owner controls](windows_lisa_filter_prototype_qualification.md).
