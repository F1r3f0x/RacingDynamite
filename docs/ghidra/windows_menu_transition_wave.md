# Windows Menu: Menu_DrawTransitionWave (0x004043F0)

Current [behavioral C review](../ports/transition-wave.md): verified cases,
caller boundaries and limitations. Historical instruction matches and
implementation status below do not describe the current source.

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004043F0`
- **Relative Virtual Address (RVA)**: `0x43F0`
- **Byte Size**: `440` bytes
- **FPO Record**: `(440, 8, 2, 5127)` -> 440 bytes, 8 locals, 2 parameter dwords (64-bit double), flags 5127 (cbProlog=7, regs=4, fpo_frame=1)
- **SHA-256 Digest**: `f9a88c5ff37057cccbca769a2533edb470e2c71df27c981fa3811de830c8f9fd`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawTransitionWave` (`0x004043F0`) is the authentic Windows menu screen transition effect. During menu scene switches, `Menu_Tick` (`0x00402C00`) updates transition timers `g_menuTransitionTimerA` (`0x004BE8C0`) and `g_menuTransitionTimerB` (`0x004BE8A0`), passing the normalized progress (`double progress`) to `Menu_DrawTransitionWave`.

The routine applies an elliptical wave deformation and transparency blend across scanlines in `g_menuFrameBuffer` (`0x004BE840`), using the 324,000-byte perspective gradient lookup table `g_gameViewGradientTable` (`0x00553080`) and transparency blending table `g_menuShadeTablePtr` (`0x004BE610`).

### Disassembly

