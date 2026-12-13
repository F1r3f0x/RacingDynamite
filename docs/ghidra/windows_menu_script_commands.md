# Windows serialized menu frame commands

Authentic standard `IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
RVA `0x10440`, VA `0x00410440`, reconstructed as
`Menu_BuildScriptFrameCommands` in the existing menu module. Ghidra MCP is
reachable; the authentic active program is the user-provided operating
assumption. Local PE bytes, relocations, FPO, complete control flow and callers
are independently checked. No DOS binary supplies this provenance.

## Extent and ABI

FPO authenticates1241 bytes, SHA256
`c692d7916a5e2ce0fe7effbd3f5789aad422e441904264194e2ba3fbf70c1c10`.
This is1193 executable bytes /337 reachable instructions, followed by3 padding
bytes and45 compiler switch-data bytes. Executable SHA256:
`16d1f35d5b2de3a806964bed151fa772aca67b11037ffab4ebab44313c3bec36`.
The code ends exclusively at VA4108E9; normal/error returns are4108E1/4108E8.
The eight relocated DWORD targets at4108EC select six emitters, one skip and
error. Thirteen selector bytes at41090C map tags7..19 to those targets.
A table-aware traversal reaches every executable instruction. Linear decoding
through the compiler tables does not establish additional instructions.

cdecl: one signed32-bit frame index on the stack; EAX returns the command-list
pointer word orNULL. The four nonvolatile registers and caller-owned argument
are preserved on normal return. There are no child calls. One verified caller
at VA40C79F inside `Menu_RenderScriptPlayerFrame` (RVA C740) stores this result
in the existing render context. The former unavailable producer boundary is
removed; the caller now names the actual reconstructed routine.

## Structures and state ownership

Existing constructor/parser evidence at RVAs FFE0,10170,10230,10330 establishes
all reused storage. `decomp/modules.json` assigns it to menu; no duplicate state
or invented allocation is added. Pack4 views have compile-time size/offset checks:

| View | Bytes | Fields |
| --- | ---: | --- |
| MenuScriptFrame |12| commands pointer, SHORT coordinates pointer, pair count |
| MenuScriptPoint |8| two DWORD fixed-point coordinates |
| MenuScriptTextureRecord |28| three8-byte UV records, texture pointer |
| MenuScriptQuadPacket |36|20-byte command then embedded16-byte matrix |

The existing pointer cells at VA4C4C50/58/5C/60/64/AC provide frame table, quad
sources, command list, widened points, texture records and packet arena.
Sixteen lookup pointers reuse the inline64-byte `g_menuModelSprites` backing
at4C4C68. Existing Lisa packet types establish consumed layouts.

The frame address is base plus index*12 modulo32 bits. Twice the pair count
wraps to32 bits; a nonpositive signed result copies nothing. Otherwise each
signedSHORT becomes a DWORD shifted left4, retaining signed wrap. The initial
point-buffer pointer is cached for this prefix, as in the original.

## Command format and observable effects

| Tag | Bytes per source record | Bytes per packet | Behavior |
| --- | ---: | ---: | --- |
|7|8|36|signed quad-source and point indices, unsigned scales shifted8, embedded diagonal matrix|
|11|5|36|two signed point indices, flat color, zero shade|
|13|7|0|skip records without reading their payload|
|15|7|48|three signed point indices, flat color, zero shade|
|17|8|36|three signed point indices, signed28-byte texture-record index|
|18|9|40|tag17 plus unchecked byte lookup index|
|19|8|36|three signed point indices, color and unchecked lookup index|

A command group starts with opcode/count bytes. FF ends before any count read.
For every other tag the original rereads opcode then reads count, including
invalid tags. Zero counts emit nothing for supported tags; invalid tags return
NULL even with count0. All248 non-FF unsupported byte tags are rejected.

Before each record is read, the output list receives its packet pointer and the
packet receives its opcode. Failures preserve these partial publications.
Success appendsNULL and reloads the global command-list base for return; error
does not appendNULL. Source/point/resource indices are unchecked. The original
reloads the point-buffer pointer separately for X and Y and texture-record base
for UV and texture reads. Opaque words inside flat vertices remain untouched.
No bounds clamp, validation guard or original bug repair is introduced.

## Reproducible component validation

`uv run tools/verify_menu_script_commands.py --record` directly compiles whole
production menu/race/Lisa modules and checks authentic fingerprints, tables,
control flow and relocation entries. Paired emulation covers669 roots,25 access
faults,62,714 ordered arena/publication/child-entry events, and632 successful
nonalias packet-format oracle comparisons. All256 tags at counts0/1, supported
counts2/5/255, signed index extremes, wrapped frame/count arithmetic, overlaps,
protected-memory prefixes and sentinel/skip read boundaries are included. All16
lookup indices, quad scale extremes and valid groups followed by invalid tags
are exercised before recording.

The native probe executes both relocated original code and the relocated rebuilt
DLL in owned Win32 threads with register/stack checks and hardware entry counters.
It compares the complete1MiB arena, all selected shared-state bytes and actual
fault identity. Nine fixtures also consume the produced list through the real
Menu bridge, Lisa command hub and drawing handlers; the invalid producer result
is passed through and retains the real consumer fault. These consumer calls are
explicit host orchestration after production, rather than execution of the whole
script-player/audio/timing function. Neither producer nor renderer is substituted.
Native counts/results are required to agree with the emulated contract before
recording any result. Generated cases, probe, DLL, linker map, discarded-boundary
manifest, tool commands and native report are preserved in the result archive.

## Fidelity and remaining work

ADAPTED under DEV-007: typed Win32 C89 packet/state views, modular address
arithmetic and a C switch express the original behavior. The existing renderer
also retains its independently documented private-ABI/continuation adaptations.
The provisional Clang/GCC i386/x87 and modern CRT binding is behavioral tooling;
original compiler/ABI code generation, raw/instruction/linked equality and
Windows95 compatibility remain unproven. Modern CRT private/SSE state is not
claimed equivalent. Unaligned reads are validated only for this Win32 x86 binding.

All16 inline lookup identities are tested; arbitrary adjacent-image/out-of-table
lookup identities, image-cell aliases, concurrent mutation and private exception
state remain unverified. No success guard conceals these limits. Constructor
buffer lifetime and actual file loading, full script-player audio/timing/frame
orchestration and native whole-game startup, menus, presentation, input, audio
and representative races remain open. Next integrate the actual script-player
frame and its resource/audio prerequisites. Component proof is not playable-game
acceptance, and the inventory is incomplete.
