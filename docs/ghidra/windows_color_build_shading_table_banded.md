# Windows Color: Color_BuildShadingTableBanded (0x004023B0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004023B0`
- **Relative Virtual Address (RVA)**: `0x23B0`
- **Byte Size**: `155` bytes
- **FPO Record**: `(155, 5, 7, 5131)` -> 155 bytes, 5 locals (20 bytes), 7 parameters (28 bytes), flags 0x140B (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `4e14a47c56ec450850a6a8aa58d6f7ba3d2b995c9552d418085061a7b8a87fbb`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_BuildShadingTableBanded` (`0x004023B0`) generates a 2D color shading matrix mapping pairs of colors from `palette1` (`count1` entries) and `palette2` (`count2` entries) to closest palette indices in `target_palette`.
Unlike `Color_BuildShadingTableExact` (`0x00402320`), it utilizes banded and chromaticity-accelerated candidate pruning via `Color_FindNearestColorBanded` (`0x004026C0`):

1. **Precomputation & Initialization**:
   - Calls `Color_ClassifyPaletteBands(target_palette)` (`0x004024E0`) to partition `target_palette` into 4 brightness bands and precompute red chromaticity coordinates.
   - Calls `Color_InitTableOfSquares()` (`0x00402260`) to initialize Euclidean distance square lookup tables.
2. **Dimension Evaluation**:
   - Evaluates `count2` as signed 16-bit integer `row_count`. If `row_count <= 0`, exits immediately.
3. **2D Shading Traversal**:
   - Outer loop iterates over rows `row` from `0` to `row_count - 1` (sampling `palette2[row * 3]`).
   - Inner loop iterates over columns `col` from `0` to `count1 - 1` (sampling `palette1[col * 3]`).
   - For each pair:
     - Computes intermediate midpoint color:
       `Color_AverageRGBPair(&palette1[col * 3], &palette2[row * 3], out_rgb)`
     - Queries accelerated banded matcher:
       `idx = Color_FindNearestColorBanded(out_rgb, target_palette)`
     - Writes to column-major destination offset:
       `table[row + col * row_count] = (uint8_t)idx`

### Disassembly Analysis

```x86
0x004023b0: mov eax, dword ptr [esp + 0x18] ; eax = target_palette (Param 5)
0x004023b4: sub esp, 0x14                  ; 20 bytes stack frame (5 locals)
0x004023b7: push ebx                       ; preserve EBX, ESI, EDI, EBP
0x004023b8: push esi
0x004023b9: push edi
0x004023ba: push ebp
0x004023bb: push eax                       ; push target_palette
0x004023bc: call 0x4024e0                  ; Color_ClassifyPaletteBands(target_palette)
0x004023c1: add esp, 4
0x004023c4: call 0x402260                  ; Color_InitTableOfSquares()
0x004023c9: mov dword ptr [esp + 0x10], 0  ; row = 0
0x004023d1: mov ax, word ptr [esp + 0x34]  ; ax = (int16_t)count2
0x004023d6: test ax, ax
0x004023d9: jle 0x402443                   ; if (row_count <= 0) return
0x004023db: movsx edi, ax                  ; edi = (int32_t)row_count (stride)
0x004023de: mov esi, dword ptr [esp + 0x30]; esi = palette2
0x004023e2: mov eax, dword ptr [esp + 0x2c]; eax = count1
0x004023e6: test eax, eax
0x004023e8: jle 0x402433                   ; if (count1 <= 0) skip inner loop
0x004023ea: mov ebx, dword ptr [esp + 0x38]; ebx = table
0x004023ee: mov ebp, dword ptr [esp + 0x28]; ebp = palette1
0x004023f2: add ebx, dword ptr [esp + 0x10]; ebx = &table[row]
0x004023f6: mov dword ptr [esp + 0x14], eax; count1_rem = count1
; Inner loop:
0x004023fa: lea eax, [esp + 0x18]
0x004023fe: push eax                       ; &out_rgb
0x004023ff: push esi                       ; &palette2[row * 3]
0x00402400: push ebp                       ; &palette1[col * 3]
0x00402401: call 0x402810                  ; Color_AverageRGBPair(p1, p2, out_rgb)
0x00402406: mov eax, dword ptr [esp + 0x4c]; pass-through dummy arg
0x0040240a: mov ecx, dword ptr [esp + 0x48]; target_palette
0x0040240e: lea edx, [esp + 0x24]          ; &out_rgb
0x00402412: add esp, 0xc
0x00402415: add ebp, 3                     ; p1 += 3
0x00402418: nop
0x00402419: push eax
0x0040241a: push ecx                       ; target_palette
0x0040241b: push edx                       ; &out_rgb
0x0040241c: call 0x4026c0                  ; Color_FindNearestColorBanded(out_rgb, target_palette)
0x00402421: mov ecx, dword ptr [esp + 0x20]; count1_rem
0x00402425: add esp, 0xc
0x00402428: mov byte ptr [ebx], al         ; *table_ptr = (uint8_t)idx
0x0040242a: add ebx, edi                   ; table_ptr += row_count
0x0040242c: dec ecx                        ; count1_rem--
0x0040242d: mov dword ptr [esp + 0x14], ecx
0x00402431: jne 0x4023fa
; End inner loop:
0x00402433: add esi, 3                     ; p2 += 3
0x00402436: mov eax, dword ptr [esp + 0x10]; row
0x0040243a: inc eax                        ; row++
0x0040243b: mov dword ptr [esp + 0x10], eax
0x0040243f: cmp eax, edi
0x00402441: jl 0x4023e2                    ; while (row < row_count)
; Epilogue:
0x00402443: pop ebp
0x00402444: pop edi
0x00402445: pop esi
0x00402446: pop ebx
0x00402447: add esp, 0x14
0x0040244a: ret
```

## Validation Strategy

1. **Compiler & ABI**:
   - C89, `__cdecl`, i686.
   - Preserves EBX, ESI, EDI, EBP.
   - Callees: `Color_ClassifyPaletteBands` (`0x004024E0`), `Color_InitTableOfSquares` (`0x00402260`), `Color_AverageRGBPair` (`0x00402810`), `Color_FindNearestColorBanded` (`0x004026C0`).

2. **Differential Emulation**:
   - Differential Unicorn validation comparing output buffers against authentic `IGN_WIN.EXE` across random palettes and dimensions.
   - Verifies handling of edge cases (`count2 <= 0`, `count1 <= 0`).

The [reviewed C port](../ports/color-builders.md) documents the seven-slot call, signed low-word stride, live search arguments and native fixture coverage.
