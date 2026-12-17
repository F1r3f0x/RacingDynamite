# Windows Race Transition Wave Rasterizer

Current [behavioral C review](../ports/transition-wave.md): verified cases,
caller boundaries and limitations. Historical instruction matches and
implementation status below do not describe the current source.

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_DrawTransitionWave` (`0x00438210`, RVA `0x38210`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00438210` (RVA `0x38210`)
- **Code Size**: 413 bytes (`0x00438210` - `0x004383AC`, followed by 3 bytes of alignment padding `0x8D 0x74 0x26` to `0x004383B0`)
- **FPO Data**: `(413, 7, 1, 5144)`
  - Frame pointer omitted, 7 local dword stack variables (`sub esp, 0x1c`), 1 parameter (`int32_t progress`), 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x1418`)
- **SHA-256**: `b6c1fa3db546f6562ff9bc5855cd8ab75ddad9b55202ca1b7c903770536e4c0c`
- **Calling Convention**: `cdecl` (`void Race_DrawTransitionWave(int32_t progress)`)
- **Signature**: `void Race_DrawTransitionWave(int32_t progress)`
- **Classification**: `production_code` (in-race wavy blend transition rasterizer applied across the surface backbuffer between scenes or track resets)

---

## 2. Global Context and Variables

| Virtual Address | Symbol | Type | Description |
|---|---|---|---|
| `0x00553000` | `g_gameWidth553000` | `volatile int32_t` | Screen width / row stride in pixels (typically 320) |
| `0x00563C10` | `g_gameHeight563C10` | `volatile int32_t` | Screen height in pixels (typically 200) |
| `0x00563DB0` | `g_gameSurfaceBuffer563DB0` | `uint8_t[]` | 8-bit palettized surface frame backbuffer in `.data` |
| `0x00553080` | `g_gameViewGradientTable` | `uint8_t *` | Horizontal gradient / wave distortion lookup table |
| `0x005DFE64` | `g_pShadeTable5DFE64` | `uint8_t * volatile` | Active 64KB shade/lighting blend table (`grad * 256 + pixel`) |

### Floating-Point Literals (`.rdata`)

| Virtual Address | Value | Type | Usage |
|---|---|---|---|
| `0x0047A608` | `-100.0` | `double` | Start row factor: `start_row = (int32_t)(-100.0 * scale)` |
| `0x0047A610` | `300.0` | `double` | End row factor: `end_row = 300.0 * scale` |
| `0x0047A618` | `2.0` | `double` | Wave diameter scaling and angle normalization factor |
| `0x0047A620` | `0.5` | `double` | Angle center bias |
| `0x0047A628` | `0.75` | `double` | Wave distortion amplitude scaling factor |

---

## 3. Algorithm Walkthrough

`Race_DrawTransitionWave` renders a sine/cosine-based distortion wave across the frame buffer, blending backbuffer pixels with an underlying wave gradient table via the active 64KB shade table:

1. **Resolution & Scaling Setup**:
   - `scale = g_gameWidth553000 / 320`.
   - `wave_width = (int32_t)((double)(progress * 4) * (double)scale)`.
   - `start_row = (int32_t)(-100.0 * (double)scale)`.
   - `end_row = 300.0 * (double)scale`.
   - `half_height = g_gameHeight563C10 / 2`.
   - `half_width = g_gameWidth553000 / 2`.
2. **Scanline Loop (`start_row <= row < end_row`)**:
   - Compares `row` against the vertical wave boundaries:
     - If `row <= half_height - wave_width` or `row >= half_height + wave_width`: `offset_val = 0`.
     - Otherwise:
       - Normalizes the row position within the wave interval:
         `angle = (((double)(row - (half_height - wave_width))) / ((double)wave_width * 2.0) - 0.5) * 2.0`.
       - Computes horizontal wave offset via trigonometric mapping:
         `offset_val = (int32_t)(cos(asin(angle)) / (double)g_gameHeight563C10 * (double)g_gameWidth553000 * (double)wave_width * 0.75)`.
       - Note: The authentic binary computes `(cos / height) * width` strictly left-to-right in the x87 FPU; preserving this evaluation order is required for exact arithmetic parity.
   - Clamps `offset_val` so it is non-negative (`if (offset_val < 0) offset_val = 0`).
3. **Scanline Pixel Shading**:
   - If `offset_val <= half_width + 4` and `0 <= row < g_gameHeight563C10`:
     - Computes gradient row stride: `offset_stride = offset_val * 800`.
     - Iterates column `col` from `0` to `g_gameWidth553000 - 1`:
       - Reads backbuffer pixel: `pixel = dest[col]`.
       - Reads distortion gradient byte: `grad = g_gameViewGradientTable[offset_stride + 400 + col - half_width]`.
       - Looks up shaded blended color: `dest[col] = g_pShadeTable5DFE64[(uint32_t)grad * 256 + pixel]`.
4. **Scanline Advancement**:
   - Advances destination row pointer: `dest += g_gameWidth553000`.
   - Increments `row` and repeats until `(double)row >= end_row`.

---

## 4. Disassembly Analysis

```asm
00438210: 83ec1c           sub      esp, 0x1c
00438213: b940010000       mov      ecx, 0x140
00438218: a100305500       mov      eax, dword ptr [0x553000]
0043821d: 99               cdq
0043821e: f7f9             idiv     ecx
00438220: 8944240c         mov      dword ptr [esp + 0xc], eax
00438224: 53               push     ebx
00438225: 56               push     esi
00438226: 57               push     edi
00438227: 55               push     ebp
00438228: db44241c         fild     dword ptr [esp + 0x1c]       ; scale
0043822c: 8b442430         mov      eax, dword ptr [esp + 0x30]   ; progress
00438230: c1e002           shl      eax, 2                        ; progress * 4
00438233: 8944241c         mov      dword ptr [esp + 0x1c], eax
00438237: db44241c         fild     dword ptr [esp + 0x1c]
0043823b: d8c9             fmul     st(1)                         ; (progress * 4) * scale
0043823d: e8ca120300       call     0x46950c                      ; _ftol
00438242: dd0508a64700     fld      qword ptr [0x47a608]         ; -100.0
00438248: d8c9             fmul     st(1)                         ; -100.0 * scale
0043824a: 8be8             mov      ebp, eax                      ; ebp = wave_width
0043824c: e8bb120300       call     0x46950c                      ; _ftol (start_row)
00438251: dc0d10a64700     fmul     qword ptr [0x47a610]         ; 300.0 * scale (end_row)
00438257: 89442414         mov      dword ptr [esp + 0x14], eax
0043825b: 8bf8             mov      edi, eax                      ; edi = row = start_row
0043825d: db442414         fild     dword ptr [esp + 0x14]
00438261: d9c9             fxch     st(1)
00438263: dd5c241c         fstp     qword ptr [esp + 0x1c]       ; save end_row
00438267: dc5c241c         fcomp    qword ptr [esp + 0x1c]       ; row < end_row ?
0043826b: dfe0             fnstsw   ax
0043826d: f6c401           test     ah, 1
00438270: 0f842f010000     je       0x4383a5                      ; exit if start_row >= end_row
00438276: 8b3500305500     mov      esi, dword ptr [0x553000]     ; esi = width
0043827c: a1103c5600       mov      eax, dword ptr [0x563c10]     ; eax = height
00438281: 99               cdq
00438282: 0faff7           imul     esi, edi                      ; row_offset = width * row
00438285: 2bc2             sub      eax, edx
00438287: d1f8             sar      eax, 1                        ; half_height = height / 2
00438289: 89442418         mov      dword ptr [esp + 0x18], eax
0043828d: 2bc5             sub      eax, ebp                      ; half_height - wave_width
0043828f: 89442414         mov      dword ptr [esp + 0x14], eax
00438293: a100305500       mov      eax, dword ptr [0x553000]
00438298: 99               cdq
00438299: 2bc2             sub      eax, edx
0043829b: d1f8             sar      eax, 1                        ; half_width = width / 2
0043829d: 89442424         mov      dword ptr [esp + 0x24], eax
004382a1: 83c004           add      eax, 4                        ; half_width + 4
004382a4: 89442428         mov      dword ptr [esp + 0x28], eax
; Row loop body:
004382a8: 8b442414         mov      eax, dword ptr [esp + 0x14]   ; half_height - wave_width
004382ac: 3bc7             cmp      eax, edi
004382ae: 7d64             jge      0x438314                      ; if row <= half_height - wave_width, offset = 0
004382b0: 8b442418         mov      eax, dword ptr [esp + 0x18]   ; half_height
004382b4: 03c5             add      eax, ebp                      ; half_height + wave_width
004382b6: 3bc7             cmp      eax, edi
004382b8: 7e5a             jle      0x438314                      ; if row >= half_height + wave_width, offset = 0
004382ba: dd0518a64700     fld      qword ptr [0x47a618]         ; 2.0
004382c0: 8bc5             mov      eax, ebp                      ; wave_width
004382c2: 8b4c2418         mov      ecx, dword ptr [esp + 0x18]   ; half_height
004382c6: 2bc1             sub      eax, ecx
004382c8: 896c2410         mov      dword ptr [esp + 0x10], ebp   ; wave_width
004382cc: db442410         fild     dword ptr [esp + 0x10]
004382d0: 03c7             add      eax, edi                      ; row - (half_height - wave_width)
004382d2: 89442410         mov      dword ptr [esp + 0x10], eax
004382d6: dcc9             fmul     st(1), st(0)                  ; 2.0 * wave_width
004382d8: db442410         fild     dword ptr [esp + 0x10]
004382dc: def2             fdivrp   st(2)                         ; (row - ...) / (2.0 * wave_width)
004382de: d9c9             fxch     st(1)
004382e0: dc2520a64700     fsub     qword ptr [0x47a620]         ; - 0.5
004382e6: dc0d18a64700     fmul     qword ptr [0x47a618]         ; * 2.0
004382ec: e861130300       call     0x469652                      ; asin(angle)
004382f1: db05103c5600     fild     dword ptr [0x563c10]         ; height
004382f7: db0500305500     fild     dword ptr [0x553000]         ; width
004382fd: d9ca             fxch     st(2)
004382ff: d9ff             fcos                                   ; cos(asin(angle))
00438301: def1             fdivrp   st(1)                         ; cos / height
00438303: dec9             fmulp    st(1)                         ; (cos / height) * width
00438305: dec9             fmulp    st(1)                         ; ((cos / height) * width) * wave_width
00438307: dc0d28a64700     fmul     qword ptr [0x47a628]         ; * 0.75
0043830d: e8fa110300       call     0x46950c                      ; _ftol (offset_val)
00438312: eb02             jmp      0x438316
00438314: 33c0             xor      eax, eax                      ; offset_val = 0
00438316: 85c0             test     eax, eax
00438318: 7d02             jge      0x43831c
0043831a: 33c0             xor      eax, eax                      ; clamp to 0
0043831c: 8b4c2428         mov      ecx, dword ptr [esp + 0x28]   ; half_width + 4
00438320: 3bc1             cmp      eax, ecx
00438322: 7f62             jg       0x438386                      ; if offset > half_width + 4, skip row
00438324: 85ff             test     edi, edi                      ; row < 0 ?
00438326: 7c5e             jl       0x438386                      ; if row < 0, skip row
00438328: 8b0d103c5600     mov      ecx, dword ptr [0x563c10]     ; height
0043832e: 3bcf             cmp      ecx, edi
00438330: 7e54             jle      0x438386                      ; if row >= height, skip row
00438332: 33d2             xor      edx, edx                      ; col = 0
00438334: 8b0d00305500     mov      ecx, dword ptr [0x553000]     ; width
0043833a: 3bca             cmp      ecx, edx
0043833c: 7e48             jle      0x438386                      ; if width <= 0, skip row
0043833e: 8d1c80           lea      ebx, [eax + eax*4]
00438341: 8b0d80305500     mov      ecx, dword ptr [0x553080]     ; g_gameViewGradientTable
00438347: 8b442424         mov      eax, dword ptr [esp + 0x24]   ; half_width
0043834b: 8d1c9b           lea      ebx, [ebx + ebx*4]
0043834e: c1e305           shl      ebx, 5                        ; offset_val * 800
00438351: 2bd8             sub      ebx, eax                      ; offset_val * 800 - half_width
00438353: 03d9             add      ebx, ecx
; Column loop:
00438355: 33c0             xor      eax, eax
00438357: 33c9             xor      ecx, ecx
00438359: 8a841390010000   mov      al, byte ptr [ebx + edx + 0x190] ; grad = grad_table[stride + 400 + col - half_width]
00438360: 8a8c16b03d5600   mov      cl, byte ptr [esi + edx + 0x563db0] ; pixel = backbuffer[row_offset + col]
00438367: c1e008           shl      eax, 8                        ; grad << 8
0043836a: 42               inc      edx                           ; col++
0043836b: 03c1             add      eax, ecx                      ; (grad << 8) + pixel
0043836d: 8b0d64fe5d00     mov      ecx, dword ptr [0x5dfe64]     ; g_pShadeTable5DFE64
00438373: 8a0408           mov      al, byte ptr [eax + ecx]      ; blended = shade_table[(grad << 8) + pixel]
00438376: 888416af3d5600   mov      byte ptr [esi + edx + 0x563daf], al ; backbuffer[row_offset + col - 1] = blended
0043837d: a100305500       mov      eax, dword ptr [0x553000]
00438382: 3bc2             cmp      eax, edx
00438384: 7fcf             jg       0x438355                      ; loop if col < width
00438386: a100305500       mov      eax, dword ptr [0x553000]
0043838b: 47               inc      edi                           ; row++
0043838c: 03f0             add      esi, eax                      ; row_offset += width
0043838e: 897c2410         mov      dword ptr [esp + 0x10], edi
00438392: db442410         fild     dword ptr [esp + 0x10]
00438396: dc5c241c         fcomp    qword ptr [esp + 0x1c]       ; row < end_row ?
0043839a: dfe0             fnstsw   ax
0043839c: f6c401           test     ah, 1
0043839f: 0f8503ffffff     jne      0x4382a8                      ; loop next row
004383a5: 5d               pop      ebp
004383a6: 5f               pop      edi
004383a7: 5e               pop      esi
004383a8: 5b               pop      ebx
004383a9: 83c41c           add      esp, 0x1c
004383ac: c3               ret
```

---

## 5. Reconstructed C89 Implementation

```c
/*
 * @original Race_DrawTransitionWave (IGN_WIN.EXE @ 0x00438210, race.c)
 * @fidelity EXACT
 */
