# Windows Race Viewport Horizontal Mirror Engine

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_MirrorViewportH` (`0x00438180`, RVA `0x38180`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00438180` (RVA `0x38180`)
- **Code Size**: 141 bytes (`0x00438180` - `0x0043820C`, followed by 3 bytes of INT3 alignment padding to `0x00438210`)
- **FPO Data**: `(141, 0, 1, 5137)`
  - Frame pointer omitted, 0 local dword stack variables, 1 parameter (`player_index`), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x1411`)
- **SHA-256**: `06c488be7569442bd6b75f6f3b0f11ddcaee2356156bdab0f4b4c9fe06c915ea`
- **Calling Convention**: `cdecl` (`void Race_MirrorViewportH(int32_t player_index)`)
- **Signature**: `void Race_MirrorViewportH(int32_t player_index)`
- **Classification**: `production_code` (horizontal viewport mirroring; direct game call not located)

---

## 2. Global Context and Variables

| Virtual Address | Symbol | Type | Description |
|---|---|---|---|
| `0x00552FFC` | `g_pGamePlayers` | `uint8_t * volatile` | Pointer to array of player records (`sizeof == 76` / `0x4C`) |
| `0x00553000` | `g_gameWidth553000` | `volatile int32_t` | Screen / surface stride in pixels (typically 320) |
| `0x00563DB0` | `g_gameSurfaceBuffer563DB0` | `uint8_t[]` | 8-bit palettized surface frame backbuffer in `.data` |

### Player Viewport Offsets (`g_pGamePlayers + player_index * 76`)

| Offset | Field | Type | Description |
|---|---|---|---|
| `+0x2C` | `left` | `int32_t` | Left viewport boundary column (inclusive) |
| `+0x30` | `top` | `int32_t` | Top viewport boundary row (inclusive) |
| `+0x34` | `right` | `int32_t` | Right viewport boundary column (exclusive) |
| `+0x38` | `bottom` | `int32_t` | Bottom viewport boundary row (exclusive) |

---

## 3. Algorithm Walkthrough

`Race_MirrorViewportH` mirrors the raster pixels of a designated player's viewport horizontally in-place:

1. **Player Record Retrieval**:
   - Resolves player record at `g_pGamePlayers + player_index * 76` via `lea esi, [eax + eax * 8]; lea esi, [eax + esi * 2]; ecx + esi * 4`.
   - Reads `top = player[0x30]` and `bottom = player[0x38]`.
2. **Vertical Bounds Check**:
   - Compares `bottom <= top`. If true, the viewport contains zero or negative height; returns immediately.
3. **Horizontal Flipping Loop**:
   - Initializes `row_offset = top * g_gameWidth553000`.
   - Iterates row `y` from `top` up to `bottom - 1`:
     - Reads `left = player[0x2C]` and `right = player[0x34]`.
     - Computes `half_width = (right - left) / 2`.
     - If `half_width <= 0`, skips the pixel swap for this row.
     - Iterates column `x` from `0` to `half_width - 1`:
       - Swaps `buffer[row_offset + left + x]` with `buffer[row_offset + right - 1 - x]`.
     - Increments `y` and advances `row_offset += g_gameWidth553000`.
4. **Callee State Restoration**:
   - Pops saved registers `ebp`, `edi`, `esi`, `ebx` and executes `ret`.

---

## 4. Disassembly Analysis

```asm
00438180: mov      eax, dword ptr [esp + 4]       ; eax = player_index
00438184: push     ebx
00438185: push     esi
00438186: mov      ecx, dword ptr [0x552ffc]      ; ecx = g_pGamePlayers
0043818c: push     edi
0043818d: lea      esi, [eax + eax*8]             ; esi = 9 * player_index
00438190: push     ebp
00438191: lea      esi, [eax + esi*2]             ; esi = 19 * player_index
00438194: mov      ebx, dword ptr [ecx + esi*4 + 0x30] ; ebx = player->top
00438198: mov      edx, dword ptr [ecx + esi*4 + 0x38] ; edx = player->bottom
0043819c: lea      esi, [ecx + esi*4]             ; esi = player pointer
0043819f: cmp      edx, ebx                       ; bottom <= top ?
004381a1: jle      0x438208                       ; if bottom <= top, return
004381a3: mov      ecx, dword ptr [0x553000]      ; ecx = g_gameWidth553000
004381a9: imul     ecx, ebx                       ; ecx = row_offset (y * width)
004381ac: xor      edi, edi                       ; edi = x = 0
004381ae: mov      eax, dword ptr [esi + 0x34]    ; right
004381b1: sub      eax, dword ptr [esi + 0x2c]    ; right - left
004381b4: cdq
004381b5: sub      eax, edx
004381b7: sar      eax, 1                         ; eax = (right - left) / 2
004381b9: test     eax, eax
004381bb: jle      0x4381f9                       ; if half_width <= 0, advance row
004381bd: mov      eax, dword ptr [esi + 0x2c]    ; left
004381c0: mov      edx, dword ptr [esi + 0x34]    ; right
004381c3: add      eax, edi                       ; left + x
004381c5: sub      edx, edi                       ; right - x
004381c7: lea      ebp, [eax + ecx + 0x563db0]    ; ebp = &buffer[row_offset + left + x]
004381ce: mov      dl, byte ptr [edx + ecx + 0x563daf] ; dl = buffer[row_offset + right - 1 - x]
004381d5: xor      eax, eax
004381d7: mov      al, byte ptr [ebp]             ; al = buffer[row_offset + left + x]
004381da: mov      byte ptr [ebp], dl             ; buffer[row_offset + left + x] = dl
004381dd: mov      edx, dword ptr [esi + 0x34]    ; right
004381e0: sub      edx, edi                       ; right - x
004381e2: inc      edi                            ; x++
004381e3: mov      byte ptr [edx + ecx + 0x563daf], al ; buffer[row_offset + right - 1 - x] = al
004381ea: mov      eax, dword ptr [esi + 0x34]    ; right
004381ed: sub      eax, dword ptr [esi + 0x2c]    ; right - left
004381f0: cdq
004381f1: sub      eax, edx
004381f3: sar      eax, 1                         ; (right - left) / 2
004381f5: cmp      eax, edi                       ; x < (right - left) / 2 ?
004381f7: jg       0x4381bd                       ; loop if more pixels on row
004381f9: mov      eax, dword ptr [0x553000]      ; g_gameWidth553000
004381fe: inc      ebx                            ; y++
004381ff: add      ecx, eax                       ; row_offset += g_gameWidth553000
00438201: mov      edx, dword ptr [esi + 0x38]    ; bottom
00438204: cmp      edx, ebx                       ; y < bottom ?
00438206: jg       0x4381ac                       ; loop if more rows
00438208: pop      ebp
00438209: pop      edi
0043820a: pop      esi
0043820b: pop      ebx
0043820c: ret
```

---

## 5. Early C89 Sketch

```c
/*
 * @original Race_MirrorViewportH (IGN_WIN.EXE @ 0x00438180, race.c)
 * @fidelity EXACT
 */
