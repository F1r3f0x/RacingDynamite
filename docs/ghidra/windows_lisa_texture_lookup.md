# Windows RGB64 lookup and disk cache

Target: authentic standard Windows `IGN_WIN.EXE`, 915,968 bytes, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Preferred base is `0x00400000`. RVA `0x48620` is VA `0x00448620`.
The complete FPO extent is 567 bytes, with 18 local DWORDs, two argument slots,
and flags 5132. Its SHA-256 is
`9e9228c8aa20aec3aff552592d41b69fbebe6fbb127b10f13ad76f7e523818a1`.

Local Ghidra 12.2 headless MCP `get_program_info` independently reports the same
SHA-256, PE/x86 Windows program, image base and entry VA `0x00469950`.
`decompile_function_by_address` and `get_function_calls` corroborate the complete
body and its sole known caller, `Race_InitSceneAndCars` RVA `0x1B470`, at
VA `0x0041B54F`. These queries use the separate `../ghidra-work/projects` copy
without saving changes. Local Capstone/FPO/PE inspection authenticates the
instructions, strings and BSS independently; Ghidra's signature is not ABI proof.
Raw query output remains under ignored `build/workflow/lookup-ghidra-*.json`.

## ABI and state ownership

The public function is cdecl with two four-byte stack arguments. Argument one
is unused. Argument two points to 768 bytes of packed RGB triples, distinct
from the four-byte palette records consumed by the reconstructed filters.
The caller passes its texture pointer and palette `g_* + 8`, cleans eight bytes,
ignores EAX, then calls mip producer RVA `0x47280`. The source therefore uses
`void Lisa_LoadOrCreateShadingTable(uint32_t, const volatile uint8_t *)` in the
existing direct C89 Lisa module. The original translation-unit name is unknown.
No register bridge, replacement UI, extra lookup backing or game stub is added.

The sole output is the existing zero-BSS 262,144-byte lookup at VA `0x004CDD18`.
Its index has six bits per channel: red bits 12..17, green bits 6..11, blue
bits 0..5. Each cube channel expands by multiplication by four to 0..252.

## Original behavior

1. Starting with zero, add each palette byte modulo 2^32, then rotate the
   accumulator left by one bit, for exactly 768 bytes.
2. Use the low sixteen bits as unpadded lowercase hexadecimal. Form
   `.\levels\<hex>conv.tab` in the original 32-byte local buffer. Verified
   string VAs are `0x0049C9D8` (directory), `0x0049C9D0` (`conv`),
   `0x0049C9C8` (`.tab`), `0x0049C9C4` (`wb`), and `0x0047C040` (`rb`).
3. Open with the actual old-CRT fopen at VA `0x00469390`. If it opens, read
   `size=1,count=262144` directly into the shared lookup using `0x00469170`,
   then close through `0x00469100` regardless of read length or close status.
4. Exactly 262144 returned elements means success. Contents, length beyond
   that prefix and checksum collisions are not validated. Preserve this trust.
5. Otherwise regenerate every entry in index order. Scan palette indices
   0..255; accumulate squared red, then green, then blue differences. Each
   partial distance must be strictly smaller than the current best before
   reading the next component. Start each cell at distance `0x7F000000`.
   Strict comparison keeps the first index on ties. Palette reads remain live;
   each lookup byte is written only after its complete search.
6. Reopen the same filename with `wb`. On success write all 262144 bytes via
   `0x00469B20` and close. Open/write/close failures do not change control flow
   or produce a game error. No mkdir, cache header or invalidation is invented.

All squared distances fit signed 32-bit arithmetic for the verified byte inputs.
The first candidate always improves the initial sentinel, so its saved index is
defined for every completed cell. EAX is incidental and not a caller result.

## Validation contract and current limits

`uv run tools/verify_lisa_texture_lookup.py` compiles the complete production
Lisa translation unit with the existing provisional i386 GCC/x87 settings and
links a PE32 validation DLL with real msvcrt imports. This is component tooling,
not a playable reconstructed executable or an original-compiler claim.

