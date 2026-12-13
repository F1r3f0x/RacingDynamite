# Windows Menu: Menu_FlipScreen (0x00403DA0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403DA0`
- **Relative Virtual Address (RVA)**: `0x3DA0`
- **Byte Size**: `68` bytes
- **FPO Record**: `(68, 0, 0, 0)` -> 68 bytes, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `9a32c015a03b34d652eee9ddec6d993283b290852a8432df005fb828b254cee4`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_FlipScreen` (`0x00403DA0`) is the menu frame presentation routine. At the conclusion of each menu rendering tick, it updates background audio mixing, copies the software menu framebuffer to the native DirectDraw primary/backbuffer surface, and triggers page presentation.

### Disassembly

```x86asm
00403DA0  call  0x00403E70                 ; Menu_UpdateAudio()
00403DA5  mov   eax, dword ptr [0x004BE730] ; g_menuResolutionMode
00403DAA  push  0                          ; destination_y = 0
00403DAC  push  0                          ; destination_x = 0
00403DAE  push  0x0050E688                 ; &g_nativeType1Surfaces[0]
00403DB3  mov   ecx, dword ptr [eax*8+0x0047DC30] ; width
00403DBA  mov   edx, dword ptr [eax*8+0x0047DC34] ; height
00403DC1  push  edx                        ; height
00403DC2  mov   eax, dword ptr [0x004BE840] ; pixels = g_menuFrameBuffer
00403DC7  push  ecx                        ; width
00403DC8  push  0                          ; source_y = 0
00403DCA  push  0                          ; source_x = 0
00403DCC  push  ecx                        ; stride = width
00403DCD  push  eax                        ; pixels
00403DCE  call  0x00456B70                 ; Gfx_SurfaceCopyPixelsDispatch(...)
00403DD3  add   esp, 0x24
00403DD6  push  0x0050E688                 ; surface = &g_nativeType1Surfaces[0]
00403DDB  call  0x00456C90                 ; Gfx_PresentSurfaceNative(...)
00403DE0  add   esp, 4
00403DE3  ret
```

### Behavior

1. Calls `Menu_UpdateAudio()` (`0x00403E70`) to advance music/ambient audio processing.
2. Reads the active resolution mode index from `g_menuResolutionMode` (`0x004BE730`).
3. Indexes `g_screenResolutions[mode]` (`0x0047DC30`) to retrieve frame dimensions:
   - `width = g_screenResolutions[mode].width`
   - `height = g_screenResolutions[mode].height`
4. Calls `Gfx_SurfaceCopyPixelsDispatch` (`0x00456B70`) to blit `g_menuFrameBuffer` (`0x004BE840`) onto the primary type-1 surface (`0x0050E688`, `&g_nativeType1Surfaces[0]`) with stride equal to `width`.
5. Calls `Gfx_PresentSurfaceNative` (`0x00456C90`) to present the updated surface.

### Signature

```c
void Menu_FlipScreen(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `void`
