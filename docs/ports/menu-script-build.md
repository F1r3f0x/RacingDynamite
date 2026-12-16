# Menu script command construction

`Menu_BuildScriptFrameCommands` (RVA `0x10440`) builds the menu animation's
raster command list. Its complete assembly-free C definition stays in
[menu.c](../../decomp/src/menu.c), with the existing signed frame-index cdecl
signature, globals and build inputs. The [review record](../../tracking/behavior/0x10440.json)
binds the [replay](../../tests/menu_script_build/run.py) and private proof.
Use `python tools/port_status.py` for qualified progress.

A frame occupies twelve bytes: command pointer, signed-16 coordinate pointer
and coordinate-pair count. Frame indexing and address arithmetic wrap at 32 bits.
The doubled pair count is tested as signed; a positive value copies that many
signed coordinates to DWORDs, shifted left four. Other values skip the copy.
The point output address is captured before the frame fields are read. This is
unchecked input handling, without invented frame, count or index bounds.

The stream ends at byte `FF`. Other records begin with an opcode and unsigned
byte repetition count. Each emitted command publishes its list pointer before
its opcode and fields. Packet formats retain the original values and gaps:

| Opcode | Input bytes per repetition | Output bytes | Fields |
| --- | ---: | ---: | --- |
| 7 | 8 | 36 | li03 record pointer, inline diagonal matrix, translated point |
| 11 | 5 | 36 | Two 12-byte endpoint views, byte color widened to DWORD, zero shading |
| 13 | 7 | 0 | Skip input records without emitting commands |
| 15 | 7 | 48 | Three 12-byte vertex views, widened color, zero shading |
| 17 | 8 | 36 | Three packed points, 28-byte li02 UV record and its texture page |
| 18 | 9 | 40 | Opcode 17 fields plus an inline sprite-table lookup pointer |
| 19 | 8 | 36 | Three packed points, widened color and sprite-table lookup pointer |

Point and li02/li03 indices are signed 16-bit values; sprite indices are unsigned
bytes. Quad scales are unsigned 16-bit values shifted left eight. Quad matrices
have zero off-diagonal words. The opaque words in line/flat-triangle vertex
views remain untouched. Zero repetition still consumes the opcode/count pair.
An unknown opcode returns zero after any preceding writes, without appending a
terminator. Normal completion appends a null list entry and rereads the live
list global for its return value. A supplied list/global alias verifies that
the return can consequently differ from the initially captured output address.

The li03 base is captured before reading the quad index. Each point base is
captured before reading its index for X, then reloaded after publishing X for Y.
The li02 base is read after its source index and reloaded after publishing the UV
pointer for the texture-page read. Volatile C captures preserve these phases.
The preceding unreviewed C trial matched ordinary final states but differed
under an identical supplied read-time pointer change; its first different quad
source-pointer store and the correction are [retained privately](../../build/menu-script-build-next/partial-first-difference-v1.json).
This intervention does not establish native concurrent or MMIO behavior.

The [oracle](../../tests/menu_script_build/oracle.py) compares original,
repeated-original and C return/fault prefixes, supplied memory and ordered
shared accesses. It covers every opcode, zero/multiple/255 counts, signed and
wrapping frame/point indices, scale extremes, inline lookup indices including
out-of-range reads, mixed streams, invalid/protected inputs, output aliases and
five controlled live-state changes. Page-crossing stores can produce several
Unicorn invalid-byte hooks for one instruction; those hooks and partial bytes
are compared without claiming Windows exception or recovery equivalence.
[Independent original controls](../../tests/menu_script_build/original_controls.py)
check conversion, packet/list publication, exact field values, strides, skip,
unknown-opcode and first-fault behavior. The function-scoped mutation shifts
coordinates by five instead of four.

The [native fixture](../../tests/menu_script_build/caller.c) runs the complete
current `Menu_RenderScriptPlayerFrame`, changing only its actual builder CALL
operand for the original reference and restoring it for C. Its 44 stream/count/
clipping profiles run across 24 masked precision, rounding and live-stack states:
1,056 original/repeated-original/C scenarios. Real raster initialization, audio
with playback disabled, the existing private-ABI raster bridge, dispatcher and
drawing children execute. Inputs, full lists/packets/points, framebuffer,
counters/context, dispatcher state, cdecl registers, stack guards and defined
FP state are compared. Interior lines must change pixels; fully clipped lines
can leave the framebuffer unchanged. The original reference includes all
1,241 bytes, including dispatch tables, with 52 independently recovered absolute
operands. Native provider bodies and the complete actual caller are authenticated.

This accepts the producer only. Native fixtures use bounded generated streams
and one selected sequence frame, rather than all authentic animation assets.
They share current raster dependencies and do not accept those unfinished
functions. Arbitrary stack/code aliases, concurrent mutation, unmasked traps,
exception recovery, subsequent malformed-list consumption, pixel/timing/audio
fidelity and complete game equivalence remain outside this contract. Separate
whole-game observations are in [game smoke coverage](../game_smoke.md).
