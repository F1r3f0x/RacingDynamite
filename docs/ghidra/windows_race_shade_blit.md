# Race_ShadeBlit (0x00446240)

## Overview

`Race_ShadeBlit` (`IGN_WIN.EXE @ 0x00446240`, RVA `0x46240`) is a 2D translucent shaded rectangle blitter used by the race engine and in-game UI. It blends a rectangular source region of pixels onto a destination surface through a 256x256 shade table lookup (`shade_table[(src_pixel << 8) | dest_pixel]`).

This routine forms the visual backbone for shaded in-game HUD elements (speedometer, lap timer, track radar backing) and modal in-race UI overlays (the pause menu at `0x004383B0` and the restart/quit confirmation dialog at `0x00438880`).

## Binary Provenance

- **Target Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **Virtual Address**: `0x00446240`
- **Relative Virtual Address (RVA)**: `0x46240`
- **Code Size**: 136 bytes (`0x00446240` - `0x004462C7`, followed by 8 bytes of padding/alignment)
- **SHA-256 Digest**: `31f851623a11042caed9db4f36afbb33985b07c29aaf774956a67b562fe8e7eb`
- **FPO Record**: `(136, 1, 11, 5137)`
  - Byte size: 136
  - Local DWORDs: 1 (`row_count` local variable allocated on stack via `sub esp, 4`)
  - Parameters: 11
  - Flags: `5137` (FPO frame, 4 saved registers: `ebx`, `esi`, `edi`, `ebp`)
- **Calling Convention**: `cdecl`
- **Classification**: `game`
- **Fidelity**: `EXACT`

## Function Signature

```c
void Race_ShadeBlit(
    const uint8_t *pSrc,
    int32_t srcLeft,
    int32_t srcTop,
    int32_t srcRight,
    int32_t srcBottom,
    uint8_t *pDest,
    int32_t destX,
    int32_t destY,
    const uint8_t *pShadeTable,
    int32_t srcStride,
    int32_t destStride
);
```

## Parameter Layout

| Stack Offset | Parameter | Type | Description |
|---|---|---|---|
| `[esp + 0x04]` | `pSrc` | `const uint8_t *` | Base address of source surface buffer |
| `[esp + 0x08]` | `srcLeft` | `int32_t` | Left X coordinate of source rectangle |
| `[esp + 0x0C]` | `srcTop` | `int32_t` | Top Y coordinate of source rectangle |
| `[esp + 0x10]` | `srcRight` | `int32_t` | Right X coordinate of source rectangle (exclusive bound) |
| `[esp + 0x14]` | `srcBottom` | `int32_t` | Bottom Y coordinate of source rectangle (exclusive bound) |
| `[esp + 0x18]` | `pDest` | `uint8_t *` | Base address of destination surface buffer |
| `[esp + 0x1C]` | `destX` | `int32_t` | Destination X position corresponding to `srcLeft` |
| `[esp + 0x20]` | `destY` | `int32_t` | Destination Y position corresponding to `srcTop` |
| `[esp + 0x24]` | `pShadeTable` | `const uint8_t *` | 64KB (256x256) shade lookup table |
| `[esp + 0x28]` | `srcStride` | `int32_t` | Pitch / scanline stride of source buffer |
| `[esp + 0x2C]` | `destStride` | `int32_t` | Pitch / scanline stride of destination buffer |

## Authentic Disassembly