```x86asm
004043F0  sub   esp, 0x20
004043F3  push  ebx
004043F4  push  esi
004043F5  push  edi
004043F6  push  ebp
004043F7  call  0x00403E70                 ; Menu_UpdateAudio()
004043FC  mov   eax, dword ptr [0x004BE730] ; g_menuResolutionMode
00404401  mov   ecx, 0x140                 ; 320
00404406  fld   qword ptr [esp+0x34]       ; progress
0040440A  mov   eax, dword ptr [eax*8+0x0047DC30] ; width
00404411  cdq
00404412  fld   qword ptr [0x00479150]     ; -100.0
00404418  idiv  ecx                        ; scale = width / 320
0040441A  mov   dword ptr [esp+0x10], eax
0040441E  fild  dword ptr [esp+0x10]
00404422  fmul  st(2), st(0)               ; progress * scale
00404424  fmul  st(1), st(0)               ; -100.0 * scale
00404426  fxch  st(2)
00404428  fmul  qword ptr [0x00479148]     ; * 4.0
0040442E  fstp  qword ptr [esp+0x34]       ; wave_width = progress * scale * 4.0
00404432  call  0x0046950C                 ; _ftol (converts -100.0 * scale to int start_row)
00404437  fmul  qword ptr [0x00479158]     ; scale * 300.0 (end_row)
0040443D  mov   dword ptr [esp+0x10], eax
00404441  mov   ebp, eax                   ; row = start_row
00404443  fild  dword ptr [esp+0x10]
00404447  fxch  st(1)
00404449  fstp  qword ptr [esp+0x28]       ; end_row
0040444D  fcomp qword ptr [esp+0x28]
00404451  fnstsw ax
00404453  test  ah, 1
00404456  je    0x004045A0
0040445C  mov   edi, dword ptr [0x004BE730] ; mode
00404462  shl   edi, 3
00404465  mov   esi, dword ptr [edi+0x0047DC34] ; height
0040446B  mov   eax, esi
0040446D  cdq
0040446E  sub   eax, edx
00404470  mov   dword ptr [esp+0x18], ebp
00404474  fild  dword ptr [esp+0x18]       ; (double)row
00404478  sar   eax, 1                     ; height / 2
0040447A  mov   dword ptr [esp+0x10], eax
0040447E  fild  dword ptr [esp+0x10]       ; (double)(height / 2)
00404482  fst   qword ptr [esp+0x10]
00404486  fsub  qword ptr [esp+0x34]       ; half_height - wave_width
0040448A  fstp  qword ptr [esp+0x20]
0040448E  fcom  qword ptr [esp+0x20]
00404492  fstp  qword ptr [esp+0x18]
00404496  fnstsw ax
00404498  test  ah, 0x41
0040449B  jne   0x004044FE                 ; if row <= half_height - wave_width -> offset_val = 0
0040449D  fld   qword ptr [esp+0x10]
004044A1  fadd  qword ptr [esp+0x34]       ; half_height + wave_width
004044A5  fcomp qword ptr [esp+0x18]
004044A9  fnstsw ax
004044AB  test  ah, 0x41
004044AE  jne   0x004044FE                 ; if half_height + wave_width <= row -> offset_val = 0
004044B0  fld   qword ptr [esp+0x18]
004044B4  fsub  qword ptr [esp+0x20]
004044B8  fld   qword ptr [esp+0x34]
004044BC  fmul  qword ptr [0x00479160]     ; wave_width * 2.0
004044C2  fdivp st(1)                      ; (row - (half_height - wave_width)) / (wave_width * 2.0)
004044C4  fsub  qword ptr [0x00479168]     ; - 0.5
004044CA  fmul  qword ptr [0x00479160]     ; * 2.0 = angle in [-1.0, 1.0]
004044D0  call  0x00469652                 ; asin(angle)
004044D5  fild  dword ptr [edi+0x0047DC30] ; (double)width
004044DB  fxch  st(1)
004044DD  fcos                             ; cos(asin(angle))
004044DF  mov   dword ptr [esp+0x10], esi
004044E3  fmulp st(1)                      ; * width
004044E5  fild  dword ptr [esp+0x10]       ; (double)height
004044E9  fdivp st(1)                      ; / height
004044EB  fmul  qword ptr [esp+0x34]       ; * wave_width
004044EF  fmul  qword ptr [0x00479170]     ; * 0.75
004044F5  call  0x0046950C                 ; _ftol -> offset_val
004044FA  mov   ecx, eax
004044FC  jmp   0x00404500
004044FE  xor   ecx, ecx                   ; offset_val = 0
00404500  test  ecx, ecx
00404502  jge   0x00404506
00404504  xor   ecx, ecx                   ; clamp offset_val >= 0
00404506  mov   edi, dword ptr [edi+0x0047DC30] ; width
0040450C  mov   eax, edi
0040450E  cdq
0040450F  sub   eax, edx
00404511  sar   eax, 1                     ; width / 2
00404513  add   eax, 4                     ; width / 2 + 4
00404516  cmp   eax, ecx
00404518  jl    0x00404588                 ; if offset_val > width / 2 + 4 -> skip row
0040451A  test  ebp, ebp
0040451C  jl    0x00404588                 ; if row < 0 -> skip row
0040451E  cmp   esi, ebp
00404520  jle   0x00404588                 ; if row >= height -> skip row
00404522  xor   esi, esi                   ; col = 0
00404524  test  edi, edi
00404526  jle   0x00404588
00404528  lea   edi, [ecx+ecx*4]           ; offset_val * 5
0040452B  lea   edi, [edi+edi*4]           ; offset_val * 25
0040452E  shl   edi, 5                     ; offset_val * 800 (scanline stride in gradient table)
00404531  mov   eax, dword ptr [0x004BE730]
00404536  mov   edx, dword ptr [0x004BE840] ; g_menuFrameBuffer
0040453C  mov   ebx, dword ptr [0x00553080] ; g_gameViewGradientTable
00404542  mov   eax, dword ptr [eax*8+0x0047DC30] ; width
00404549  mov   ecx, eax
0040454B  imul  ecx, ebp                   ; row * width
0040454E  add   ecx, edx                   ; + g_menuFrameBuffer
00404550  cdq
00404551  add   ecx, esi                   ; + col -> &g_menuFrameBuffer[row * width + col]
00404553  sub   eax, edx
00404555  sar   eax, 1                     ; width / 2
00404557  xor   edx, edx
00404559  sub   ebx, eax                   ; g_gameViewGradientTable - width / 2
0040455B  mov   dl, byte ptr [ecx]         ; pixel = g_menuFrameBuffer[row * width + col]
0040455D  add   ebx, esi                   ; + col
0040455F  xor   eax, eax
00404561  mov   al, byte ptr [ebx+edi+0x190] ; grad = g_gameViewGradientTable[offset_stride + 400 + col - width / 2]
00404568  mov   ebx, dword ptr [0x004BE610] ; g_menuShadeTablePtr (transparency / blend table)
0040456E  shl   eax, 8                     ; grad * 256
00404571  add   eax, edx                   ; + pixel
00404573  inc   esi                        ; col++
00404574  mov   al, byte ptr [eax+ebx]     ; blended = g_menuShadeTablePtr[grad * 256 + pixel]
00404577  mov   byte ptr [ecx], al         ; g_menuFrameBuffer[row * width + col] = blended
00404579  mov   ecx, dword ptr [0x004BE730]
0040457F  cmp   dword ptr [ecx*8+0x0047DC30], esi
00404586  jg    0x00404531                 ; loop while col < width
00404588  inc   ebp                        ; row++
00404589  mov   dword ptr [esp+0x10], ebp
0040458D  fild  dword ptr [esp+0x10]
00404591  fcomp qword ptr [esp+0x28]
00404595  fnstsw ax
00404597  test  ah, 1
0040459A  jne   0x0040445C                 ; loop while (double)row < end_row
004045A0  pop   ebp
004045A1  pop   edi
004045A2  pop   esi
004045A3  pop   ebx
004045A4  add   esp, 0x20
004045A7  ret
```

