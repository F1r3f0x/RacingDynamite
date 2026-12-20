# Windows HUD font and overlay loading

The target is authenticated IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/race-texture-font-next-ghidra.json` retains fresh program identity,
metadata, instructions, decompilation and callers. Complete original ranges:

| Routine | RVA | Bytes | SHA256 |
| --- | --- | ---: | --- |
| Race_LoadHudFonts, HUD font loading | 1AC40 | 802 | a59011dd676d333f6ce11e167ee404d11b14ab782c70157220ca29b6152ffa2a |
| Race_LoadHudOverlays, overlay loading | 1AF70 | 997 | c98323c2e598a8e7752b552f15f39d5148e2ccf8af9ea993801f318d311e75d6 |

Calls at41923A/41923F occur consecutively in the existing track-asset loader.
The new direct `race_hud_load` owner contains both complete functions; original
filename unknown. Existing race state retains all live pointer/handle ownership.
Ghidra excludes ten/ eight three-byte ADD ESP,4 sequences after normal exit calls
from its bodies; all30/24 bytes remain in the authenticated complete comparisons.
No discontiguous mapping, skipped cleanup range, padding or copied code is used.

## Original behavior

The font routine formats a52-byte local path, opens the main glyph data in binary
mode8000, obtains its raw32-bit length, allocates from live pool55307C, publishes
pointer525E58 and adds the requested size to accounting494980 even on NULL.
A NULL allocation calls Mem_FatalOutOfMemory; if it unexpectedly returns, the
published pointer is reloaded. The pointer is republished before read. Read and
close results are ignored. Nine Font_Load calls then load the small/normal/large
yellow, position and speed lettering, each with an actual **second zero argument**.
Results publish into the existing49-word race handle array at5285E0, at indices
17/23/26/18/24/27/19/25/28. Only result-1 logs the exact font error and calls exit-1;
other negative values are not newly rejected. Open errors include the formatted
filename in the existing `%s` diagnostic and call normal exit1.

The original directory is `FONTS\` and each original format begins `%s\`.
Consequently the formatted paths contain a doubled backslash. This behavior is
preserved, including case; the older excluded legacy source is not Windows
instruction evidence and is not copied as a production implementation.

The overlay routine opens eight exact filenames in order: `s_pangfx.pic`,
`n_pangfx.pic`, `h_pan1.pic`, `h_pan2.pic`, `s_signs.pic`, `n_signs.pic`,
`h_signs.pic`, `pokal.pic`. Each has its own original error message. All use the
same allocation/publication/accounting/fatal/read/close behavior. No array-size,
file-length, short-read, close-result or extra NULL guard is introduced.

## Canonical backing and correspondences

The complete units add no public global or COMMON storage. Twelve existing
canonical views supply the pool, accounting, glyph pointer,49-word handle array
and eight overlay pointers. Those remain race-owned. There are29 compiled string
literals totaling618 initialized bytes, each checked in full including NUL against
its authenticated original operand target. They include the original directory,
formats, file names and diagnostics, not embedded asset payloads.

`build/race-hud-load-bindings-next.json` records41 total symbol views/literals;
37 are newly evidenced matching correspondences and four were already established.
Actual COFF symbol sections/extents, original absolute operands and literal content
bind the names; neither temporary-name arithmetic nor guessed addresses are used.
All existing complete-unit runtime material must remain unchanged. The sole edit
in race.c clarifies a stale unresolved-child comment without changing its code.

## Complete comparison and processor experiments

The default complete source bodies are801 and989 bytes. They remain **different**
from802 and997 original bytes; the original NOPs are not manufactured or ignored.
`build/race-hud-load-processors/a5a4e535f1694b458c272deaaecc892a/result.json`
retains complete-unit pinned /G3,/G4,/G5,/GB experiments with source/input/command
and object hashes. G3/G4/GB produce801/989 bytes; G5 produces810/1061. No profile
yields a complete match and none is adopted. Compiler identity/profile remains
unqualified; default production flags and all earlier matching claims stay intact.

## Component evidence and limitations

`build/race-hud-load-component/692c9b8e4b81422fae8675ead9422890/result.json` and
its probe execute complete original and source callers with actual canonical COFF
backing and literal sections. Across87 pairs/556 checks there are358 allocation
calls and27 terminal paths. All bound state, full fixture payloads, ordered caller
writes/publications, service call arguments/order, exact paths and normal stack/
nonvolatile/control-word ABI agree. Independent checks validate accounting with
DWORD wrap and allocator-side mutations, path order, doubled separators, read/close
counts and two-argument Font_Load calls. Tests include zero lengths, short/failed
reads, failed closes, every open/allocation/font failure position and accepted
non--1 negative font results.

All external boundaries are explicitly modeled: sprintf, low-level open/length/
read/close, Mem_Alloc, Mem_FatalOutOfMemory, Font_Load, Log_Printf and normal exit.
Some cases model hypothetical returning fatal/exit functions to check original
fallthrough and reloading; they do not claim native return behavior. Production
calls the existing real definitions; no test service is linked into production.
This is not actual font parsing, graphics creation, heap/file IO, native game,
arbitrary alias/concurrent state, complete linker/data layout or executable equality.

## Rejected independent work

`build/crt-ftol-frame-next-ghidra.json` authenticates the39-byte conversion helper.
The existing41-byte C/local plus hardware-assembly implementation remains unchanged.
`build/ftol-frame-profiles/c0428ba593a243f69225913bd6df47f1/result.json` retains
four CPU-profile trials, all41 bytes. Size pragma build0544345a405c459cbff43ceb9affb975
also stays41 bytes. `build/ftol-frame-form-trials-next.json` records explicit-frame
forms: VC42 omits LEAVE in the tested naked form, and another form omits the required
frame. These invalid-return candidates are rejected before execution. No emitted
opcode-byte workaround, assembler override, new exception or matching claim is kept.

`build/font-slope-next-ghidra.json` and
`build/font-slope-c-order-trials-next.json` retain the one-byte font-unload addressing
and triangle-slope comparison investigations. Commuted subscript/pointer and equality
forms do not recover full matches. Both source files are restored exactly; those
functions remain different. Concrete failed experiments are retained for subsequent
work rather than weakening comparisons or treating them as completion.

The later native schedule and mandatory frame/text/private-numeric checks supersede
the older differing-producer status above. See
[the native reconstruction evidence](windows_particle_ghost_hud_native.md).
Historical component receipts remain limited evidence, not current match claims.


## Native-width font-loader controls

The telemetry C recovery batch reauthenticates the802-byte font routine and its
caller. Twelve complete-owner controls vary uint32_t/long/unsigned-long size
locals, file-first/size-first declarations and default/G5 scheduling. All retain
the existing997-byte overlay match and complete non-code storage. The font body
remains801/default or810/G5, with the old file/size register swap and missing
native NOP; no padding or assembly is added. Production is unchanged. See the
[telemetry batch evidence](windows_race_telemetry.md) and retained
`build/hud-font-types-c-controls/report.json` for honest unfinished results.

## Current frontend and runtime-declaration control

Eight complete-owner controls under build/hud-font-frontend-current-controls
retain font801/overlay997 bytes under C and correctly scoped C++. The qualified
C/C++ code, references, frames and storage are identical. G4 adds no font match;
G5 emits810. Raw C++ exposes an incorrect C++ exit identity through crt_exit.h;
the separately qualified [runtime declaration correction](windows_crt_exit_c_linkage.md)
fixes known library linkage without changing game language/frontend or recovering
the font's remaining code difference. All existing references remain protected.
