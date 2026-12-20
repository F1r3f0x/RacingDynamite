# Shared settings and weather viewport count

The settings loader at RVA `0x19260` and the weather paths use one original
four-byte cell at VA `0x54F98C`. The source settings writer named it
`g_raceViewportCount`; the existing weather view names it `g_WeatherViewportCount`.
A separate initialized C definition for the settings name previously gave the
writer its own storage. This batch turns that definition into a typed external
view of the already reconstructed zero-fill cell. It adds one evidenced alias,
with no additional runtime allocation or change to the region's extent.

The affected production owner is `decomp/src/race.c`. The existing
`decomp/src/weather_init.c` reader and the screen, lightning and weather readers
remain unchanged. This restores the original shared state between consumers.
It does not establish a complete instruction match for any of these functions.

## Original access evidence

The authenticated Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The project-local Ghidra MCP called `get_program_info` first in the separate
analysis project, inspected xrefs to `0x54F98C`, and read all five complete
consumers plus the settings loader's complete `Game_InitResources` caller.
All 7506 requested bytes agree with the authenticated PE. The session was
read-only and discarded. Receipts are retained in
`build/weather-count-extern-trial/ghidra-evidence.json` and `evidence.json`.

A whole-image HIGHLOW census finds exactly nineteen operands into the four-byte
cell, all at its start. Complete instruction decoding classifies them as follows:

| Original consumer RVA | Complete bytes | Reads | Writes |
|---|---:|---:|---:|
| `0x19260` settings loader | 1080 | 0 | 1 |
| `0x1CEA0` weather initializer | 740 | 8 | 0 |
| `0x30300` lightning update | 1192 | 1 | 0 |
| `0x34840` weather update | 2818 | 6 | 0 |
| `0x3DEA0` screen configuration | 1021 | 3 | 0 |

Every reference is a DWORD memory access. The sole native writer is
`mov dword ptr [0x54F98C], eax` at `0x41967B`, with a HIGHLOW operand at
`0x41967C`. It stores the raw split-screen integer plus one. The original and
source use integer wrapping here; this batch adds no Boolean conversion,
clamp, camera limit or initialization policy.

The existing weather initializer uses this cell for viewport loops and the
`count * 288` allocation. The other consumers use it for single-viewport
palette work, per-viewport weather updates and screen-mode handling. The
shared field's four-byte identity does not infer a buffer capacity or validate
all count values. Existing behavior, including out-of-range handling, remains.

## Source, storage and compiler evidence

The old race object defined `_g_raceViewportCount` as public initialized storage
at offset 468 in its ordinary data contribution, with a four-byte zero value.
The accepted complete-owner trial instead has one undefined external data
symbol with value zero. Its name remains in the real settings store.
The ordinary C declaration keeps the same volatile signed 32-bit type.

`decomp/zero_fill.json` now places this label at the same section-relative
offset as the existing `_g_WeatherViewportCount` label. Their original VA,
virtual-zero backing, producer extent and actual linked address must agree.
The recipe regenerates numeric zeros and non-code labels; it copies no original
instructions or data payload. The existing completion and staged checks require
fresh complete owners and reject duplicate source definitions. The linked
zero-fill check verifies both map labels against the same backing offset.

All 105 complete race instruction bodies and relocation lists are byte-for-byte
unchanged in the accepted pinned VC++ 4.2 trial. Private numeric identities,
including `$T30234`, remain unchanged. The receipt is
`build/weather-count-extern-trial/result.json`. Removing the C identifier and
renaming the writer directly to the weather name was rejected: it renumbered
private constants and changed established math schedules. Its diagnostic object
is retained separately in `build/weather-count-alias-trial`; it is not installed.

The restored alias is required even though the settings body remains 1055 bytes
against 1080 original bytes. The 1030 established relocation-aware matches,
full original code ranges, numeric/layout assertions and strict comparisons
remain mandatory. Original absolute executable layout, complete settings/weather
instruction schedules and full game acceptance remain unfinished.
