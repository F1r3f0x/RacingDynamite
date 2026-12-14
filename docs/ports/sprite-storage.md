# Sprite image storage on Windows

The [graphics resource owner](../../decomp/src/graphics_resources.c) stores registered images in a pointer table. For sprites with width and height in the range 1 through 256 it can pack the pixels into 256 × 256 byte pages. The [temporary descriptor creation path](sprite-creation.md) makes a separate copy.

## Registering and removing an image

[Gfx_SpriteImageOpNative](../../tracking/behavior/0x61360.json) uses a nonzero explicit ID only if it is positive and below capacity. For a new image with ID zero it grows the table as needed, reads the cursor again and takes that slot, even if occupied. It scans later slots for a gap, keeping the array base and checking the live capacity. The automatic path does not validate the selected ID again. In a controlled case a cursor of −1 indexes the word immediately before the array.

An empty slot receives a 64-byte allocation through the saved slot address. The function reloads the table to find the copy destination. Replacing an image frees the old name and reloads the record before releasing packed storage. The descriptor copy proceeds forward in 16 words, including when the source overlaps the destination. The game duplicates the resulting name and assigns pixel storage.

A null descriptor removes an image. In range, even an empty slot can lower the cursor. The game calls the free wrapper on the current record and reloads the table before clearing the slot. The [image comparisons](../../tests/sprite_image/contract.py) change the table during allocation and cleanup to distinguish those reads. The [native handle test](../../tests/sprite_image/caller.c) checks growth, two rows of pixels, replacement, origin coordinates, deletion and return to the free list.

## Packing pixels

1. [Bucket creation](../../tracking/behavior/0x616c0.json) searches the pages for a vertical gap. The new strip starts at the beginning or at the previous strip's end. Each row advances the address by 256 bytes. The bucket goes at the front of the list indexed by strip height.
2. [Assignment](../../tracking/behavior/0x61530.json) searches the strips of that height for a horizontal gap. After adding a strip it retries with live dimensions. It can leave the new strip allocated if the height has become zero. Before changing the address and stride to point into the page, the game saves all 64 descriptor bytes. The blitter reads the old address and stride from that copy.
3. [Release](../../tracking/behavior/0x618b0.json) identifies the page by clearing the low 16 address bits, the strip by clearing the low eight, and the leaf by the full pixel address. Removing the only sprite from the only strip frees the aligned pixel allocation, page, bucket, strip and leaf, in that order. Removing a sprite with neighbors frees only its leaf. Missing pages can be skipped. A missing **first** strip, leaf or bucket can fault before the game checks for the end of its list.

The [packing cases](../../tests/sprite_packing/contract.py) distinguish two reads that affect placement. In `live-start`, changing the new strip's start to one when the page address is read places the strip 256 bytes into the page. In `gap-width`, the game has already read a width of three when the child list is read. Changing the width to four at that point still selects the three-byte gap at the start and records an end of four. These probes establish read order under controlled changes. They do not show normal assets causing an overlap.

## Evidence and limits

The comparisons run the authenticated Windows code and the compiled C bodies on the same inputs with deterministic CRT allocation. They check caller stack cleanup, preserved registers, return values consumed by callers, selected partial faults, memory, and ordered accesses and calls. The [native packing test](../../tests/sprite_packing/caller.c) registers two 3 × 2 images through the game's image operation, removes one, reuses its gap and checks final page and bucket cleanup. Separate controls change the cursor, strip extent, destination stride and bucket index.

The tests assume the Windows x86 calling convention with a clear direction flag. They exclude arbitrary concurrent changes, malformed cyclic lists, exception resumption, incidental registers discarded by callers, and real heap behavior after corruption. They do not establish full rendering fidelity. The earlier [image operation](../ghidra/windows_gfx_image_operation_matching.md), [strip allocation](../ghidra/windows_gfx_packing_bucket_matching.md), [assignment](../ghidra/windows_gfx_packing_assignment_matching.md) and [release](../ghidra/windows_gfx_packing_release_matching.md) notes describe the original instructions and historical compiler experiments.
