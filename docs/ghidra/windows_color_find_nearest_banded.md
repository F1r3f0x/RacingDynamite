# Windows Color: Color_FindNearestColorBanded (0x004026C0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004026C0`
- **Relative Virtual Address (RVA)**: `0x26C0`
- **Byte Size**: `328` bytes
- **FPO Record**: `(328, 6, 3, 5143)` -> 328 bytes, 6 locals (24 bytes), 3 parameters (12 bytes), flags 0x1417 (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `7f61cf17ef1a46aab8ce6e9eaef5fb8b375f3a02c14c82f96ef694fa6384c5e8`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_FindNearestColorBanded` (`0x004026C0`) is an accelerated nearest-neighbor palette color matching routine designed for real-time rendering.
Instead of evaluating Euclidean distance across all 256 palette entries (768 bytes), it prunes the candidate search space using the precomputed brightness bands and chromaticity tables populated by `Color_ClassifyPaletteBands` (`0x004024E0`):

1. **Brightness Band Partitioning**:
   Calculates the target RGB sum `sum = r + g + b`.
   Derives the brightness band `band = ((sum >> 1) + (sum >> 2)) >> 6` (clamped only above `3`; negative values remain unguarded).
   Inspects only candidates present in `g_paletteBands[band]`.

2. **Chromaticity Window Pruning**:
   Calculates target red chromaticity `target_chroma = (sum == 0) ? 85 : (r * 255) / sum`.
   Establishes an acceptance window `[chroma_min, chroma_max]` where `chroma_max = target_chroma + 20` and `chroma_min = (target_chroma >= 20) ? target_chroma - 20 : 0`.
   Only candidate palette indices with `cand_chroma > chroma_min && cand_chroma < chroma_max` are evaluated.

3. **Hierarchical Early Distance Rejection**:
   Uses `g_tableOfSquares` to evaluate component differences `(r - pal_r)^2`, `(g - pal_g)^2`, and `(b - pal_b)^2` with early rejection after each channel if the running sum exceeds `best_dist`.

4. **Quality Threshold & Exhaustive Fallback**:
   If the best distance found within the banded search is `<= 0x800` (2048), `Color_FindNearestColorBanded` returns the matched index immediately.
   If the best distance exceeds `0x800` (or if no candidates satisfied the chromaticity window), it falls back to full exhaustive search via `Color_FindNearestColor` (`0x004028A0`).

### Disassembly Analysis

```x86
0x004026c0: mov eax, dword ptr [esp + 4]   ; eax = target_rgb
0x004026c4: sub esp, 0x18                  ; 24 bytes stack frame (6 locals)
0x004026c7: push ebx                       ; preserve EBX, ESI, EDI, EBP
0x004026c8: mov ecx, dword ptr [eax + 4]   ; ecx = target_rgb[1] (g)
0x004026cb: push esi
0x004026cc: mov edx, dword ptr [eax + 8]   ; edx = target_rgb[2] (b)
0x004026cf: mov dword ptr [esp + 0x18], ecx; local_g = g
0x004026d3: push edi
0x004026d4: push ebp
0x004026d5: mov ecx, dword ptr [eax]       ; ecx = target_rgb[0] (r)
0x004026d7: mov eax, 0x55                  ; default chroma = 85 (0x55)
0x004026dc: mov dword ptr [esp + 0x24], edx; local_b = b
0x004026e0: mov dword ptr [esp + 0x14], ecx; local_r = r
0x004026e4: mov ecx, dword ptr [esp + 0x20]; ecx = local_g
0x004026e8: add ecx, edx                   ; ecx = g + b
0x004026ea: mov esi, dword ptr [esp + 0x14]; esi = r
0x004026ee: add esi, ecx                   ; esi = r + g + b (sum)
0x004026f0: je 0x402702                    ; if (sum == 0) skip chroma calc
0x004026f2: mov eax, dword ptr [esp + 0x14]; eax = r
0x004026f6: mov ecx, dword ptr [esp + 0x14]; ecx = r
0x004026fa: shl eax, 8                     ; eax = r * 256
0x004026fd: sub eax, ecx                   ; eax = r * 255
0x004026ff: cdq
0x00402700: idiv esi                       ; target_chroma = (r * 255) / sum
0x00402702: lea ecx, [eax + 0x14]          ; chroma_max = target_chroma + 20
0x00402705: cmp eax, 0x14
0x00402708: mov dword ptr [esp + 0x18], ecx
0x0040270c: jge 0x402718
0x0040270e: mov dword ptr [esp + 0x1c], 0  ; chroma_min = 0 (clamped)
0x00402716: jmp 0x40271f
0x00402718: sub eax, 0x14                  ; chroma_min = target_chroma - 20
0x0040271b: mov dword ptr [esp + 0x1c], eax
0x0040271f: sar esi, 1                     ; sum / 2
0x00402721: mov eax, esi
0x00402723: sar eax, 1                     ; sum / 4
0x00402725: add esi, eax                   ; (sum / 2) + (sum / 4)
0x00402727: sar esi, 6                     ; band = ((sum / 2) + (sum / 4)) >> 6
0x0040272a: cmp esi, 3
0x0040272d: jle 0x402734
0x0040272f: mov esi, 3                     ; clamp band to 3
0x00402734: shl esi, 0xa                   ; band * 1024
0x00402737: add esi, 0x4bcd60              ; cand_ptr = &g_paletteBands[band][0]
0x0040273d: mov dword ptr [esp + 0x10], 0x7f000000 ; best_dist = 0x7F000000
0x00402745: cmp dword ptr [esi], -1        ; if (*cand_ptr <= -1) band empty
0x00402748: mov eax, dword ptr [esp + 0x18]
0x0040274c: jle 0x4027dd                   ; jump to fallback check
0x00402752: mov edx, dword ptr [esi]       ; edx = candidate idx
0x00402754: mov ebx, dword ptr [esp + 0x1c]; ebx = chroma_min
0x00402758: mov ecx, dword ptr [edx*4 + 0x4be160] ; cand_chroma = g_paletteChromaticityRed[idx]
0x0040275f: cmp ebx, ecx
0x00402761: jge 0x4027ce                   ; if (chroma_min >= cand_chroma) next
0x00402763: mov ebx, dword ptr [esp + 0x18]; ebx = chroma_max
0x00402767: cmp ebx, ecx
0x00402769: jle 0x4027ce                   ; if (chroma_max <= cand_chroma) next
0x0040276b: lea edi, [edx + edx*2]         ; edi = idx * 3
0x0040276e: mov ebx, dword ptr [esp + 0x14]; ebx = r
0x00402772: add edi, dword ptr [esp + 0x30]; edi = &palette[idx * 3]
0x00402776: xor ecx, ecx
0x00402778: mov ebp, dword ptr [0x47c67c]  ; ebp = g_tableOfSquares
0x0040277e: mov cl, byte ptr [edi]         ; cl = pal[0] (r)
0x00402780: sub ebx, ecx                   ; dr = r - pal[0]
0x00402782: mov ecx, dword ptr [esp + 0x10]; ecx = best_dist
0x00402786: mov ebx, dword ptr [ebp + ebx*4]; dist = g_tableOfSquares[dr]
0x0040278a: cmp ecx, ebx                   ; if (best_dist <= dist) next
0x0040278c: jle 0x4027ce
0x0040278e: mov ebp, dword ptr [esp + 0x20]; ebp = g
0x00402792: xor ecx, ecx
0x00402794: mov cl, byte ptr [edi + 1]     ; cl = pal[1] (g)
0x00402797: sub ebp, ecx                   ; dg = g - pal[1]
0x00402799: mov ecx, dword ptr [0x47c67c]
0x0040279f: add ebx, dword ptr [ecx + ebp*4]; dist += g_tableOfSquares[dg]
0x004027a2: mov ecx, dword ptr [esp + 0x10]; ecx = best_dist
0x004027a6: cmp ecx, ebx                   ; if (best_dist <= dist) next
0x004027a8: jle 0x4027ce
0x004027aa: mov ebp, dword ptr [esp + 0x24]; ebp = b
0x004027ae: xor ecx, ecx
0x004027b0: mov cl, byte ptr [edi + 2]     ; cl = pal[2] (b)
0x004027b3: mov edi, dword ptr [0x47c67c]
0x004027b9: sub ebp, ecx                   ; db = b - pal[2]
0x004027bb: mov ecx, dword ptr [edi + ebp*4]
0x004027be: mov ebp, dword ptr [esp + 0x10]
0x004027c2: add ebx, ecx                   ; dist += g_tableOfSquares[db]
0x004027c4: cmp ebp, ebx                   ; if (best_dist <= dist) next
0x004027c6: jle 0x4027ce
0x004027c8: mov eax, edx                   ; best_index = idx
0x004027ca: mov dword ptr [esp + 0x10], ebx; best_dist = dist
0x004027ce: mov ecx, dword ptr [esi + 4]   ; advance cand_ptr
0x004027d1: add esi, 4
0x004027d4: cmp ecx, -1
0x004027d7: jg 0x402752                    ; while (*cand_ptr > -1)
0x004027dd: mov ecx, dword ptr [esp + 0x10]; ecx = best_dist
0x004027e1: cmp ecx, 0x800                 ; if (best_dist <= 0x800)
0x004027e7: jle 0x402800                   ;   return best_index
0x004027e9: mov eax, dword ptr [esp + 0x34]; pass-through args
0x004027ed: mov ecx, dword ptr [esp + 0x30]
0x004027f1: mov edx, dword ptr [esp + 0x2c]
0x004027f5: push eax
0x004027f6: push ecx
0x004027f7: push edx
0x004027f8: call 0x4028a0                  ; Color_FindNearestColor(target_rgb, palette)
0x004027fd: add esp, 0xc
0x00402800: pop ebp
0x00402801: pop edi
0x00402802: pop esi
0x00402803: pop ebx
0x00402804: add esp, 0x18
0x00402807: ret
```

## Validation Strategy

1. **Compiler & ABI**:
   - C89, `__cdecl`, i686.
   - Preserves EBX, ESI, EDI, EBP.
   - Callees: `Color_FindNearestColor` (`0x004028A0`).
   - Globals: `g_paletteBands` (`0x004BCD60`), `g_paletteChromaticityRed` (`0x004BE160`), `g_tableOfSquares` (`0x0047C67C`).

2. **Differential Emulation**:
   - Random palette and target RGB test cases comparing `Color_FindNearestColorBanded` between authentic `IGN_WIN.EXE` and `color_validation.dll`.
   - Verified across both fast-path matches (`dist <= 0x800`) and fallback cases (`dist > 0x800`).
   - Edge cases: all-black palette (`sum == 0`), empty brightness band, single-entry band, boundary distances.

Current reconstruction: [banded-search matching](windows_color_banded_search_matching.md) records the complete328-byte assembly exception, typed56-byte observed frame, conditional third caller-word read/forwarding, strict comparisons and bounded actual-component/native checks. The public header still has two named inputs; the original source declaration of the third observed word is unknown. The historical validation strategy above does not certify the current source or exact executable equality.