void Race_DrawTransitionWave(int32_t progress)
{
    int32_t scale;
    int32_t wave_width;
    int32_t start_row;
    double end_row;
    int32_t row;
    int32_t half_height;
    int32_t half_width;

    scale = g_gameWidth553000 / 320;
    wave_width = (int32_t)((double)(progress * 4) * (double)scale);
    start_row = (int32_t)(-100.0 * (double)scale);
    end_row = 300.0 * (double)scale;

    half_height = g_gameHeight563C10 / 2;
    half_width = g_gameWidth553000 / 2;

    for (row = start_row; (double)row < end_row; row++) {
        int32_t offset_val;

        if (row <= half_height - wave_width || row >= half_height + wave_width) {
            offset_val = 0;
        } else {
            double angle = (((double)(row - (half_height - wave_width))) / ((double)wave_width * 2.0) - 0.5) * 2.0;
            offset_val = (int32_t)(cos(asin(angle)) / (double)g_gameHeight563C10 * (double)g_gameWidth553000 * (double)wave_width * 0.75);
        }

        if (offset_val < 0) {
            offset_val = 0;
        }

        if (offset_val <= half_width + 4 && row >= 0 && row < g_gameHeight563C10) {
            int32_t col;
            int32_t offset_stride = offset_val * 800;
            uint8_t *dest = g_gameSurfaceBuffer563DB0 + row * g_gameWidth553000;

            for (col = 0; col < g_gameWidth553000; col++) {
                uint8_t pixel = dest[col];
                uint8_t grad = g_gameViewGradientTable[offset_stride + 400 + col - half_width];
                dest[col] = g_pShadeTable5DFE64[(uint32_t)grad * 256 + pixel];
            }
        }
    }
}
```

---

## 6. Verification and Test Oracle

- **Harness**: `tools/verify_race.py` (Test 12)
- **Differential Cases**: 30 trials comparing Unicorn emulation of authentic `IGN_WIN.EXE` against compiled reconstruction:
  - Seeds 0..5: Low progress values (`progress = 0, 1, 2, 5, 8, 10`) representing early wave development.
  - Seeds 6..11: Mid progress values (`progress = 15, 20, 25, 30, 40, 50`) covering expanding wave states.
  - Seeds 12..17: High progress values (`progress = 60, 75, 80, 90, 100, 120`) covering full screen-spanning waves.
  - Seeds 18..23: Boundary and extreme progress values (`progress = -10, -1, 0, 150, 200, 500`).
  - Seeds 24..29: Randomized progress values across arbitrary frame buffers.
- **Oracle Result**: 360 total suite trials pass with byte-for-byte parity across screen backbuffers and callee-saved registers.

## Byte-matching reconstruction

Ghidra and PE decoding cover all 130 instructions and identify the
two `Race_RenderViewport` calls at VAs `0x437e47` and `0x437fcc`.
The original argument is an integer. The wave width goes through
`_ftol` before the integer comparisons at the edges. The displacement
calculation uses the original x87 `_CIasin` and `_ftol` entries.
The inner loop reads the gradient before the framebuffer pixel.
It increments the column before writing through the authenticated
`g_gameSurfaceBuffer563DB0 - 1` relocation, then rereads the width.
The scanline cursor advances by the current width even when the
scanline is skipped.

The complete-owner VC++ 4.2 C baseline emitted 427 bytes and a trial
with an explicit scanline cursor emitted 448 bytes. The native
schedule is reproduced with symbolic instructions and typed references
in the complete race owner. The five binary64 initializers begin at
VA `0x47a608` and encode −100, 300, 2, 0.5 and 0.75. The six original
absolute operands select fields within this 40-byte span. The link
verifies the compiled and linked readonly bytes.

The original FPO record describes seven local DWORDs, one argument
DWORD, a 24-byte prologue and four saved registers. The code-order
validation checks the complete code and compiler frame placeholder
before the linker binds those fields.
