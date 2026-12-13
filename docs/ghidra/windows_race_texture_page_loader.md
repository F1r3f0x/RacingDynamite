# Windows race texture-page loader

The current [logging-argument follow-up](windows_race_texture_log_arguments.md)
corrects the earlier missing-vararg claim using fresh original bytes. Current
source emits3919/3875 bytes and remains different. Earlier source settings,
figures and modeled-probe descriptions below are historical, not current proof.

Owner `race`, complete existing `decomp/src/race.c`, RVA19D10/3875 bytes.
Semantic identity: Texture_LoadAllPages; retain existing source symbol sub_00419D10.
Caller RVA18DD0/1156 bytes is inspected and unchanged. Target Windows EXE SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra evidence: `build/race-texture-page-loader-ghidra-next.json`.
Complete authenticated code/caller, individual cells/strings and xrefs:
`build/race-texture-page-loader-raw-next.json` (53 requests). The partial Ghidra
instruction display is supplemented by complete raw3875/1156-byte ranges. Original
instructions control where decompiler type/call simplifications lose information.

The complete body sizes eight files, closes them, allocates one pool block, then
reopens/reads/closes each file. Files in sizing order: track LEVELS path, CARS,
GENERAL LIGHT,SMOKE,DARKSMOK,BOOM,EXSMOKE,DIVSPR. Track size is rounded once;
every other file has separate length queries for its rounded allocation and its
read count. Do not fold those repeated calls: file size can change between them.
Each rounded size is wrap32(length+FFFF)&FFFF0000. Total+1FFFF is requested from
real Mem_Calloc using the already canonical g_variable55307C pool ID. That request
is added modulo32 to the already canonical accounting cell g_variable494980.
The raw base is published before the failure test. If Mem_FatalOutOfMemory returns,
the global base is reloaded. The aligned base is wrap32(base+FFFF)&FFFF0000;
offset cells are rebased, retaining the original ordered loads/publication.

Preserved original quirks:

- CARS sizing uses `%s\CARS.TEX` with directory `CARS\`, producing two adjacent
  separators. Its read path uses `%sCARS.TEX`, producing one.
- Track reads request the rounded allocation size, not its raw file length.
- All sixteen original open-failure calls pass the actual path and error
  format to Log_Printf, then call real exit(1). The selected source restores the
  path argument previously missing from its eight sizing failures.
- Read and close results are ignored, including short/error results. Negative
  lengths, totals, accounting and address arithmetic retain 32-bit wrap.
- No allocation bounds, null guard, asset substitution or fallback loader is added.

Ten new zero-initialized original DWORD cells, holding size or offset/address:

| Source | Original VA |
| --- | --- |
| `g_raceTrackTextureBytes54F974` | 0054F974 |
| `g_raceTrackTexture5530F0` | 005530F0 |
| `g_raceCarsTexture5530F4` | 005530F4 |
| `g_raceDivSpriteTexture5530F8` | 005530F8 |
| `g_raceLightTexture5530FC` | 005530FC |
| `g_raceSmokeTexture553100` | 00553100 |
| `g_raceDarkSmokeTexture553104` | 00553104 |
| `g_raceBoomTexture553108` | 00553108 |
| `g_raceExSmokeTexture55310C` | 0055310C |
| `g_raceTextureEnd553110` | 00553110 |

The existing32-byte g_variable552F40 track identifier is reused, not redeclared;
its missing552F40 correspondence is recovered from original pushed operands and
the already reconstructed canonical track-state producer. Both identifier arrays,
the pool ID and accounting retain existing storage. Shared pooled CARS/GENERAL/
error literals reuse their existing COMDAT names and correspondences; new immutable
literal names bind only complete matching NUL-terminated initializer bytes at
original immediate operands. No guessed addresses or production allocation extents.

Additional recovered immutable correspondences:

| Compiled pooled name | Original VA |
| --- | --- |
| `??_C@_04DKEI@BOOM?$AA@` | 00497260 |
| `??_C@_04NAJ@?4TEX?$AA@` | 00498BC0 |
| `??_C@_05FBHK@LIGHT?$AA@` | 00497230 |
| `??_C@_05PBK@SMOKE?$AA@` | 00497240 |
| `??_C@_06IDPD@DIVSPR?$AA@` | 00497280 |
| `??_C@_07KBLL@EXSMOKE?$AA@` | 00497270 |
| `??_C@_08EANM@DARKSMOK?$AA@` | 00497250 |
| `??_C@_0BA@PBMN@LEVELS?2?$CFs?$CFs?4TEX?$AA@` | 00498BD4 |
| `??_C@_0L@FGNB@?$CFsCARS?4TEX?$AA@` | 00498BB4 |
| `??_C@_0M@HPBO@?$CFs?2CARS?4TEX?$AA@` | 00498BC8 |

An earlier source body emitted4205 bytes versus3875 original and remained different.
No comparison weakening, code-range splits, instruction copying, padding or
truncation is used. An earlier experiment disabled global optimization; that
historical workaround is not a current source setting or historical flag claim. All complete prior race bodies/references/data and
all97 unrelated units must remain unchanged. No headers or layout assertions change.

The historical `race-texture-page-loader-paired.json` was reported with the old
focused object; its actual receipt/model is unverified at the documented paths.
291 paired cases:73 normal returns,218 open-failure exits,26 allocation failures
and19 returning-fatal-handler base replacements. All291 service-call traces and
ordered loader-global reads/writes agree with an independent filename/offset/
accounting oracle. Every16 open-failure site is covered. Cases include distinct
first/second file lengths, zero/page-boundary/negative/overflow sizes, raw-base
alignment/wrap, accounting mutation inside allocation, returning fatal handlers,
ignored short/error reads and close failures. Saved registers and stack are checked
on normal returns; explicit exit models terminate rather than fabricate returns.

Nine explicit boundary models are used for sprintf,_open,_filelength,_close,_read,
Mem_Calloc,Mem_FatalOutOfMemory,Log_Printf,exit. The complete production loader runs;
the source never falls back to original instructions. Read models compare full
arguments/returns but do not fill buffers. These tests establish bounded loader
control/state behavior; they do not validate actual filesystem contents, native
allocation/failure dialogs, actual formatter arguments/consequences or native game
execution. Real source-built callees remain linked dependencies, never production
stubs or replacements. Native loader acceptance is unfinished.

Full workflow completion,163 tests, fidelity/DB/export audits, fresh production
link diagnostic and actual-index rebuild gate are required. SQLite and both
dashboards must record the real differing result and preserve every match.
Complete linking, original layout, two clean identical builds and exact executable
equality remain unfinished. Existing region blockers are not bypassed.

### Writable texture records and shared directory

At VA 0x419E27 the first general-file path is copied to ESP+0x10.
The name at 0x497230 is copied to ESP+0x60 at 0x419E4D and then
appended to the path. Both passes use all six writable 16-byte name
records at 0x497230 through 0x497280. The directory at 0x497290
feeds twelve copies in the texture loader and five in the sound loader.
The distance to the next initialized field establishes its physical span.
AI model codes at 0x497200, fallback slots at 0x4972B0 and thirty
ground-grip doubles at 0x4972D0 adjoin the game tables.

With ordinary global optimization enabled, keeping the pool, allocated
base and aligned address in volatile locals reproduces the order of the
forty original loader-state reads and writes. The complete body is 3879
bytes, four longer than the original. The previous 4205-byte producer
used a function-wide optimization workaround. Neither extent agrees with
the original instructions. The link checks 13540 bytes of initialized
data from 0x4949F0 through 0x497ED3. Its two HIGHLOW slots point to
the menu-owned CARS\\TEST.AIS field and ign_win.btz filename.
