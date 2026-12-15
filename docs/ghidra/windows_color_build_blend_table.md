# Windows Color: Color_BuildBlendTable (0x00402450)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402450`
- **Relative Virtual Address (RVA)**: `0x2450`
- **Byte Size**: `142` bytes
- **FPO Record**: `(142, 5, 3, 5127)` -> 142 bytes, 5 locals, 3 parameters (12 bytes), flags 0x1407 (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `67ce006733796703862100d8adfcaf057717988b20ef37ec2661c48305569dff`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_BuildBlendTable` (`0x00402450`) synthesizes a 256x256 (65,536-byte) color blending lookup matrix given a 256-color palette (768 bytes) and an alpha blending parameter `alpha` (`0..256`).
During execution:
1. Calls `Color_ClassifyPaletteBands` (`0x004024E0`) to initialize palette brightness bands and chromaticity tables.
2. Calls `Color_InitTableOfSquares` (`0x00402260`) to ensure Euclidean color distance tables are initialized.
3. Iterates through all destination colors `c2` in `0..255` and source colors `c1` in `0..255`:
   - Computes linearly blended intermediate color:
     `Color_InterpolateRGB(&palette[c1 * 3], &palette[c2 * 3], interpolated_rgb, alpha)`
   - Matches the intermediate color to the nearest palette entry:
     `table[c2 + c1 * 256] = Color_FindNearestColor(interpolated_rgb, palette)`

### Disassembly Analysis

```x86
0x00402450: sub esp, 0x14                ; allocate 20 bytes stack frame
0x00402453: push ebx                     ; save callee-saved registers
0x00402454: push esi
0x00402455: push edi
0x00402456: push ebp
0x00402457: mov edi, dword ptr [esp+0x28]; edi = palette
0x0040245b: push edi
0x0040245c: mov esi, edi                 ; esi = palette
0x0040245e: call 0x4024e0                ; Color_ClassifyPaletteBands(palette)
0x00402463: add esp, 4
0x00402466: call 0x402260                ; Color_InitTableOfSquares()
0x0040246b: mov dword ptr [esp+0x10], 0  ; outer counter c2 = 0
; outer loop:
0x00402473: mov ebp, dword ptr [esp+0x2c]; ebp = table
0x00402477: mov ebx, edi                 ; ebx = palette
0x00402479: mov dword ptr [esp+0x14], 0x100 ; inner counter c1_rem = 256
0x00402481: add ebp, dword ptr [esp+0x10]; ebp = table + c2
; inner loop:
0x00402485: mov eax, dword ptr [esp+0x30]; eax = alpha
0x00402489: lea ecx, [esp+0x18]          ; ecx = &interpolated_rgb
0x0040248d: push eax                     ; push alpha
0x0040248e: add ebp, 0x100               ; ebp += 256 (row stride)
0x00402494: push ecx                     ; push out_rgb
0x00402495: push esi                     ; push &palette[c2 * 3]
0x00402496: push ebx                     ; push &palette[c1 * 3]
0x00402497: call 0x402850                ; Color_InterpolateRGB(rgb1, rgb2, out, alpha)
0x0040249c: lea ecx, [esp+0x28]          ; ecx = &interpolated_rgb
0x004024a0: add esp, 0x10
0x004024a3: add ebx, 3                   ; advance to next palette entry (c1++)
0x004024a6: nop
0x004024a7: push edi                     ; push palette
0x004024a8: push edi                     ; push palette (dummy slot)
0x004024a9: push ecx                     ; push &interpolated_rgb
0x004024aa: call 0x4028a0                ; Color_FindNearestColor(interpolated_rgb, palette)
0x004024af: mov ecx, dword ptr [esp+0x20]; restore inner counter
0x004024b3: add esp, 0xc
0x004024b6: dec ecx                      ; c1_rem--
0x004024b7: mov byte ptr [ebp-0x100], al ; table[c2 + c1 * 256] = nearest_color
0x004024bd: mov dword ptr [esp+0x14], ecx
0x004024c1: jne 0x402485                 ; loop inner while c1_rem != 0
0x004024c3: add esi, 3                   ; advance outer palette entry (c2++)
0x004024c6: mov eax, dword ptr [esp+0x10]
0x004024ca: inc eax                      ; c2++
0x004024cb: mov dword ptr [esp+0x10], eax
0x004024cf: cmp eax, 0x100               ; c2 < 256?
0x004024d4: jl 0x402473                  ; loop outer
0x004024d6: pop ebp                      ; restore callee-saved registers
0x004024d7: pop edi
0x004024d8: pop esi
0x004024d9: pop ebx
0x004024da: add esp, 0x14
0x004024dd: ret                          ; return
```

### Signature & Calling Convention

```c
void Color_BuildBlendTable(const uint8_t *palette, uint8_t *table, int32_t alpha);
```

- **Calling Convention**: `__cdecl`
- **Parameters**:
  - `palette`: pointer to 768 unsigned bytes (256 RGB triplets).
  - `table`: pointer to 65,536-byte output matrix (`uint8_t *`).
  - `alpha`: signed blend factor as passed to interpolation. The routine accepts values outside the usual `0..256` range.
- **Return Value**: `void`.

The [reviewed C port](../ports/color-builders.md) checks full tables, the live destination and alpha slots, and call and store order.