### Behavior

1. Calls `Menu_UpdateAudio()` (`0x00403E70`) to advance music/ambient audio processing.
2. Loads screen dimensions from `g_screenResolutions[g_menuResolutionMode]` (`0x0047DC30`):
   - `width = g_screenResolutions[mode].width`
   - `height = g_screenResolutions[mode].height`
3. Computes scaling and wave extents:
   - `scale = width / 320`
   - `wave_width = progress * (double)scale * 4.0`
   - `start_row = (int)(-100.0 * (double)scale)`
   - `end_row = 300.0 * (double)scale`
4. Iterates through rows `row = start_row` up to `(double)row < end_row`:
   - Computes `half_height = (double)(height / 2)`.
   - If `(double)row <= half_height - wave_width || half_height + wave_width <= (double)row`:
     - `offset_val = 0`
   - Else:
     - `angle = (((double)row - (half_height - wave_width)) / (wave_width * 2.0) - 0.5) * 2.0`
     - Evaluates elliptical wave displacement: `offset_val = (int)(cos(asin(angle)) * ((double)width / (double)height) * wave_width * 0.75)`
   - Clamps `offset_val = max(0, offset_val)`.
   - If `offset_val <= width / 2 + 4 && row >= 0 && row < height`:
     - Calculates scanline stride `offset_stride = offset_val * 800`.
     - For `col = 0` to `width - 1`:
       - `pixel = g_menuFrameBuffer[row * width + col]`
       - `grad = g_gameViewGradientTable[offset_stride + 400 + col - width / 2]`
       - `g_menuFrameBuffer[row * width + col] = g_menuShadeTablePtr[(uint32_t)grad * 256 + pixel]`

### Signature

```c
void Menu_DrawTransitionWave(double progress);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: `double progress` (64-bit IEEE-754 double precision float on stack)
- Return value: `void`

## Byte-matching reconstruction

Ghidra and PE decoding cover all 137 instructions. `Menu_Tick` calls
this entry at VAs `0x40380f`, `0x403868`, and `0x4038c1`.
VC++ 4.2 complete-owner C trials produced 429 bytes for the native
ratio expression and 443 bytes with per-pixel dimension reloads.
The symbolic implementation preserves the original x87 spill points,
unordered comparisons and signed division, as well as the resolution,
framebuffer and blend-table access order. It calls the authenticated
`_CIasin` and `_ftol` entries with their x87 calling convention.

The six numeric initializers at VA `0x479148` encode 4, −100, 300, 2,
0.5, and 0.75 in order. The seven absolute operands bind to that typed
48-byte span with their original addends. The FPO row preserves an
eight-DWORD local frame, two argument DWORDs, a seven-byte prologue and
four saved registers. The link checks the coefficient bytes and the
original menu entry and padding sequence through `Menu_InitConfiguration`.

The new complete menu owner renumbers eight pooled floating-point
constants. Their complete initializers and consuming operands identify
these correspondences. The page-frame centisecond reference still
belongs to a differing function.

| VC++ 4.2 symbol | Original VA |
| --- | --- |
| `$T28479` | `0x479110` |
| `$T28481` | `0x479128` |
| `$T28480` | `0x479140` |
| `$T28652` | `0x479278` |
| `$T28654` | `0x479280` |
| `$T28602` | `0x4793a8` |
| `$T28603` | `0x4793c0` |
| `$T28517` | `0x479200` |
