# Windows texture producer and expansion

> Byte-matching update (2026-11-06): the current [VC4.2 foundation recovery](windows_lisa_vc42_foundations.md) uses documented x87 instruction blocks for the affected calculations. The complete LISA unit remains blocked by its retained precision guard. Modern-compiler execution results below are historical and do not validate the current source or establish byte matches.

## Provenance and ownership

The authentic standard Windows target is `Ignition/Ignition/IGN_WIN.EXE`,
SHA256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base00400000. Local doctor/fingerprints and fresh bounded Ghidra responses
were checked on2026-10-30. Active authentic Ghidra identity is the user's operating
assumption; server reachability does not independently identify its program.

| Routine | RVA / VA | Bytes | FPO local / argument DWORDs |
| --- | --- | ---: | --- |
| Lisa_GenerateTextureSpanTable | 475C0 / 004475C0 | 2377 | 49 / 5 |
| Lisa_GenerateMipmaps | 47280 / 00447280 | 830 | 272 / 9 |

Their complete extents have SHA256
`9af6f28ef9dcc4087f602e91912deff28c474c289f38037bae405f6479b97f52`
and `f80d9fd72a38de85a68a58108a5cd8931f8604e359881314797d5aed1204307d`.
The contract checks complete disassembly/FPO coverage and exact call targets.
Expansion calls original calloc twice syntactically and free once; the producer
calls calloc, actual ftol, both previously reconstructed filters and expansion.
These are directly compiled Lisa C89 bodies, not extracted DOS implementations.
Original translation-unit names and compiler identity remain unknown.

The new20-byte private cache entry is a DWORD key plus16 bytes viewed as4x4
pixels or four DWORD rows. The84-byte public binding contains five mip pointers
and sixteen expanded-plane pointers. Size/offset assertions establish20/84 and
the expanded-pointer section at+20. Existing byte-view texture handles publish
that section, not a newly invented raw image interface.

Both bodies reuse owned allocation list/count VA63C5D0/D4 and memory-touch
regions/DWORD count VA63B610/63C5B0. They reuse the existing four-byte RGB/padding
palette and RGB64 lookup VA4CDD18. A single new Lisa-owned cell at VA49C9B4 keeps
its independently checked file-backed initial value **13131313**, not0 or1.
Only direct reads are known, in this producer and the pending opcode initializer;
its broader meaning/setter is unresolved. Nonzero skips expansion; no invented
setter or boolean normalization is introduced.

## Expansion behavior

The five cdecl slots are source bytes with256-byte row pitch, four-byte palette,
unused DWORD, signed source height and a sixteen-pointer output table. Treat the
return as void; incidental EAX is not an integer success contract.

The routine calloc-allocates65,536 cache entries, writes the first key1, then
clears every key to0. For each of four64-column source strips it calloc-allocates
`height*1024+65535` wrapping bytes and rounds the working address to64KiB. The raw
allocation is registered before the memory-touch region and four output-table
entries. All four entries for a strip receive the same aligned pointer.

Each source2x2 index tuple becomes a packed DWORD key. Its bucket is
`((key>>17)+lower_left+upper_right+key)&65535`. A key mismatch replaces the bucket
and generates a4x4 pattern. Vertical color interpolation truncates to integer
before horizontal quarter-step mixing, channel feedback and+8 quantization.
Feedback runs across all sixteen pattern pixels and resets for the next source
tuple. Each generated row's first byte is written early to the output; the final
four cached DWORD rows then copy at output strides0/256/512/768. The private cache
is freed; the four registered raw planes remain lifecycle-owned.

Preserve the original zero-key quirk: an untouched bucket's key and pattern are
both zero, so an initial all-zero source tuple hits an uncomputed zero pattern,
even with a nonzero palette color0. A later nonzero key colliding in bucket0 can
make a subsequent zero tuple miss and generate a different pattern. The checked
collision tuple `(32,255,64,1)` hashes to0. Both cases are independently tested.

## Producer behavior and actual callers

Nine cdecl slots are texture-handle reference, progress weight, unused DWORD,
level count, tile width/height, sheet height, unused child option and RGB768-byte
palette. Return is0. The producer copies only RGB channels into a local256-entry
four-byte palette; the fourth byte remains untouched and all called bodies
ignore it. No invented initialization of private padding is required.

