# Windows color table builders and palette stepping

All five functions use x86 cdecl. The authenticated Windows image has these
entry points. A scan of its executable code found no direct calls to them.
The Windows native probes call the complete production color owner with
its real helpers and check the resulting buffers.

| Function | Reviewed behavior and evidence |
| --- | --- |
| `Color_BuildBlendTable` | Classifies the input palette, initializes the square table and writes all 65,536 byte indices. With the slow palette index held fixed it walks the output in steps of 256 bytes. It caches the palette, reads the destination again for each outer pass and reads signed alpha for each cell. It passes the cached palette in both pointer slots of the nearest-color call. [Contract and retained proof](../../tracking/behavior/0x2450.json) |
| `Color_BuildShadingTableExact` | Initializes the square table before reading the second count as a signed low 16-bit value. Each outer pass uses a new first count and reloads the first palette and destination if that count is positive. A cell averages its pair, reloads the search palette and seventh caller word, then writes the nearest index. The signed low-word count is also the destination stride. [Contract and retained proof](../../tracking/behavior/0x2320.json) |
| `Color_BuildShadingTableBanded` | Classifies the initial search palette before square initialization and the count check. It follows the same write order as the exact builder and forwards the two live search slots to banded lookup. [Contract and retained proof](../../tracking/behavior/0x23b0.json) |
| `Color_ComputeScanlineSteps` | Reads the second argument into a byte-stride accumulator that has no effect on the return. The return calculation uses 240 scanlines, 1,280-byte steps and a 65,536-byte window with signed x86 arithmetic. The first division traps even when the numerator is zero. A divisor of −65,536 can produce a repeating state without returning. [Contract and retained proof](../../tracking/behavior/0x22b0.json) |
| `Color_StepPalette` | Walks 768 bytes forward, reading current before target and writing each byte before advancing. The target pointer and signed step remain live. Positive steps stop at the target. Negative steps take the original wrapped byte arithmetic, even for a zero difference. Overlap can change later input bytes. [Contract and retained proof](../../tracking/behavior/0x46480.json) |

The differential fixture runs original and candidate code with the same
controlled helper responses, compares argument values and call and store
order, and checks the resulting memory, tested fault prefixes and cdecl
return state. The scanline test detects repeated machine state within each
execution and compares the recurring caller-memory access sequence. The
native fixture exercises complete tables, the divide exception and a full
palette step using the real linked helpers. Shading tests supply all seven
cdecl slots. Arbitrarily corrupted private frames, fault recovery and
onscreen palette behavior are outside this evidence.

[Original-body comparisons](../../tests/color_builders/contract.py) ·
[Native Windows fixture](../../tests/color_builders/caller.c)