```assembly
00446240: 8b54240c           mov      edx, dword ptr [esp + 0xc]   ; edx = srcTop
00446244: 8b442414           mov      eax, dword ptr [esp + 0x14]  ; eax = srcBottom
00446248: 83ec04             sub      esp, 4                       ; allocate 1 local DWORD (rowCount)
0044624B: 3bc2               cmp      eax, edx                     ; if (srcBottom <= srcTop)
0044624D: 53                 push     ebx                          ; save callee registers
0044624E: 56                 push     esi
0044624F: 57                 push     edi
00446250: 55                 push     ebp
00446251: 7e6d               jle      0x4462c0                     ; early exit if empty/inverted vertical bounds
00446253: 8bca               mov      ecx, edx                     ; ecx = srcTop
00446255: 8b742440           mov      esi, dword ptr [esp + 0x40]  ; esi = destStride
00446259: 8b5c241c           mov      ebx, dword ptr [esp + 0x1c]  ; ebx = srcLeft
0044625D: 8b442430           mov      eax, dword ptr [esp + 0x30]  ; eax = destX
00446261: 0faf4c243c         imul     ecx, dword ptr [esp + 0x3c]  ; ecx = srcTop * srcStride
00446266: 0faf742434         imul     esi, dword ptr [esp + 0x34]  ; esi = destY * destStride
0044626B: 034c2418           add      ecx, dword ptr [esp + 0x18]  ; ecx = pSrc + srcTop * srcStride
0044626F: 2bf3               sub      esi, ebx                     ; esi = destY * destStride - srcLeft
00446271: 03f0               add      esi, eax                     ; esi = destY * destStride + destX - srcLeft
00446273: 8b6c2424           mov      ebp, dword ptr [esp + 0x24]  ; ebp = srcRight
00446277: 8b44242c           mov      eax, dword ptr [esp + 0x2c]  ; eax = pDest
0044627B: 8b7c2438           mov      edi, dword ptr [esp + 0x38]  ; edi = pShadeTable
0044627F: 03c6               add      eax, esi                     ; eax = pDest + destY * destStride + destX - srcLeft
00446281: 8b742428           mov      esi, dword ptr [esp + 0x28]  ; esi = srcBottom
00446285: 2bf2               sub      esi, edx                     ; esi = srcBottom - srcTop (rowCount)
00446287: 89742410           mov      dword ptr [esp + 0x10], esi  ; [esp + 0x10] = rowCount

; Row loop entry:
0044628B: 8b74241c           mov      esi, dword ptr [esp + 0x1c]  ; col = srcLeft
0044628F: 3be peer           cmp      ebp, esi                     ; cmp srcRight, col
00446291: 7e1b               jle      0x4462ae                     ; if (srcRight <= srcLeft) skip row inner loop

; Inner pixel blending loop:
00446293: 33d2               xor      edx, edx                     ; edx = 0
00446295: 33db               xor      ebx, ebx                     ; ebx = 0
00446297: 8a1431             mov      dl, byte ptr [ecx + esi]     ; dl = src pixel
0044629A: 8a1c30             mov      bl, byte ptr [eax + esi]     ; bl = dest pixel
0044629D: c1e208             shl      edx, 8                       ; dl << 8
004462A0: 46                 inc      esi                          ; col++
004462A1: 03d3               add      edx, ebx                     ; (src << 8) | dest
004462A3: 3bee               cmp      ebp, esi                     ; cmp srcRight, col
004462A5: 8a143a             mov      dl, byte ptr [edx + edi]     ; dl = shade_table[(src << 8) | dest]
004462A8: 885430ff           mov      byte ptr [eax + esi - 1], dl ; dest[col - 1] = blended
004462AC: 7fef               jg       0x446293                     ; loop while col < srcRight

; Advance scanlines:
004462AE: 8b54243c           mov      edx, dword ptr [esp + 0x3c]  ; edx = srcStride
004462B2: 8b5c2440           mov      ebx, dword ptr [esp + 0x40]  ; ebx = destStride
004462B6: 03ca               add      ecx, edx                     ; srcRow += srcStride
004462B8: 03c3               add      eax, ebx                     ; destRow += destStride
004462BA: ff4c2410           dec      dword ptr [esp + 0x10]       ; rowCount--
004462BE: 75cb               jne      0x44628b                     ; loop while rowCount != 0

; Epilogue:
004462C0: 5d                 pop      ebp                          ; restore registers
004462C1: 5f                 pop      edi
004462C2: 5e                 pop      esi
004462C3: 5b                 pop      ebx
004462C4: 83c404             add      esp, 4                       ; free local DWORD
004462C7: c3                 ret                                   ; return
```

## Algorithmic Structure

1. **Vertical Bounds Validation**:
   - Compares `srcBottom` against `srcTop`.
   - If `srcBottom <= srcTop`, exits immediately without modifying destination memory or registers.

2. **Pointer and Stride Setup**:
   - `src_row = pSrc + srcTop * srcStride`
   - `dest_row = pDest + destY * destStride + destX`
   - In assembly, the compiler optimizes destination column indexing by biasing the destination base pointer: `pDestBase = pDest + destY * destStride + destX - srcLeft`. When indexed by `col` (where `col` ranges from `srcLeft` to `srcRight - 1`), `pDestBase + col` maps to `pDest + destY * destStride + destX + (col - srcLeft)`.

3. **Scanline Blending Loop**:
   - For each scanline from `0` to `srcBottom - srcTop - 1`:
     - If `srcRight <= srcLeft`, skips the inner loop for that scanline.
     - For each column `col` from `srcLeft` to `srcRight - 1`:
       - Reads source pixel `src_pix = src_row[col]`.
       - Reads current destination pixel `dest_pix = dest_row[col - srcLeft]`.
       - Computes shade table index: `(src_pix << 8) | dest_pix`.
       - Writes blended result back to `dest_row[col - srcLeft]`.
     - Advances `src_row += srcStride` and `dest_row += destStride`.

## Callers and Game Architecture Integration

`Race_ShadeBlit` is referenced across multiple rendering pipelines:
- **`0x004383B0` (`Race_DrawPauseMenu`)**: Blits the translucent dark background box behind the in-race pause menu (`CONTINUE`, `RESTART`, `QUIT`, `CD TRACK`).
- **`0x00438880` (`Race_DrawConfirmDialog`)**: Blits the confirmation prompt dialog box (`RESTART? (Y/N)` or `QUIT? (Y/N)`).
- **`0x0040A857` (`Menu_DrawWidgetElement`)**: Renders translucent shaded backing rects in menu dialogs.
- **HUD routines (`0x0043ABEB`, `0x0043AC80`, `0x0043B00D`, `0x0043BF3A`, `0x0043C187`, etc.)**: Renders transparent backdrops behind the speedometer dial, lap counter, position indicator, and track mini-radar.

## Verification Evidence

- 30 randomized differential emulation trials in `tools/verify_race.py`:
  - Fullscreen, split-screen, and sub-rectangle dimensions.
  - Normal blits (e.g., 320x34 and 320x100 matching authentic menu calls).
  - Empty and inverted vertical bounds (`srcBottom <= srcTop`).
  - Empty and inverted horizontal bounds (`srcRight <= srcLeft`).
  - Arbitrary source and destination strides.
  - Verification of callee-saved registers (`EBX`, `ESI`, `EDI`, `EBP`).
  - Byte-for-byte destination buffer state parity against authentic `IGN_WIN.EXE`.

### Pinned compiler reconstruction

The original caches the right bound but reloads the left coordinate and
both pitch arguments from the caller's stack during traversal. It reads
the source pixel, the destination pixel and the shade-table byte before
writing the destination. The previous 146-byte C implementation cached
the row progression. The assembly exception retains the original live
stack slots, the decrementing row count and the pixel-loop flags across
all 136 bytes, including the early exit for an empty vertical extent.
