# Windows Color: Color_GenerateTransparencyTable (0x00402940)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402940`
- **Relative Virtual Address (RVA)**: `0x2940`
- **Byte Size**: `45` bytes
- **FPO Record**: `(45, 0, 1, 261)` -> 45 bytes, 0 locals, 1 parameter (4 bytes), flags 0x0105 (preserves EBX)
- **SHA-256 Digest**: `b0067a50ab37b05f40249872c0edae15113ac4d20b3c3325d44aea54f6f53496`
- **Historical assembly classification**: `EXACT`

## Architecture & Subsystem Role

`Color_GenerateTransparencyTable` (`0x00402940`) initializes a 65,536-byte (256x256) transparency / identity lookup table.
The race initializer at `0x0041B400` allocates 128 KiB through `Mem_Calloc`, updates the race allocation counter, and aligns the working pointer at `0x00563CF8` to 64 KiB. It calls the generator from `0x0041B445` and then publishes the transparency pointer at `0x0063C5B4` and the existing shade pointer at `0x0063C5F4`. [Race initializer disassembly](windows_race_init_transparency_table.md)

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

## Reviewed C behavior

The generator iterates over destination indices first. At each entry it stores the destination byte, then overwrites it with the source byte when the source is nonzero. A complete call makes 130,816 byte stores. The intermediate store matters to the observed write order even though the final table can be calculated with a single store per entry. [C implementation](../../decomp/src/color.c)

The differential trace covers two complete tables, two partially mapped tables, and three race initialization runs with different alignment offsets. It checks final memory, byte-store order, cdecl preservation on return, and the first unmapped write in the guarded fixtures. The emulated race caller uses the authenticated instructions with a synthetic successful allocation. It checks the allocation request, accounting and pointer publication around the table stores. A control writes the wrong source byte. A second control omits the intermediate stores and produces the same final memory while changing the trace. [Differential fixtures](../../tests/color_transparency/contract.py) · [Reviewed verdict](../../tracking/behavior/0x2940.json)

The native Wine fixture calls the linked race initializer with the real pool allocator. It checks the pool record, alignment, published pointers, every table entry, untouched bytes outside the table, and pool release. The wrong-value control fails this fixture. The evidence covers successful race allocation and guarded leaf writes. Arbitrary aliases, allocator failure, fault-time registers and flags, sprite rendering and full race execution remain outside the tested scope. [Native caller](../../tests/color_transparency/caller.c)
