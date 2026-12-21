# Windows Menu: Menu_ToggleScreenModeCallback (0x00404610)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404610`
- **Relative Virtual Address (RVA)**: `0x4610`
- **Byte Size**: `290` bytes
- **FPO Record**: `(290, 0, 2, 514)` -> 290 bytes, 0 locals, 2 parameters (`void *item, int32_t event`), frame type FPO (2 registers saved: `ebx` and `esi`)
- **SHA-256 Digest**: `f700152c6fb9fc9e1952464ea062ee0dbeba544a3cea1323b659c706019c04ff`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_ToggleScreenModeCallback` is the authentic Windows display mode toggle and DirectDraw surface rebuild callback stored at slot 2 of the menu callback table (`0x0047DF78` in `g_menuCallbackTable` at `0x0047DF70`). It is located sequentially between `Menu_SetViewDistanceB` (`0x004045E0`) and `Menu_RestoreSettingsCallback` (`0x00404740`).

### Operation Flow

1. Calls `Network_CloseSession()` to terminate active multiplayer/network connections if open.
2. Checks whether the low byte of `event` is 6 (activation/click):
   - If `event != 6`, returns immediately.
3. If `event == 6`:
   - Sets `g_nativeIsChangingDisplayMode = 1` (`0x0049372C`).
   - Suspends sound (`Audio_SuspendSound` at `0x00457920`).
   - Shuts down native input (`Input_ShutdownNativeEntry` at `0x00455EA0`).
   - Shuts down DirectDraw surfaces (`Gfx_Shutdown` at `0x00456BF0`).
   - Destroys the native game window via Win32 `DestroyWindow(g_nativeWindow)` (`0x004C539C`).
   - Toggles fullscreen mode flag: `g_nativeFullscreen = !g_nativeFullscreen` (`0x00493728`).
   - Opens/creates new surface window (`Gfx_Open` at `0x00456BC0`).
   - Reinitializes native input devices (`Input_ReinitializeNative` at `0x00455EB0`).
   - Resumes sound processing (`Audio_ResumeSound` at `0x00457950`).
   - Clears `g_nativeIsChangingDisplayMode = 0`.
   - Calls `Network_ResetSetupDialogState()` to reset multiplayer buffers.
   - Repeats the complete teardown and reinitialization cycle a second time (toggling `g_nativeFullscreen` again), fully recycling the DirectDraw exclusive-mode cooperative level and restoring pristine display state.
   - If `g_multiplayerMode` (`0x0050F9E4`) is 3 or 4:
     - Reinitializes communication buffers via `Network_PollPlayers()`.
     - Sets `g_menuPendingMultiplayerSelection = 1` (or `2` if mode 4).
     - Clears `g_menuLobbyStage = 0`.
   - Else:
     - Sets `g_menuSettingsControl[1] = 1`.
   - Sets `g_menuSkipInitPresentation = 1` (`0x004BE65C`).
   - Reinitializes display mode and camera (`Menu_InitDisplayMode` at `0x00403B10`).
   - Applies active menu palette (`Gfx_SetPaletteNative(g_menuActivePalette)` at `0x00456C40`).
   - Resets state structures via `Menu_ResetCarPreviewState(&g_menuLobbyState)` (`0x0040CE90`).

### Annotated Disassembly

```x86asm
00404610  push   ebx
00404611  push   esi
00404612  call   0x00459E10                 ; Network_CloseSession() - multiplayer shutdown
00404617  mov    al, byte ptr [esp+0x10]    ; event parameter
0040461B  cmp    al, 6
0040461D  jne    0x0040472F                 ; exit if event != 6
00404623  mov    ebx, 1
00404628  mov    dword ptr [0x0049372C], ebx ; g_nativeIsChangingDisplayMode = 1
0040462E  call   0x00457920                 ; Audio_SuspendSound()
00404633  call   0x00455EA0                 ; Input_ShutdownNativeEntry()
00404638  call   0x00456BF0                 ; Gfx_Shutdown()
0040463D  mov    eax, dword ptr [0x004C539C] ; g_nativeWindow
00404642  mov    esi, dword ptr [0x0064C434] ; DestroyWindow
00404648  push   eax
00404649  call   esi                        ; DestroyWindow(g_nativeWindow)
0040464B  cmp    dword ptr [0x00493728], ebx ; cmp g_nativeFullscreen, 1
00404651  sbb    eax, eax
00404653  neg    eax
00404655  mov    dword ptr [0x00493728], eax ; g_nativeFullscreen = !g_nativeFullscreen
0040465A  call   0x00456BC0                 ; Gfx_Open()
0040465F  call   0x00455EB0                 ; Input_ReinitializeNative()
00404664  call   0x00457950                 ; Audio_ResumeSound()
00404669  mov    dword ptr [0x0049372C], 0   ; g_nativeIsChangingDisplayMode = 0
00404673  call   0x00459D40                 ; Network_ResetSetupDialogState()
00404678  mov    dword ptr [0x0049372C], ebx ; g_nativeIsChangingDisplayMode = 1
0040467E  call   0x00457920                 ; Audio_SuspendSound()
00404683  call   0x00455EA0                 ; Input_ShutdownNativeEntry()
00404688  call   0x00456BF0                 ; Gfx_Shutdown()
0040468D  mov    ecx, dword ptr [0x004C539C] ; g_nativeWindow
00404693  push   ecx
00404694  call   esi                        ; DestroyWindow(g_nativeWindow)
00404696  cmp    dword ptr [0x00493728], ebx ; cmp g_nativeFullscreen, 1
0040469C  sbb    eax, eax
0040469E  neg    eax
004046A0  mov    dword ptr [0x00493728], eax ; g_nativeFullscreen = !g_nativeFullscreen
004046A5  call   0x00456BC0                 ; Gfx_Open()
004046AA  call   0x00455EB0                 ; Input_ReinitializeNative()
004046AF  call   0x00457950                 ; Audio_ResumeSound()
004046B4  mov    dword ptr [0x0049372C], 0   ; g_nativeIsChangingDisplayMode = 0
004046BE  mov    ecx, dword ptr [0x0050F9E4] ; g_multiplayerMode
004046C4  cmp    ecx, 3
004046C7  je     0x004046D8
004046C9  cmp    ecx, 4
004046CC  je     0x004046D8
004046CE  mov    eax, dword ptr [0x004C50E0] ; g_menuSettingsControl
004046D3  mov    byte ptr [eax+1], bl       ; g_menuSettingsControl[1] = 1
004046D6  jmp    0x00404705
004046D8  call   0x00459E80                 ; Network_PollPlayers()
004046DD  mov    dword ptr [0x004BE634], 1   ; g_menuPendingMultiplayerSelection = 1
004046E7  mov    eax, dword ptr [0x0050F9E4]
004046EC  cmp    eax, 3
004046EF  je     0x004046FB
004046F1  mov    dword ptr [0x004BE634], 2   ; g_menuPendingMultiplayerSelection = 2
004046FB  mov    dword ptr [0x004BE718], 0   ; g_menuLobbyStage = 0
00404705  mov    dword ptr [0x004BE65C], 1   ; g_menuSkipInitPresentation = 1
0040470F  call   0x00403B10                 ; Menu_InitDisplayMode()
00404714  mov    eax, dword ptr [0x004BE5B0] ; g_menuActivePalette
00404719  push   eax
0040471A  call   0x00456C40                 ; Gfx_SetPaletteNative(g_menuActivePalette)
0040471F  add    esp, 4
00404722  push   0x004BE710                 ; &g_menuLobbyState
00404727  call   0x0040CE90                 ; Menu_ResetCarPreviewState(&g_menuLobbyState)
0040472C  add    esp, 4
0040472F  pop    esi
00404730  pop    ebx
00404731  ret
```

## Complete callback comparison

Ghidra's read-only project confirms the pointer at VA `0x47DF78` and the
table reference at `0x40958B`. The callback and table bytes agree with
independent reads of the authenticated PE. The call to close the network
session precedes the low-byte event load in AL.

With a plain narrowing cast, VC++ 4.2 compared the stack byte directly and
produced 289 bytes. Reading the existing parameter through a volatile byte
view produces the separate MOV into AL and CMP at VAs `0x404617` and
`0x40461B`. This retains the original AL value on the early return.
The complete 290-byte contribution now matches after relocation resolution.
