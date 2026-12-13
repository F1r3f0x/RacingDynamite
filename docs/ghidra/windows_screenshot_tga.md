# Windows screenshot TGA helper

## Authenticated routine

`Screenshot_SaveTGA` is reconstructed from `IGN_WIN.EXE` VA `0x00446040`,
RVA `0x46040`. The FPO record is `(317, 4, 0, 4872)` and the complete
317-byte local body hashes to
`71f7a926be66f7e2a6ccaaafaa2e88d74ff2af72a0cebfc69971fd84c420a6ef`.
The authentic local executable fingerprint is recorded in the active target
manifest. Ghidra reports a no-argument `void` function and an ordinary `RET`;
with no stack arguments, its cdecl/stdcall guess is unobservable. Its caller is
`Input_ProcessRaceHotkeys` at VA `0x00420F7D` (RVA `0x20F7D`).

## Behavior recovered from instructions

1. Create an unnamed memory pool, read the sequence counter at VA `0x004949C8`,
   increment its 32-bit value, and format `IGN%d.TGA` from the previous value
   through CRT `sprintf` at VA `0x004695C0`.
2. Compute the allocation request with 32-bit wrapped multiplication of width
   VA `0x00553000` and height VA `0x00563C10`, then add `0x312` bytes. The
   validated `Mem_Calloc` interface receives that unsigned byte count.
3. Write the 18-byte TGA header: color-mapped image type 1, color-map length
   256, 24-bit palette entries, active width and height truncated to 16 bits,
   8-bit pixels, and top-origin descriptor `0x20`.
4. Copy 768 bytes from the track palette at VA `0x0054F900 + 8`, reversing
   each 3-byte RGB entry into BGR order. The original reads each triplet in
   increasing source order and writes the triplet in descending destination
   order.
5. Copy the active `width * height` indexed pixels from the software
   framebuffer at VA `0x00563DB0` after the 18-byte header and 768-byte palette.
   The signed product check skips the pixel loop when the wrapped product is
   nonpositive; the original reloads dimensions during the loop and before the
   final write.
6. Call `File_Write` at VA `0x00457590`, ignore its return value, and destroy
   the pool at VA `0x0045B080`.

Direct dependencies are `Mem_CreatePool` VA `0x0045AD80`, `Mem_Calloc` VA
`0x0045AFB0`, `File_Write`, and `Mem_DestroyPool`. They are independently
reconstructed interfaces. The screenshot module owns only its sequential
counter and serialization behavior; platform display storage and race palette
state remain in their existing owners. The original source filename is unknown.

## Implementation and validation

Production C89 is in `decomp/src/screenshot.c`; the ownership boundary is the
direct `screenshot` module. `uv run python tools/verify_screenshot.py` builds
that production source into a focused 32-bit Windows validation DLL, then
compares the authentic routine and C body in Unicorn. Five cases cover a
320x200 frame, smaller frames, zero-area frames, several sequence values, and
ignored file-write failures. The test checks exact filename/counter, header,
palette, pixels, requested/write sizes, dependency order, caller stack and
saved registers. CRT formatting and memory/file interfaces are modeled at
declared boundaries; no filesystem output is made.

This is component differential evidence only. There is no native paired
screenshot probe, hotkey/game-loop execution, complete rebuilt game, original
compiler identification or linked instruction-equality claim. In particular,
the screenshot helper does not establish menus, rendering presentation, input,
audio or race runtime parity.
