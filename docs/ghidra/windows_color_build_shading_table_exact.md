# Windows Color: Color_BuildShadingTableExact (0x00402320)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402320`
- **Relative Virtual Address (RVA)**: `0x2320`
- **Byte Size**: `142` bytes
- **FPO Record**: `(142, 5, 7, 5127)` -> 142 bytes, 5 locals (20 bytes), 7 parameters (28 bytes), flags 0x1407 (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `03ed03dd8b17052cf4dffaee05ecd4b2fc7b3b5dac6dc15340a396e6cff0215a`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_BuildShadingTableExact` (`0x00402320`) generates a 2D color shading matrix mapping pairs of colors from `palette1` (`count1` entries) and `palette2` (`count2` entries) to the closest matching color index in `target_palette`.
It uses exhaustive Euclidean distance searching via `Color_FindNearestColor` (`0x004028A0`):

1. **Initialization**:
   Calls `Color_InitTableOfSquares` (`0x00402260`) to verify Euclidean square distance lookup tables.
2. **Dimension Evaluation**:
   Inspects `count2` as signed 16-bit integer `row_count`. If `row_count <= 0`, exits immediately.
3. **2D Traversal**:
   - Outer loop iterates over rows `row` from `0` to `row_count - 1` (sampling `palette2[row * 3]`).
   - Inner loop iterates over columns `col` from `0` to `count1 - 1` (sampling `palette1[col * 3]`).
   - For each pair:
     - Computes intermediate midpoint color:
       `Color_AverageRGBPair(&palette1[col * 3], &palette2[row * 3], out_rgb)`
     - Finds the closest palette index in `target_palette`:
       `idx = Color_FindNearestColor(out_rgb, target_palette)`
     - Writes to column-major destination offset:
       `table[row + col * row_count] = (uint8_t)idx`

### Disassembly Analysis

```x86
0x00402320: sub esp, 0x14                  ; 20 bytes stack frame (5 locals)
0x00402323: push ebx                       ; preserve EBX, ESI, EDI, EBP
0x00402324: push esi
0x00402325: push edi
0x00402326: push ebp
0x00402327: call 0x402260                  ; Color_InitTableOfSquares()
0x0040232c: mov dword ptr [esp + 0x10], 0  ; row = 0
0x00402334: mov ax, word ptr [esp + 0x34]  ; ax = (int16_t)count2
0x00402339: test ax, ax
0x0040233c: jle 0x4023a6                   ; if (row_count <= 0) return
0x0040233e: movsx edi, ax                  ; edi = (int32_t)row_count (stride)
0x00402341: mov esi, dword ptr [esp + 0x30]; esi = palette2
0x00402345: mov eax, dword ptr [esp + 0x2c]; eax = count1
0x00402349: test eax, eax
0x0040234b: jle 0x402396                   ; if (count1 <= 0) skip inner loop
0x0040234d: mov ebx, dword ptr [esp + 0x38]; ebx = table
0x00402351: mov ebp, dword ptr [esp + 0x28]; ebp = palette1
0x00402355: add ebx, dword ptr [esp + 0x10]; ebx = &table[row]
0x00402359: mov dword ptr [esp + 0x14], eax; count1_rem = count1
; Inner loop:
0x0040235d: lea eax, [esp + 0x18]
0x00402361: push eax                       ; &out_rgb
0x00402362: push esi                       ; &palette2[row * 3]
0x00402363: push ebp                       ; &palette1[col * 3]
0x00402364: call 0x402810                  ; Color_AverageRGBPair(p1, p2, out_rgb)
0x00402369: mov eax, dword ptr [esp + 0x4c]; pass-through dummy arg
0x0040236d: mov ecx, dword ptr [esp + 0x48]; target_palette
0x00402371: lea edx, [esp + 0x24]          ; &out_rgb
0x00402375: add esp, 0xc
0x00402378: add ebp, 3                     ; p1 += 3
0x0040237b: nop
0x0040237c: push eax
0x0040237d: push ecx                       ; target_palette
0x0040237e: push edx                       ; &out_rgb
0x0040237f: call 0x4028a0                  ; Color_FindNearestColor(out_rgb, target_palette)
0x00402384: mov ecx, dword ptr [esp + 0x20]; count1_rem
0x00402388: add esp, 0xc
0x0040238b: mov byte ptr [ebx], al         ; *table_ptr = (uint8_t)idx
0x0040238d: add ebx, edi                   ; table_ptr += row_count
0x0040238f: dec ecx                        ; count1_rem--
0x00402390: mov dword ptr [esp + 0x14], ecx
0x00402394: jne 0x40235d
; End inner loop:
0x00402396: add esi, 3                     ; p2 += 3
0x00402399: mov eax, dword ptr [esp + 0x10]; row
0x0040239d: inc eax                        ; row++
0x0040239e: mov dword ptr [esp + 0x10], eax
0x004023a2: cmp eax, edi
0x004023a4: jl 0x402345                    ; while (row < row_count)
; Epilogue:
0x004023a6: pop ebp
0x004023a7: pop edi
0x004023a8: pop esi
0x004023a9: pop ebx
0x004023aa: add esp, 0x14
0x004023ad: ret
```

## Validation Strategy

1. **Compiler & ABI**:
   - C89, `__cdecl`, i686.
   - Preserves EBX, ESI, EDI, EBP.
   - Callees: `Color_InitTableOfSquares` (`0x00402260`), `Color_AverageRGBPair` (`0x00402810`), `Color_FindNearestColor` (`0x004028A0`).

2. **Differential Emulation**:
   - Compare exact matrix output in Unicorn between authentic `IGN_WIN.EXE` and `color_validation.dll`.
   - Test full 16x16 and 32x32 color matrix shading tables across randomized palettes.
   - Test edge cases: `count2 <= 0`, `count1 <= 0`.

The [reviewed C port](../ports/color-builders.md) documents the seven-slot call, signed low-word stride, live search arguments and native fixture coverage.
