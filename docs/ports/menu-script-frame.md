# Menu script-frame cycle and raster context

`Menu_RenderScriptPlayerFrame` (RVA `0xC740`) advances the menu animation and
publishes its raster context. Its complete C definition stays in
[menu.c](../../decomp/src/menu.c), with the existing void cdecl declaration and
shared data. The [review record](../../tracking/behavior/0xc740.json) binds the
[executable contract](../../tests/menu_script_frame/run.py) and retained proof.
Use `python tools/port_status.py` for live qualified progress.

The function calls `Menu_UpdateAudio` before reading the sequence index, table
root and frame offset. A sequence record occupies twelve bytes; only its first
frame and frame-count words at offsets 0 and 4 are interpreted. The third word
is retained without an invented meaning. The frame to build is the record's
first frame plus the **old** offset, with 32-bit wrapping arithmetic.

It increments and publishes the offset, then compares the freshly read record
count with that new value. Only equality advances the sequence: reset offset
to zero, publish the incremented sequence index, divide the live table byte size
by twelve with signed truncation, then reset the index only if it equals that
quotient. Overshoots, negative values, wrapping indices and malformed extents
are not repaired or reduced modulo a count. The old captured frame is still
passed to `Menu_BuildScriptFrameCommands` when the counters advance.

After building commands, it reads the lookup root before publishing the returned
list and lookup pointer. It then reads the framebuffer root, publishes both
context buffer pointers, clears left/top, reads the resolution selector, writes
raster right bound `0x13F00`, reads width before height, publishes wrapping
`width-1` and `height-1`, and calls `Menu_ExecuteRasterCommands`. The real raster
child subsequently derives its own clip state from that context; `0x13F00` is
the publication before the call, not a guaranteed final right bound. Resolution
slots retain their eight-byte stride and original data, including unusual
selectors' reads beyond the nominal resolution array.

The original frame caller at `0x40A474` overwrites EAX immediately after the
call and copies 16,000 DWORDs from the script buffer to the menu framebuffer.
This routine has no return-value contract. Its counter and context publications
and child-call order remain observable. Volatile local captures keep the pinned
VC4.2 optimizer from moving the shared reads across those publications. Earlier
C trials matched final states while reading the offset before the sequence/root,
the lookup after the list store, and height before width; those trials were
rejected and retained.

The [oracle](../../tests/menu_script_frame/oracle.py) executes complete original
and complete-owner C bodies on identical inputs for 293 cases: 288 returns and
five first faults. It compares all mapped original-image data and supplied RAM,
ordered shared accesses/calls, argument words at controlled child boundaries,
return stack, nonvolatile registers, DF and defined floating state. Cases include
counter boundaries, signed table sizes, equality-only wrap, row/global aliases,
callback state changes and protected/invalid roots. Changing the offset step
from one to two changes 288 final states, including two fault prefixes.

The [native fixture](../../tests/menu_script_frame/caller.c) supplies 427 state
records across three masked precisions, four rounding modes and empty/two-value
live x87 stacks: 10,248 original/C comparisons. It executes an actual CALL in
`Menu_DrawPageFrame` using a guarded no-argument return frame. The complete caller,
readonly numeric contribution and all real provider bodies are authenticated.
Provider authentication handles the audio helper's actual E9 tail transfer;
the scoped function and caller still require direct E8 calls. Only the private
reference CALL displacement and temporary continuation RET are patched. The
mutation fails at candidate case zero after every original reference case.

Native audio is disabled, the real script builder reads FF-only command streams
with one coordinate pair, and the real raster wrapper/dispatcher consumes an
empty list. The comparison includes all supplied tables/buffers/roots, counters,
context, all 21 dispatcher state DWORDs, stack guards and full defined FP state.
It does not establish audio mixing, populated command rendering, complete
script-asset playback, the full frame entry/routing or later continuation.
Malformed future sequence states are compared without invoking another frame.
The builder and full frame retain their separate open dispositions.

Private stack/code aliases, arbitrary concurrent mutation, MMIO, unmasked trap
recovery and exception register/frame context are excluded. An independent
100,000-instruction cap rejects unrecognized exhaustion. There is no pixel,
audio, timing, multiplayer or arbitrary termination verdict. The paired game
control for `06f41c2`, recorded separately in [game smoke evidence](../game_smoke.md),
predates this script-frame C body. Broader input and startup presentation timing
needs controlled frame traces; transient captures and held-key menu transitions
do not establish fidelity.
