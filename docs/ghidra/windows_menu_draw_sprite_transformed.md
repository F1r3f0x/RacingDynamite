# Windows Menu: Menu_DrawSpriteTransformed (0x0040B7D0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x0040B7D0`
- **Relative Virtual Address (RVA)**: `0x0B7D0`
- **Byte Size**: `66` bytes
- **FPO Record**: `(66, 5, 5, 7)` -> 66 bytes, 5 locals (20 bytes for `Point2D pos` and `GfxSpriteTransform transform`), 5 parameters (`GfxSpriteHandle *handle, int32_t x, int32_t y, float scale, float angle_radians`), 0 saved registers, FPO frame without base pointer.
- **SHA-256 Digest**: `e5e4b8db898975d579fda140ce1765d88ec3cd8d25f72a770e2052fa34f869a8`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawSpriteTransformed` is the authentic menu transformed sprite rendering helper in `IGN_WIN.EXE`. It converts integer pixel screen coordinates `(x, y)` to 8.8 fixed-point coordinate format in a stack-local `Point2D` structure, packages the floating-point `scale` and `angle_radians` transformation parameters into a stack-local `GfxSpriteTransform` structure, and dispatches the request to `Gfx_DrawDispatch` (`0x00456D20`).

### Assembly Analysis

```assembly
0x0040B7D0: 8b 44 24 08          mov      eax, dword ptr [esp + 8]      ; eax = x
0x0040B7D4: 83 ec 14             sub      esp, 0x14                     ; allocate 20 bytes (Point2D pos + GfxSpriteTransform transform + padding)
0x0040B7D7: c1 e0 08             shl      eax, 8                        ; x << 8 (convert to 8.8 fixed-point)
0x0040B7DA: 90                   nop                                    ; compiler alignment
0x0040B7DB: 8b 54 24 28          mov      edx, dword ptr [esp + 0x28]   ; edx = angle_radians
0x0040B7DF: 8b 4c 24 24          mov      ecx, dword ptr [esp + 0x24]   ; ecx = scale
0x0040B7E3: 89 44 24 08          mov      dword ptr [esp + 8], eax      ; pos.x = x << 8
0x0040B7E7: 89 4c 24 00          mov      dword ptr [esp], ecx          ; transform.scale = scale
0x0040B7EB: 8b 44 24 20          mov      eax, dword ptr [esp + 0x20]   ; eax = y
0x0040B7EF: 8d 4c 24 00          lea      ecx, [esp]                    ; ecx = &transform
0x0040B7F3: c1 e0 08             shl      eax, 8                        ; y << 8 (convert to 8.8 fixed-point)
0x0040B7F6: 51                   push     ecx                           ; arg 3: &transform
0x0040B7F7: 89 44 24 10          mov      dword ptr [esp + 0x10], eax   ; pos.y = y << 8
0x0040B7FB: 89 54 24 08          mov      dword ptr [esp + 8], edx      ; transform.angle_radians = angle_radians
0x0040B7FF: 8d 44 24 0c          lea      eax, [esp + 0xc]              ; eax = &pos
0x0040B803: 8b 54 24 1c          mov      edx, dword ptr [esp + 0x1c]   ; edx = handle
0x0040B807: 50                   push     eax                           ; arg 2: &pos
0x0040B808: 52                   push     edx                           ; arg 1: handle
0x0040B809: e8 12 b5 04 00       call     0x456d20                      ; Gfx_DrawDispatch(handle, &pos, &transform)
0x0040B80E: 83 c4 20             add      esp, 0x20                     ; clean stack (20 bytes locals + 12 bytes args)
0x0040B811: c3                   ret                                    ; return
```

### Operation Flow

1. Accepts `GfxSpriteHandle *handle`, integer pixel coordinates `(x, y)`, and transformation parameters `(scale, angle_radians)`.
2. Allocates stack storage for `Point2D pos` and `GfxSpriteTransform transform`.
3. Converts integer pixel coordinates to 8.8 fixed-point:
   - `pos.x = x << 8`
   - `pos.y = y << 8`
4. Initializes transform attributes:
   - `transform.scale = scale`
   - `transform.angle_radians = angle_radians`
5. Invokes `Gfx_DrawDispatch(handle, &pos, &transform)` to render the rotated and scaled sprite.
6. Restores stack and returns.