An84-byte calloc binding is registered, all five mip pointers and expanded[0]
start as the input source, and the progress calculation uses signed-wrapped
`weight*3`, binary64 constant1/128, binary32 spills/doubling and signed64 ftol
with low32 consumption. The private completed counter saturates at6000.

For each additional level, the routine sets the existing scene-reset/touch
iteration cells to1, allocates/aligned-registers `sheet_height*256+65535` bytes
and filters complete tiles. The first level calls the real2x2 filter; later
levels call the real block filter with the current level index as distance.
Partial tile rows/columns stay calloc-zero. At most the first five mip pointers
are exposed, while further planes still allocate/register. Remaining mip slots
repeat the most recent source. The handle then publishes binding+20. Only zero
mode and level count greater than1 call the actual expansion child, using the
original input source, not the last filtered level.

The menu call at VA40CC5A supplies levels0, tiles64x64 and height100, so it builds
the binding without executing filter/expansion loops. Race detail1 at VA41B54F
first calls pending lookup initializer48620, then calls this producer at41B58C
with levels3 and tiles64x64 for the first sheet. Its other car-sheet calls use
levels0. The contract includes those geometries and forced-zero mode; it does
not claim actual asset loading or execution of those unreconstructed callers.

## Validation contract

Run `uv run tools/verify_lisa_texture_producer.py --record`. It compiles the whole
production Lisa translation unit with the existing provisional GCC32-bit/x87 C89
configuration and links a focused DLL. The complete original bodies and actual
original ftol/filter/expansion children execute; successful game substitutes are
not used. Raw/instruction/linked equality and original compiler settings remain
unproven despite EXACT behavior annotations.

Emulation uses explicitly controlled CRT calloc/free boundaries. Six expansion
pairs include four full independent pixel/cache oracles and two allocation
failure prefixes. Thirty-two producer pairs include27 independent successful
oracles, three allocation failures and two divide-zero prefixes. Successful
public cdecl stack/nonvolatile registers, raw CW and empty x87 stack are checked;
incoming argument slots remain unchanged. Every compared profile includes full
caller RAM, private cache/owned block bytes and canaries, binding/plane tables,
lookup/touch/scalar state, ordered scalar publications and allocation events.
Faults compare operation/address/size or interrupt plus memory/publication prefix
and CW. Faulting generated code can retain different live x87 scratch; private
FP stack/register state at a fault and FPSW/trap equivalence are not claimed.

Native Windows passes60 expansion and72 producer pairs: eleven profiles in all
twelve masked precision/rounding modes. Original HIGHLOW relocation30000000 and
forced rebuilt loader relocation are exercised. The actual original57-byte heap
initializer at VA46AE90 (SHA256
`ec42e04c57c285cd1ae4151b7ef75542b5b59db625e5ad61310456c77dfd3706`),
real original/rebuilt engine memory initialization, calloc/free, full texture
graph and owned cleanup run on each side. The host resets touch storage for each
independent profile; it does not claim that real game cleanup resets that state.

All produced pixels compare byte-for-byte across images and against independent
coordinate/cache-model FNV checksums, including100-row expanded planes and the
race256x128 three-level path. Binding identities, every new owned/touch entry,
unchanged old entries/tails, zero alignment padding, caller inputs and scalar
control are checked. FNV supplements complete paired bytes and is not provenance
hashing; archived artifacts receive normal SHA256 tracking. Native control checks
use the real CRT API, not a claim of raw native GPR/CW or hardware entry counters.

The archive preserves DLL, native probe, generated profiles/oracles, stdout and
host/compiler/command manifest. Full126-contract completion, fidelity audit,
synchronized exports and normal staged/hooks checks are required before commit.
The shared builder also exports these bodies/filter dependencies and the common
texture state. Its strict compiled call inventory includes the eight new direct
calls, with symbolic targets and actual generated instruction order checked;
the total-count/ordered-target assertions remain enforced.

## Remaining limitations

Source/palette/lookup are explicit fixtures. Actual lookup/cache initializer48620,
menu resource initializerCA60, MenuTick2C00, main state dispatcher172B0 and native
whole-game startup/menu/input/presentation/audio/music/audibility/races remain
open. Native OOM/faults, arbitrary aliases/private stack, concurrency, unmasked
exceptions/FPSW and original toolchain/Windows95 compatibility remain unproven.
This DLL and its native heap integration are not a rebuilt playable game.
