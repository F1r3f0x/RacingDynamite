# Retiring the remaining manual CRT reconstruction

The user authorized the pinned compiler's default runtime libraries and requested
removal of the unused archive-backed functions. This completes that cleanup after
the earlier53 provided entries and21 preservation owners were removed.

All296 remaining CRT function assignments from50 complete source owners are now
external library identities. The source bodies, unused headers, manual-only
metadata producers, reconstruction checks and their tests are deleted. No manual
CRT translation unit is compiled, compared or passed to production linking. The
normal pinned LIBC/OLDNAMES resolution supplies the runtime. No extracted archive
object, replacement body, executable instruction patch or modern tool is added.

## Authenticated ownership and unchanged evidence

The target remains IGN_WIN.EXE,915968 bytes, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The locked LIBC and OLDNAMES SHA-256 values remain
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370 and
2593c14f0b284df06d588bbfbd43d92b77d2ffb82708c026913108e1da0dbf9c.

`decomp/runtime_providers.json` preserves all349 external function names, ABIs,
ordered logical ranges and original fingerprints. Database source assignments
become null and the analysis stage becomes analyzed; historical matching_runs and
original evidence paths remain unchanged. Unused CRT module assignments and
orphan module records are removed. A provider cannot acquire a game
classification, changed ABI/ranges/hash or source assignment. Every CRT inventory
entry must have external ownership. These identities support game-call relocation
resolution; they do not establish linked vendor-code or executable equality.

A fresh read-only Ghidra session first authenticates the program SHA-256, then
checks all296 complete physical regions (43173 bytes) and requests original
incoming references for all296 logical entries. Its593 responses and decoded
inspection listings are saved in build/runtime-retirement-layout-trial/original-evidence.json,
SHA-256 ff7de7a8ff33a4a0e86de6d970ca95e93d65b7973b372d85baf84ec955dca98c.
Linear listings are inspection aids; whole authenticated extents remain authoritative.
No Ghidra or original binary changes are saved.

The complete physical source-region metadata moves into authenticated external
coverage alongside the eight-byte VC20XC00 library marker. All original ranges and
fingerprints are checked; no instruction payload is emitted from that metadata.
The .text audit still rejects overlaps, unknown gaps, moved boundary ranges and
relocations in gaps. The175 renderer fragment bytes remain unproduced.

## Assertions and retained game backing

All86 layout/width assertions from the deleted C files now compile in
`decomp/metadata/windows_runtime_layouts.h`, included by the existing code-free
`windows_runtime_abi.c`. All existing header assertions remain in the actual
include closure. The duplicate four-field CrtFloatingDigits source view uses its
identical existing header definition. The result-frame pack(4) remains explicit.
The pinned compiler proof still rejects any runtime code, storage or public symbol;
this assertion object is never linked. Unused instruction-body headers are removed.

The game-facing runtime declarations remain in use. The full shared zero-data
span, all game labels and all layout assertions are preserved. Eighteen CRT-only
zero-region aliases are removed with their absent consumers; neither the data
extent nor its generated zero bytes changes. The unused72-byte CRT FP numeric
producer, absolute FS symbol producer, manual startup scope/marker/decimal-table
producers and old short-trig/source-only layout paths are retired. Those runtime
contributions come from the default libraries. The game constructor pointer is
still compiled and verified as code-free metadata, and the original/linked eleven
constructor and termination slots and all three relocations remain mandatory.

Whole library-member audits still authenticate their locked inputs and check
actual linked owners, bytes, data, references and frames. Their callee identity
checks now reference external provider evidence rather than deleted source paths.
Game function comparisons, source-region mappings, dependency/data/frame/resource/
import audits, private-symbol companion checks and whole-image diagnostics remain
strict. Cleanup does not certify native game acceptance or original image layout.

## Progress accounting

Immediately before retirement the fresh queue has1005 relocation-aware matches,
94 differences and0 blockers across1099 source functions. Of these,293 matches
and3 differences are CRT functions now supplied by the pinned default libraries.
After retirement the expected source queue has712 matches,91 differences and0
blockers across803 functions. All712 existing non-CRT matches must be preserved;
retired library routines contribute no source reconstruction progress. The five
previously pending game matches are committed independently before this cleanup.
Current build/comparison/link results, rather than these expectations, determine
reported progress. Whole-executable equality remains unfinished.

## Removed source owners and affected RVAs

Each owner was declared through normal module preflight before deletion. The
following table records the unchanged original ownership boundaries; source and
instruction details remain recoverable in Git history and the existing evidence.

