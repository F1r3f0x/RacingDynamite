# Windows Menu: Menu_UpdateAudio (0x00403E70)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00403E70`
- **Relative Virtual Address (RVA)**: `0x3E70`
- **Byte Size**: `15` bytes
- **FPO Record**: `(15, 0, 0, 0)` -> 15 bytes, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `afcce4a13fb40ceb5f63564aba5fc03d42b14e2e25f69820995b2cba5c6f5a70`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_UpdateAudio` (`0x00403E70`) is the menu audio update dispatcher. It is called periodically during menu rendering and state transitions to advance the audio playback and mixer subsystem when menu audio is enabled.

In authentic `IGN_WIN.EXE`:
```x86asm
00403E70  mov  eax, dword ptr [0x004BE874] ; g_menuAudioEnabled
00403E75  test eax, eax
00403E77  je   0x00403E7E
00403E79  jmp  0x00457890                 ; Audio_MixCallback
00403E7E  ret
```

### Behavior

1. Evaluates global flag `g_menuAudioEnabled` at `0x004BE874`.
2. If `g_menuAudioEnabled != 0`, performs a tail jump to `Audio_MixCallback` (`0x00457890`) and returns its result.
3. If `g_menuAudioEnabled == 0`, immediately returns `0` (`eax == 0`).

### Signature

```c
int32_t Menu_UpdateAudio(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `int32_t` (0 if menu audio disabled, or return value of `Audio_MixCallback`)
