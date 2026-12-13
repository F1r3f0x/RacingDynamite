# Windows Menu: Menu_DrawSprite (0x0040B7A0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x0040B7A0`
- **Relative Virtual Address (RVA)**: `0x0B7A0`
- **Byte Size**: `47` bytes
- **FPO Record**: `(47, 3, 3, 7)` -> 47 bytes, 3 locals (12 bytes for `Point2D pos` struct), 3 parameters (`GfxSpriteHandle *handle, int32_t x, int32_t y`), 0 saved registers, FPO frame without base pointer.
- **SHA-256 Digest**: `094a0402e6fd42eb01a8f09facd56898cb3415b93b615ebeceebacc61228ef3b`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawSprite` is the authentic menu sprite rendering helper in `IGN_WIN.EXE`. It bridges integer pixel screen coordinates `(x, y)` to the 8.8 fixed-point coordinate format required by the lower-level graphics rasterizer and sprite dispatch engine (`Gfx_DrawDispatch` at `0x00456D20`).

### Assembly Analysis

```assembly
0x0040B7A0: 8b 44 24 08          mov      eax, dword ptr [esp + 8]      ; eax = x
0x0040B7A4: 83 ec 0c             sub      esp, 0xc                      ; allocate Point2D local (aligned to 12 bytes)
0x0040B7A7: c1 e0 08             shl      eax, 8                        ; x << 8 (convert to 8.8 fixed-point)
0x0040B7AA: 90                   nop                                    ; compiler alignment
0x0040B7AB: 8d 4c 24 00          lea      ecx, [esp]                    ; ecx = &pos
0x0040B7AF: 6a 00                push     0                             ; arg 3: transform = NULL
0x0040B7B1: 8b 54 24 14          mov      edx, dword ptr [esp + 0x14]   ; edx = handle
0x0040B7B5: 51                   push     ecx                           ; arg 2: &pos
0x0040B7B6: 89 44 24 08          mov      dword ptr [esp + 8], eax      ; pos.x = x << 8
0x0040B7BA: 52                   push     edx                           ; arg 1: handle
0x0040B7BB: 8b 44 24 24          mov      eax, dword ptr [esp + 0x24]   ; eax = y
0x0040B7BF: c1 e0 08             shl      eax, 8                        ; y << 8 (convert to 8.8 fixed-point)
0x0040B7C2: 89 44 24 10          mov      dword ptr [esp + 0x10], eax   ; pos.y = y << 8
0x0040B7C6: e8 55 b5 04 00       call     0x456d20                      ; Gfx_DrawDispatch(handle, &pos, NULL)
0x0040B7CB: 83 c4 18             add      esp, 0x18                     ; clean stack (12 bytes locals + 12 bytes args)
0x0040B7CE: c3                   ret                                    ; return
```

### Operation Flow

1. Accepts `GfxSpriteHandle *handle`, integer pixel coordinate `x`, and integer pixel coordinate `y`.
2. Allocates a stack-local `Point2D pos` structure.
3. Converts integer pixel coordinates to 8.8 fixed-point coordinates:
   - `pos.x = x << 8`
   - `pos.y = y << 8`
4. Calls `Gfx_DrawDispatch(handle, &pos, NULL)` to queue or rasterize the sprite at the target location without rotation or scaling.
5. Cleans up stack and returns.
