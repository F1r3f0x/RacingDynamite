# Windows triangle draw lists

## Dispatch and traversal

[Graphics dispatch](../../decomp/src/graphics_dispatch.c) installs [Gfx_SpriteDrawListNative](../../tracking/behavior/0x57250.json) in the draw-list slot. Each group starts with a nonzero header passed to the single-return callback. The following words point to batches. Zero ends a group, and a zero in place of the next header ends the list.

The walker publishes each batch address before testing its first word. An empty batch therefore changes the active pointer, even when no triangle is submitted. A list with no batches leaves the pointer alone. After each submission the walker reloads the stride in words and the active pointer. It advances by four times the stride in 32-bit address arithmetic. The initial stride of four skips a 16-byte request. The final active pointer stays on the terminating record. A normal return gives one.

The [comparison](../../tests/draw_list/contract.py) calls through the original dispatch slot. Controlled changes at the callback and submission boundaries check live reads, wrapped strides and cursor changes. The [native test](../../tests/draw_list/run_walk.py) checks the linked installation store, indirect call, walker body and direct submission call. Changing the return to zero fails the native test.

## Triangle submission

[Gfx_SubmitDrawListTriangleRequest](../../tracking/behavior/0x572c0.json) writes into a 14-word packet. The following indices count from zero.

| Packet words | Source |
| --- | --- |
| 0 | Header initialized to 18 and left untouched |
| 1 through 6 | X and Y from each of the first three request pointers |
| 7 through 12 | Three UV pairs from words 2 through 7 behind the fourth pointer |
| 13 | Texture address from word 0 behind the fourth pointer |

The first two vertices use the same request base. The game reloads the base before the third vertex and again before the attributes. It rereads the pointer within that base for each word. In an overlap test the first UV store changes the pointer used for every remaining UV and the texture address. The [submission cases](../../tests/draw_list/run_submit.py) check ordered accesses, partial writes on faults, packet contents at raster entry and caller state. See the [original address and ABI analysis](../ghidra/windows_renderer_draw_list_native_matching.md).

The [native driver](../../tests/draw_list/caller.c) runs the installed dispatch path through the real workspace rasterizer. All vertices lie above the clip boundary. The test checks the packet, the rasterizer's vertex and texture state, and the final cursor. Taking the texture from attribute word 1 fails the test.

The emulated comparisons isolate submission or rasterization at a call boundary. The native fixture covers an offscreen triangle. These checks exclude pixel coverage, arbitrary corrupt or nonterminating lists, private stack aliases, volatile registers at a fault and exception recovery.