The whole-module build retains Lisa's CRT references even in older focused
DLLs. Its common import archive now explicitly supplies `_ultoa`, `fopen`,
`fread`, `fwrite`, `fclose`, `strcat` and `strlen` alongside the existing
allocation/control APIs. The ten existing exact import-set assertions include
these dependencies; they remain equalities. No check is deleted or relaxed.
Lifecycle-only emulation explicitly binds the seven newly linked imports to
unreached traps, not successful I/O models. All400 lifecycle invocations pass;
seven forced-import negative controls each fail at the intended assertion.
The full attempt `673c32fc5a594e7d8a3f6cad3e22ed88` exposed the missing lifecycle
binding after77 passing contracts. Its failure and reports remain immutable;
no partial-suite certificate was promoted.
The raster-bridge whole-module linker also explicitly classifies these CRT
functions and their COFF import-pointer symbols as real imports. Its unchanged
map assertion exposed retained nonreturning stubs in full attempt
`af15b987a57641e588756d24ee1041cc` after87 passing contracts. With actual library
bindings, both bridges pass103 differential pairs/29 faults each and native real
hub/handler execution; every unavailable game boundary must still disappear.
The shared modeled harness exports the new root, adds nonreturning `_ultoa`/
`fwrite` interception boundaries, and checks its eight ordered direct calls plus
the indirect `_ultoa` slot. All existing helper-call expectations remain intact.
The font/parser and file-loader fixtures reuse the shared `fwrite` definition
instead of appending duplicate nonreturning definitions.
The actual script-player build also links the whole Lisa object. Its explicit
real-CRT import list now includes `_ultoa`; the shared native builder separates
declared CRT dllimports from authentic-target SDK imports. Unknown imports still
fail. The missing binding was reproduced as a build-only `KeyError: '_ultoa'`
before this correction, then the complete script-player build passed. No later
CRT allocation module or menu-resource implementation is pulled into this unit.
The shared build and complete memory/ordered-helper contract pass with these
additions. Real CRT lookup execution uses the separate native contract below.

The differential contract executes complete original/C roots. CRT conversion
and I/O have explicit models; full lookup bytes, ordered fopen/read/write/close
events, incoming argument slots, stack and nonvolatile registers are compared.
Coverage includes full/oversized cache trust, failed close, palette/output alias
on a cache hit, checksum-before-open read fault, missing/empty/truncated cache,
failed write-open and ignored short write. Generated roots execute every cell;
no producer loop or successful game dependency is replaced. Independent
identical-color and first-index tie oracles supplement paired outputs.

The native contract maps/relocates a disposable original copy, binds real
KERNEL32 APIs, runs original heap/OS/stream setup, and loads a relocated C89 DLL.
Five palettes each exercise real disk miss, complete hit, oversized hit and
truncated-cache rebuild. A separate exhaustive full-distance oracle compares
every lookup byte, alongside paired comparisons, unchanged palette bytes,
actual file lengths and every saved/read cache byte. Native execution on this
host is Linux/Wine evidence, not native Windows certification.

The restored isolated increment passes 46 complete original/C emulation pairs and 20
paired real-file Wine cases. This includes three complete generated-table
emulation pairs, one checksum read fault, and five complete native exhaustive
palette oracles, each used for both missing and truncated-cache pairs. These
counts describe bounded checks, not unique gameplay scenarios. Fresh focused
results are recorded by `uv run python tools/verify_lisa_texture_lookup.py --record`.
The resumed log is `build/workflow/lookup-isolated-focused-b66ca48.log`;
native output and manifest are under
`build/runtime/lisa_texture_lookup_native/`.

Full127-contract execution, fidelity audit, exports/check and staged gates
are required before committing or counting this increment as completed.
The prior host blockers were resolved by commit `b66ca48`, whose full126-contract
renewal is preserved. This restored contract includes the current shared context
header and generated-fixture dependencies; later CRT/menu/settings sources stay
in stash `eb2f8dd565d82eaa3fae75dc14067646aece0467`. Its older database is not
substituted for the renewed store. The prior diagnostic and immutable failed runs
remain historical evidence, not a replacement for this increment's full renewal.
No raw/instruction/linked equality, original compiler/Win95 compatibility,
arbitrary private-stack/string/global alias or concurrency proof, whole-game
startup/menu/input/presentation/audio/music/race acceptance is claimed.

Next: finish/record this contract, renew the complete gate, then recover menu
resource initializer RVA `0xCA60` and frontend parents `0x2C00`/`0x172B0`.
