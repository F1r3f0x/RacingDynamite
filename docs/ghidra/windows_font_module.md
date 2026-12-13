# Windows font module integration

The authoritative image is `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with preferred image base VA `0x00400000`. The seven previously reconstructed
font routines now reside together in `decomp/src/font.c`, which owns the single
font registry and lifecycle/error state. The Windows source filename remains
unknown. The existing individual evidence documents retain their original
extent, ABI and instruction analysis.

| Routine | RVA | Preferred VA |
| --- | --- | --- |
| Font_InitSystem | `0x56180` | `0x00456180` |
| Font_Shutdown | `0x56210` | `0x00456210` |
| Font_Parse | `0x56270` | `0x00456270` |
| Font_Load | `0x56420` | `0x00456420` |
| Font_Unload | `0x56470` | `0x00456470` |
| Font_GetTextWidth | `0x564D0` | `0x004564D0` |
| Font_DrawText | `0x56660` | `0x00456660` |

The local Ghidra call graph for VA `0x00456420` identifies eight direct calls
from the system-font initializer at RVA `0x18130`, as well as calls from the
HUD loader; its direct callees are file loading, the font parser and memory
release. This is a startup dependency, not merely a font-count increment.
The font module calls the existing typed graphics dispatch at RVAs `0x56D40`
and `0x56D20` directly. No duplicate font state or success-returning graphics
implementation is introduced. `Font_Load` uses a volatile local function
pointer to retain forwarding of both original parser arguments when the full
module is optimized: the first direct-module diagnostic showed the provisional
compiler otherwise discarding the parser's unused second argument. This is a C
binding to preserve the observed call argument; incidental stack and indirect
call shape are not instruction-equivalence claims.

The cleanup, parser, loader, width and draw verifiers compile the complete font
module for their ordinary checks. They retain explicit modeled boundaries. The
system-resource chain also retains its prior extracted, padded font fixture to
exercise original adjacent-slot accesses; this fixture is additional coverage,
not the production owner. Managed exploratory diagnostics passed the existing
width and draw cases and the cleanup, parser, loader and system-resource
contracts. These diagnostics are not authoritative completion records. Normal
workflow verification, audit, export, export check and staged gate are required
for certification. No whole-game startup, native menu, renderer, audio or race
acceptance follows from this migration.
