# Windows CDP intro animation

The Windows menu reads six CDP files into memory and opens the first on
the menu framebuffer. [Menu_Tick](../../decomp/src/menu.c) advances the
active clip. A zero decoder result moves to the next file or starts the
transition out of the sixth. Frame timing comes from menu timers. The
[verified paths](../../tests/menu_cdp/caller.c) include a single transition
between synthetic clips. The tests do not establish other uses of CDP.

## Header

[Menu_CdpOpenFile](../../tracking/behavior/0x12580.json) caches the file
pointer, clears the stream's open flag and fetches signature bytes 1, 2
and 3 before testing byte 0. It checks the version only if the signature
matches. A rejection returns zero and leaves the flag clear. A successful
open returns one. Multi-byte values are little-endian.

| File offset | Bytes | Meaning |
| --- | ---: | --- |
| `0x00` | 4 | `CDP` followed by a zero byte |
| `0x04` | 2 | Version 100 |
| `0x06` | 2 | Frame count |
| `0x08` | 2 | Loop flag, with 1 meaning repeat |
| `0x0A` | 2 | Width |
| `0x0C` | 2 | Height |
| `0x0E` | 2 | Unused by this parser |
| `0x10` | 768 | Palette |
| `0x310` | Variable | Frame stream |

The packed [runtime stream](../../decomp/include/menu.h) has a different
layout. The parser sets the palette pointer and both frame pointers
before copying the four header words in order. It sets the open flag
to one before clearing the current frame. A fault can leave a partially
updated stream. The caller supplies the pixel buffer. Neither routine
checks the buffer sizes against the dimensions.

## Frame commands

[Menu_CdpDecodeFrame](../../tracking/behavior/0x12610.json) returns −1
on a closed stream. For an open stream, [Cdp_DecompressRLE](../../tracking/behavior/0x99abc.json)
starts at the saved input cursor and the beginning of the pixel buffer.
Skips leave previous pixels in place.

| Byte | Effect with the original dispatch table |
| --- | --- |
| `00`–`F5` | Write this palette index. |
| `F6` | Write the next byte literally, including a command byte. |
| `F7`–`FA` | Skip 2, 3, 4 or 5 pixels respectively. |
| `FB` | Read one byte and skip that many pixels. |
| `FC` | Read one word and skip that many pixels. |
| `FD` | Read a byte count and a color together. Fill that many pixels. Zero fills 256. |
| `FE` | Read a word count followed by a color byte. Zero fills 65,536. |
| `FF` | End the frame. |

At frame end, the decoder reloads the saved stream pointer, writes
the new input cursor and increments the 16-bit frame index. Equality
with the frame count resets both cursor and index, including when the
clip will stop. The return is one for an intermediate frame or a loop
flag of exactly one, and zero otherwise.

## Palette fades

When the CDP timer is 42.5, the menu blends toward the clip palette
with a factor of 128. The [native test](../../tests/menu_cdp/palette.c)
observes all 768 bytes passed to the surface palette callback, then exits.
It uses a negative menu time delta to enter the render step directly.

[Color_BlendPalette](../../tracking/behavior/0x464f0.json) copies the
target forward for a signed factor of 256 or more. Otherwise each component
reads target then source, multiplies their difference by the factor,
and treats the low 32 bits as signed. It divides by 256 with truncation
toward zero, adds the result to a fresh source read and stores the low
byte. The [comparison](../../tests/menu_cdp/blend.py) checks negative
factors, overflow, aliasing, a changing source and selected fault prefixes.
It does not check display hardware or every menu timer transition.

## Evidence and limits

The [original decoder](../ghidra/windows_menu_cdp_decoder_matching.md)
takes its stream in EAX. Its only caller moves with it to an internal C
call. The public cdecl entry remains unchanged. The 256 writable
[dispatch entries](../../decomp/metadata/cdp_dispatch.c) retain their
original offsets relative to the decoder. C interprets the offsets as
command identifiers on each read. They are no longer jump destinations.

The [differential tests](../../tests/menu_cdp/contract.py) compare ordered
accesses, all opcodes, repeated writes, wraparound, overlapping buffers,
selected truncated inputs and live redirects between known handlers.
They exclude jumps to arbitrary addresses, unbounded streams, private
register entry, asynchronous changes and exception recovery. Revisit
the handler set if a game caller installs a different dispatch target.

The optional [disc comparison](../../tests/menu_cdp/check_clips.py)
runs the original and qualified Windows images in emulation. It compares
stream state, return values and every indexed frame, starting each clip
with a cleared framebuffer. The six files on the authenticated data track
have 150, 129, 97, 60, 40 and 46 frames in filename order, all 320×200
with the loop flag clear. The comparison does not cover the displayed
palette, sound, timing or the full menu sequence.