| Former source owner | Original RVAs |
|---|---|
| `decomp/src/crt_87_exception.c` | 0x72100 |
| `decomp/src/crt_arguments.c` | 0x6E620, 0x6E6C0 |
| `decomp/src/crt_binary_math.c` | 0x73780, 0x759A0, 0x759E0, 0x75A00, 0x75A30, 0x75A70, 0x75AE0, 0x75BD0, 0x75BF0, 0x760E0 |
| `decomp/src/crt_binary_neighbors.c` | 0x75C20, 0x75C40, 0x75C60, 0x76090, 0x760B0 |
| `decomp/src/crt_binary_scale.c` | 0x75D80, 0x76640 |
| `decomp/src/crt_bounded_copy.c` | 0x722E0, 0x73DF0, 0x76E30 |
| `decomp/src/crt_calendar.c` | 0x6F9F0, 0x729A0, 0x729C0, 0x72C70, 0x72ED0 |
| `decomp/src/crt_case_conversion.c` | 0x71540, 0x71550, 0x78A40 |
| `decomp/src/crt_collation.c` | 0x76570, 0x768C0, 0x76B40 |
| `decomp/src/crt_ctype_predicates.c` | 0x73170, 0x731B0, 0x731E0, 0x73210, 0x73240, 0x73280, 0x732B0, 0x732E0, 0x73320, 0x73360, 0x733A0, 0x733D0, 0x733F0, 0x73400, 0x73450 |
| `decomp/src/crt_environment.c` | 0x6E530, 0x75900 |
| `decomp/src/crt_environment_block.c` | 0x6E8A0, 0x6EAA0 |
| `decomp/src/crt_environment_update.c` | 0x765B0, 0x76E60, 0x770B0, 0x77110 |
| `decomp/src/crt_exception.c` | 0x6E1F0, 0x6E350 |
| `decomp/src/crt_exit.c` | 0x697E0, 0x69800, 0x69820, 0x69830, 0x69840 |
| `decomp/src/crt_extended_arithmetic.c` | 0x73E50, 0x73EC0, 0x73F00, 0x73F40 |
| `decomp/src/crt_extended_scale.c` | 0x76240, 0x764F0 |
| `decomp/src/crt_fdiv.c` | 0x6D370 |
| `decomp/src/crt_fdiv_probe.c` | 0x6BBF0 |
| `decomp/src/crt_float_convert.c` | 0x71640, 0x716B0, 0x71720, 0x717D0, 0x717F0, 0x71800, 0x71820, 0x718D0, 0x71AA0, 0x71AC0, 0x73E20 |
| `decomp/src/crt_float_env.c` | 0x712D0, 0x712F0, 0x71310, 0x71360, 0x71380, 0x713B0, 0x71460, 0x714F0, 0x75570, 0x75590, 0x755B0 |
| `decomp/src/crt_float_format.c` | 0x6BC70, 0x6BCE0, 0x6BD40, 0x6BD60, 0x6BDB0, 0x6BEF0, 0x6BFF0, 0x6C0A0, 0x6C0D0, 0x6C100, 0x6C170, 0x71530, 0x71B70, 0x71BF0, 0x71C30 |
| `decomp/src/crt_float_output.c` | 0x71CC0, 0x71D30, 0x747D0 |
| `decomp/src/crt_fmod.c` | 0x6991A, 0x69924, 0x6D2A4, 0x6D2AB, 0x6D2DD, 0x6D307, 0x6D346, 0x6DB76, 0x6DD7C, 0x6DE2E, 0x6E034, 0x6E0E9, 0x6E0EF, 0x6E0F5, 0x6E0F8 |
| `decomp/src/crt_fmod_entry.c` | 0x69910 |
| `decomp/src/crt_fp_exception.c` | 0x74C30, 0x74CF0, 0x74DE0, 0x75150 |
| `decomp/src/crt_fp_status_raise.c` | 0x755F0 |
| `decomp/src/crt_heap.c` | 0x692C0, 0x693B0, 0x69400, 0x69420, 0x69470, 0x694B0, 0x694C0, 0x6AE40, 0x6AE50, 0x6AE60, 0x77190 |
| `decomp/src/crt_integer_input.c` | 0x6A010, 0x6A0C0, 0x6A0D0 |
| `decomp/src/crt_intrinsic_dispatch.c` | 0x6CE60, 0x6CE9E, 0x6CED4, 0x6D045, 0x6D071, 0x6D1A0, 0x6D207 |
| `decomp/src/crt_inverse_trig.c` | 0x6CDB0, 0x6D293, 0x6D29D, 0x6D2B2, 0x6D363 |
| `decomp/src/crt_inverse_trig_entry.c` | 0x69630, 0x6963A, 0x69641, 0x69648, 0x69652, 0x6965C, 0x69663, 0x6966A |
| `decomp/src/crt_locale.c` | 0x6F950, 0x71F70, 0x726B0, 0x72870, 0x73060 |
| `decomp/src/crt_locale_mapping.c` | 0x73970, 0x73BC0 |
| `decomp/src/crt_long_double_input.c` | 0x71AE0, 0x71BB0 |
| `decomp/src/crt_math_error.c` | 0x74B70, 0x74BC0, 0x75410, 0x754C0, 0x754F0, 0x75520, 0x75560 |
| `decomp/src/crt_multibyte.c` | 0x6E380, 0x6E3A0, 0x6E3C0, 0x6E3E0, 0x6E400, 0x6E420, 0x6E440, 0x6E460, 0x6E480, 0x6E4A0, 0x6E4C0, 0x6E4F0, 0x6EEF0 |
| `decomp/src/crt_multibyte_search.c` | 0x77340 |
| `decomp/src/crt_multibyte_setup.c` | 0x6EC30, 0x6EE10, 0x6EE60, 0x6EEC0, 0x6EF00 |
| `decomp/src/crt_pow_special.c` | 0x73530 |
| `decomp/src/crt_power_entry.c` | 0x6A980, 0x6A98A, 0x6A994, 0x6A99B, 0x6A9A2, 0x6A9AC, 0x6A9B6, 0x6A9BD |
| `decomp/src/crt_power_kernel.c` | 0x70930 |
| `decomp/src/crt_runtime_error.c` | 0x69AF0, 0x6F200, 0x6F240, 0x6F440, 0x72240 |
| `decomp/src/crt_seh.c` | 0x6E0FC, 0x6E11C, 0x6E13E, 0x6E1A6, 0x6E1C9, 0x6E1D2, 0x6F11C, 0x6F1D9 |
| `decomp/src/crt_small_block.c` | 0x6AE90, 0x6AED0 |
| `decomp/src/crt_startup.c` | 0x69540, 0x69560, 0x69570, 0x695B0, 0x697B0, 0x698F0, 0x69950, 0x69AA3, 0x6BBD0, 0x6BC40, 0x76210 |
| `decomp/src/crt_stdio.c` | 0x69100, 0x69170, 0x69360, 0x69390, 0x695C0, 0x69770, 0x69B20, 0x69D20, 0x69D40, 0x69DE0, 0x69F90, 0x69FC0, 0x69FD0, 0x6A500, 0x6A540, 0x6A590, 0x6A600, 0x6A610, 0x6A6A0, 0x6A770, 0x6A790, 0x6A9D0, 0x6AAA0, 0x6AAE0, 0x6ABD0, 0x6B940, 0x6BB50, 0x6C1A0, 0x6D0B0, 0x6D150, 0x6EF10, 0x6F0F0, 0x6F470, 0x6F770, 0x6F820, 0x6F8E0, 0x6FAE0, 0x6FB50, 0x70B40, 0x70C00, 0x70CB0, 0x70D40, 0x70D90, 0x70E40, 0x70E90, 0x70EB0, 0x71F40, 0x723E0, 0x724D0, 0x73800, 0x76190, 0x787C0 |
| `decomp/src/crt_string_duplicate.c` | 0x773D0 |
| `decomp/src/crt_wide_output.c` | 0x75650 |
| `decomp/src/crt_wide_string.c` | 0x72220, 0x73B80, 0x758C0, 0x76B00 |

