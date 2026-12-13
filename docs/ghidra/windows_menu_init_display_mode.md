# Windows Menu: Menu_InitDisplayMode (0x00403B10)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403B10`
- **Relative Virtual Address (RVA)**: `0x3B10`
- **Byte Size**: `165` bytes
- **FPO Record**: `(165, 0, 0, 0)` -> 165 bytes, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `efdd4244ca3bf86e60fd07e02db113509731db7837b1bb1dcf1db82e6aa56ca1`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_InitDisplayMode` (`0x00403B10`) is the menu display and camera configuration routine. It synchronizes the primary DirectDraw display mode with the resolution selected in `g_menuResolutionMode` (`0x004BE730`), reconstructs surfaces via `Gfx_Rebuild()` (`0x00456BE0`), and configures the menu 3D camera viewport and aspect ratio.

When `g_menuSkipInitPresentation` (`0x004BE65C`) is 0, the routine performs an initial presentation sequence before the mode rebuild:
1. Applies the menu palette (`g_menuPaletteData` at `0x004BEB38`) via `Gfx_SetPaletteNative` (`0x00456C40`).
2. Ticks menu audio processing via `Menu_UpdateAudio()` (`0x00403E70`).
3. Clears the native primary type-1 surface (`0x0050E688`) via `Gfx_ClearSurfaceNative` (`0x00456BB0`).
4. Flips/presents the cleared surface via `Gfx_PresentSurfaceNative` (`0x00456C90`).

When `g_menuSkipInitPresentation` is 1 (as set during initial menu entry or video mode switches), this initial presentation cycle is bypassed. In both paths, `g_menuSkipInitPresentation` is reset to 0 upon completion.

### Disassembly

```x86asm
00403B10  mov    eax, dword ptr [0x004BE65C] ; g_menuSkipInitPresentation
00403B15  test   eax, eax
00403B17  jne    0x00403B46
00403B19  mov    eax, dword ptr [0x004BEB38] ; g_menuPaletteData
00403B1E  push   eax
00403B1F  call   0x00456C40                 ; Gfx_SetPaletteNative
00403B24  add    esp, 4
00403B27  call   0x00403E70                 ; Menu_UpdateAudio()
00403B2C  push   0x0050E688                 ; &g_nativeType1Surfaces[0]
00403B31  call   0x00456BB0                 ; Gfx_ClearSurfaceNative
00403B36  add    esp, 4
00403B39  push   0x0050E688                 ; &g_nativeType1Surfaces[0]
00403B3E  call   0x00456C90                 ; Gfx_PresentSurfaceNative
00403B43  add    esp, 4
00403B46  mov    dword ptr [0x004BA6E8], 8   ; g_nativeSurfaceBitDepth = 8
00403B50  mov    eax, dword ptr [0x004BE730] ; g_menuResolutionMode
00403B55  shl    eax, 3
00403B58  mov    dword ptr [0x004BA6EC], 1   ; g_nativeBackbufferCount = 1
00403B62  mov    ecx, dword ptr [eax+0x0047DC30] ; g_screenResolutions[mode].width
00403B68  mov    edx, dword ptr [eax+0x0047DC34] ; g_screenResolutions[mode].height
00403B6E  mov    dword ptr [0x004BA6E0], ecx ; g_nativeSurfaceWidth
00403B74  mov    dword ptr [0x004BA6E4], edx ; g_nativeSurfaceHeight
00403B7A  call   0x00456BE0                 ; Gfx_Rebuild()
00403B7F  mov    ecx, dword ptr [0x004BE730] ; g_menuResolutionMode
00403B85  mov    eax, dword ptr [ecx*8+0x0047DC30] ; width
00403B8C  cdq
00403B8D  sub    eax, edx
00403B8F  mov    edx, dword ptr [0x004BE818] ; g_menuCameraObject
00403B95  sar    eax, 1                     ; width / 2
00403B97  mov    dword ptr [edx+0x9C], eax   ; camera->fov_x = width / 2
00403B9D  xor    eax, eax
00403B9F  mov    ecx, dword ptr [0x004BE818] ; g_menuCameraObject
00403BA5  mov    dword ptr [ecx+0x30], eax   ; camera->zoom (low 32 bits = 0)
00403BA8  mov    dword ptr [ecx+0x34], 0x3FF00000 ; camera->zoom (high 32 bits = 0x3FF00000, 1.0 double)
00403BAF  mov    dword ptr [0x004BE65C], eax ; g_menuSkipInitPresentation = 0
00403BB4  ret
```

### Behavior

1. Checks `g_menuSkipInitPresentation` (`0x004BE65C`). If 0:
   - Sets DirectDraw hardware palette from `g_menuPaletteData` (`0x004BEB38`).
   - Calls `Menu_UpdateAudio()` (`0x00403E70`) to advance music/ambient sound streams.
   - Clears surface 0 (`&g_nativeType1Surfaces[0]`).
   - Flips/presents surface 0.
2. Updates native surface parameters:
   - `g_nativeSurfaceBitDepth = 8`
   - `g_nativeBackbufferCount = 1`
   - `g_nativeSurfaceWidth = g_screenResolutions[g_menuResolutionMode].width`
   - `g_nativeSurfaceHeight = g_screenResolutions[g_menuResolutionMode].height`
3. Calls `Gfx_Rebuild()` (`0x00456BE0`) to recreate DirectDraw surfaces to the target mode.
4. Configures `g_menuCameraObject` (`0x004BE818`):
   - `camera->fov_x = width / 2`
   - `camera->zoom = 1.0` (IEEE 754 64-bit double)
5. Clears `g_menuSkipInitPresentation = 0`.

### Signature

```c
void Menu_InitDisplayMode(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `void`
