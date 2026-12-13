# Windows Color: Color_GenerateTransparencyTable (0x00402940)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402940`
- **Relative Virtual Address (RVA)**: `0x2940`
- **Byte Size**: `45` bytes
- **FPO Record**: `(45, 0, 1, 261)` -> 45 bytes, 0 locals, 1 parameter (4 bytes), flags 0x0105 (preserves EBX)
- **SHA-256 Digest**: `b0067a50ab37b05f40249872c0edae15113ac4d20b3c3325d44aea54f6f53496`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_GenerateTransparencyTable` (`0x00402940`) initializes a 65,536-byte (256x256) transparency / identity lookup table.
It is invoked from `0x0041B445` during Lisa3D rasterizer initialization (`0x0041B400`) after allocating 128 KB via `Mem_Alloc` and aligning the buffer pointer `g_pLisaTransparencyLUT` (VA `0x00563CF8`) to a 64 KB boundary.

For every destination pixel index `dst` in 0..255 and source pixel index `src` in 0..255:
`table[dst + src * 256] = (src != 0) ? src : dst`

When rendering indexed 256-color sprites or textured primitives:
- Source index 0 is transparent (the destination background pixel `dst` is preserved).
- Source indices 1..255 are opaque (the source foreground pixel `src` replaces the destination).

### Disassembly Analysis

```x86
0x00402940: mov ecx, dword ptr [esp+4] ; ecx = table pointer
0x00402944: push ebx                   ; save callee-saved register EBX
0x00402945: xor ebx, ebx               ; ebx = 0 (outer loop counter: dst)
; outer loop:
0x00402947: xor edx, edx               ; edx = 0 (inner loop counter: src)
0x00402949: lea eax, [ebx+ecx]         ; eax = &table[dst]
; inner loop:
0x0040294c: test edx, edx              ; test if src == 0
0x0040294e: mov byte ptr [eax], bl     ; [eax] = dst
0x00402950: je 0x402954                ; if src == 0, skip overwrite
0x00402952: mov byte ptr [eax], dl     ; if src != 0, write src
0x00402954: add eax, 0x100             ; eax += 256 (advance to next row: table[dst + src * 256])
0x00402959: inc edx                    ; src++
0x0040295a: cmp edx, 0x100             ; src < 256?
0x00402960: jl 0x40294c                ; loop inner
0x00402962: inc ebx                    ; dst++
0x00402963: cmp ebx, 0x100             ; dst < 256?
0x00402969: jl 0x402947                ; loop outer
0x0040296b: pop ebx                    ; restore EBX
0x0040296c: ret                        ; return
```

### Signature & Calling Convention

```c
void Color_GenerateTransparencyTable(uint8_t *table);
```

- **Calling Convention**: `__cdecl`
- **Parameter**: `table` pointer to 65,536-byte buffer (`uint8_t *`).
- **Return Value**: `void`.