## Default library common allocation order

The font table starts at VA 0x63F2E0. Its 30 records of 1,600 bytes end at
0x64AE60. The remaining 4,384 bytes of the original writable section contain
nine runtime COMMON allocations. The pinned LIBC symbol declarations total
4,380 bytes. A four-byte gap before the standard input buffer accounts for
the rest.

| Pinned LIBC symbol | Original VA | Bytes |
| --- | --- | ---: |
| `___pioinfo` | 0x64AE60 | 256 |
| `__nhandle` | 0x64AF60 | 4 |
| `__crtheap` | 0x64AF64 | 4 |
| `___piob` | 0x64AF68 | 4 |
| `__bufin` | 0x64AF70 | 4096 |
| `__nstream` | 0x64BF70 | 4 |
| `__acmdln` | 0x64BF74 | 4 |
| `___onexitend` | 0x64BF78 | 4 |
| `___onexitbegin` | 0x64BF7C | 4 |

The complete pinned `_file.obj` stream table has two relocations to
`__bufin`. They are the pointer and base fields of stdin at original VAs
0x4BB170 and 0x4BB178. The private exit worker is identified by the direct
call from `exit`. Its four address operands distinguish the two exit table
pointers. References from the low-I/O initializer, free, stream cleanup
and command-line initialization identify the other allocations. The 99
runtime HIGHLOW operands include one pointer four bytes into `___pioinfo`.
Three additional operands in the font initializer, shutdown and parser
point one past the font array. The linker check validates all 102 according
to their actual consumers, including the font bounds.

A control link with the production response file reproduced the previous
image exactly. Naming the nine real COMMONs in native order after the game
functions in the existing LINK 4.20 order file reproduced all nine relative
addresses and the four-byte gap. Forcing individual member references did
not produce that order. Production still uses the locked default libraries.
Their allocations keep the map owner `<common>`. The game and runtime code
objects, public function order and original data are retained.

The full shared zero domain is covered jointly by the game storage and
these pinned default-library allocations. Their boundary is the actual
one-past font address. See windows_zero_fill_layout.md for the complete
domain check. Original absolute placement and private BSS remain open.