void Race_MirrorViewportH(int32_t player_index)
{
    uint8_t *player;
    int32_t top;
    int32_t bottom;
    int32_t left;
    int32_t right;
    int32_t half_width;
    int32_t y;
    int32_t x;
    int32_t row_offset;
    uint8_t tmp;

    player = g_pGamePlayers + player_index * 76;
    top = *(int32_t *)(player + 0x30);
    bottom = *(int32_t *)(player + 0x38);
    if (bottom <= top) {
        return;
    }

    row_offset = g_gameWidth553000 * top;
    for (y = top; y < bottom; y++) {
        left = *(int32_t *)(player + 0x2C);
        right = *(int32_t *)(player + 0x34);
        half_width = (right - left) / 2;
        for (x = 0; x < half_width; x++) {
            tmp = g_gameSurfaceBuffer563DB0[row_offset + left + x];
            g_gameSurfaceBuffer563DB0[row_offset + left + x] = g_gameSurfaceBuffer563DB0[row_offset + right - 1 - x];
            g_gameSurfaceBuffer563DB0[row_offset + right - 1 - x] = tmp;
        }
        row_offset += g_gameWidth553000;
    }
}
```

---

## 6. Verification and Test Oracle

- **Harness**: `tools/verify_race.py` (Test 11)
- **Differential Cases**: 30 trials comparing Unicorn emulation of authentic `IGN_WIN.EXE` against compiled reconstruction:
  - Seeds 0..5: Fullscreen viewports (`0, 0, 320, 200`) across players 0 and 1 with randomized screen buffer contents.
  - Seeds 6..11: Split-screen viewports (horizontal split top/bottom and vertical split left/right).
  - Seeds 12..17: Odd-width viewports verifying exact integer midpoint rounding and center column preservation.
  - Seeds 18..23: Boundary conditions: empty viewports (`bottom == top`), inverted vertical viewports (`bottom < top`), zero width (`right == left`), inverted horizontal viewports (`right < left`), width 1 (no swap), width 2 (single pair swap).
  - Seeds 24..29: Arbitrary randomized subrectangles and random pixel buffers.
- **Oracle Result**: 330 total suite trials pass with byte-for-byte parity across screen backbuffers and callee-saved registers.

### Pinned compiler reconstruction

The original reads the right pixel before the left pixel, writes the left
pixel, and reloads the viewport's right bound to address the second write.
It rereads both horizontal bounds to test the next pair, and reloads the
pitch and bottom bound after each row. The previous 164-byte C contribution
cached viewport bounds. A framebuffer that overlaps the viewport fields
can therefore change the remaining traversal. The register implementation
retains the signed half-width calculation, the 76-byte record stride and
the order of the byte accesses across the full 141-byte contribution.

In the same complete race object, the 114-byte lap-time formatter at RVA
`0x407c0` retains all code and operand addends. Its two private double
labels at operand offsets 6 and 70 change to `$T30093` and `$T30095`.
The original operands address VA `0x47a950` and `0x47a958`. Both
eight-byte COFF initializers agree with their respective original cells.

The [reviewed C behavior](../ports/race-viewport-effects.md#horizontal-mirroring) preserves the original right-first pixel read and repeated bound reads, including the tested overlap.
