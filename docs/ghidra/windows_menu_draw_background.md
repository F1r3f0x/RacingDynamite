# Windows Menu: Menu_DrawBackground (0x00401190)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00401190`
- **Relative Virtual Address (RVA)**: `0x1190`
- **Byte Size**: `48` bytes
- **FPO Record**: `(48, 0, 2, 261)` -> 48 bytes, 0 locals, 2 dword parameters, 1 saved register (`esi`), flags 261
- **SHA-256 Digest**: `1f6bca41ea6d020185f5429ec6d0b32b34beaf770df1268bc2a04e15bc0e5919`
- **Fidelity**: `EXACT`

## Call Graph & Architecture Context

`Menu_DrawBackground` is the top-level driver routine for rendering the active menu UI background elements.
It sets the destination rendering target pointer and pitch globals, then iterates through the linked list of active background nodes.

```
Menu_DrawBackground (0x00401190)
  └── Menu_DrawBackgroundNode (0x004011C0)
        ├── Menu_FillSpan (0x004016D0)
        └── Menu_DrawGlyph (0x00401730)
```

### Signature

```c
void Menu_DrawBackground(uint8_t *dest, int32_t pitch);
```

### Parameters & Calling Convention
- Calling convention: `__cdecl`
- `dest` (`[esp + 4]`): destination pixel buffer pointer
- `pitch` (`[esp + 8]`, accessed via `[esp + 0xC]` after `push esi`): surface pitch / stride in bytes

### Disassembly Analysis

```x86asm
0x00401190: 8b442404         mov eax, dword ptr [esp + 4]
0x00401194: 56               push esi
0x00401195: 8b4c240c         mov ecx, dword ptr [esp + 0xc]
0x00401199: 8b3530c04700     mov esi, dword ptr [0x47c030]
0x0040119f: a344cc4b00       mov dword ptr [0x4bcc44], eax
0x004011a4: 890d40cc4b00     mov dword ptr [0x4bcc40], ecx
0x004011aa: 85f6             test esi, esi
0x004011ac: 7410             je 0x4011be
0x004011ae: 56               push esi
0x004011af: e80c000000       call 0x4011c0
0x004011b4: 83c404           add esp, 4
0x004011b7: 8b7614           mov esi, dword ptr [esi + 0x14]
0x004011ba: 85f6             test esi, esi
0x004011bc: 75f0             jne 0x4011ae
0x004011be: 5e               pop esi
0x004011bf: c3               ret
```

### Control Flow & Algorithm

1. Reads `dest` (`[esp + 4]`) into `eax`.
2. Preserves `esi`.
3. Reads `pitch` (`[esp + 0xC]`) into `ecx`.
4. Reads `g_menuBackgroundNodeHead` (`0x0047C030`) into `esi`.
5. Stores `eax` into `g_menuDrawSurface` (`0x004BCC44`).
6. Stores `ecx` into `g_menuDrawPitch` (`0x004BCC40`).
7. Tests `esi` against `NULL`:
   - If `NULL`, jumps to function epilogue.
8. Loop body:
   - Pushes `esi` (`node`).
   - Calls `Menu_DrawBackgroundNode(node)` (`0x004011C0`).
   - Balances stack (`add esp, 4`).
   - Advances to `node->next` (`mov esi, [esi + 0x14]`).
   - Loops if `esi != NULL`.
9. Restores `esi` and returns.

### Global Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0047C030` | `MenuBackgroundNode * volatile` | `g_menuBackgroundNodeHead` | Pointer to head of active background node singly-linked list |
| `0x004BCC44` | `uint8_t * volatile` | `g_menuDrawSurface` | Destination surface/framebuffer pixel pointer |
| `0x004BCC40` | `volatile int32_t` | `g_menuDrawPitch` | Destination surface stride / pitch in bytes |
