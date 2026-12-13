# Windows Platform: Game_InitFonts (0x00418130)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00418130`
- **Relative Virtual Address (RVA)**: `0x18130`
- **Byte Size**: `405` bytes
- **FPO Record**: `(405, 13, 0, 517)` -> 405 bytes, 13 dwords locals (`sub esp, 0x34`), 0 params, 2 saved registers (`esi`, `edi`), 5 bytes prologue
- **SHA-256 Digest**: `8b27c1333b4f0805ad58002f32ad42770199f1073fbf52b41e03df6e33661340`
- **Fidelity**: `EXACT`

## Call Graph & Architecture Context

`Game_InitFonts` (historically known in DOS as `Load_SystemGraphicsAndFonts`) is the authentic Windows core asset loader called during startup by `Game_InitResources` (`0x00417EA0`) at `0x00418030`.

It loads the core graphics files (`n_Sysgfx.pic`, `n_Sysg_2.pic`, `SYS.COL`) and initializes the 8 system fonts from their `.lft` definitions into the global font slots `g_fonts`.

### Global State Dependencies

| Address | Type | Name | Description |
|---|---|---|---|
| `0x0054F998` | `uint8_t *` | `g_pSysGfxPic` | System graphics sprite sheet buffer |
| `0x00553088` | `uint8_t *` | `g_pSysG2Pic` | Secondary system graphics buffer |
| `0x00563BFC` | `uint8_t *` | `g_pSysCol` | System palette/color buffer (`+ 8` is RGB table) |
| `0x00552FD0` | `int32_t[8]` | `g_SystemFonts` | Array of 8 loaded font IDs |
| `0x0063F2E0` | `FontSlot[30]` | `g_fonts` | Global font table (1600 bytes per slot) |
| `0x0054F970` | `int32_t` | `g_gameGraphicsInitErrorFlag` | Set to 1 on font loading failure |
| `0x006035F0` | `char[256]` | `g_gameErrorMessage` | Passed to error logger on font acquisition failure |

### Subroutine Calls

1. `File_LoadToMemory` (`0x004574A0`): loads file into memory buffer.
2. `sprintf` (`0x004695C0`): formats path/string buffer.
3. `Log_Printf` (`0x0045B5C0`): logs diagnostic error messages.
4. `exit` (`0x004697E0`): aborts application on fatal resource failure.
5. `Font_Load` (`0x00456420`): parses and registers an `.lft` font file.

## Assembly Disassembly

```asm
  0x00418130: 83ec34               sub      esp, 0x34
  0x00418133: 56                   push     esi
  0x00418134: 57                   push     edi
  0x00418135: 68cc894900           push     0x4989cc ; "n_Sysgfx.pic"
  0x0041813a: e861f30300           call     0x4574a0 ; File_LoadToMemory
  0x0041813f: 83c404               add      esp, 4
  0x00418142: a398f95400           mov      dword ptr [0x54f998], eax
  0x00418147: 85c0                 test     eax, eax
  0x00418149: 7517                 jne      0x418162
  0x0041814b: 68a8894900           push     0x4989a8 ; "Error while loading N_SYSGFX.PIC\n"
  0x00418150: e86b340400           call     0x45b5c0 ; Log_Printf
  0x00418155: 83c404               add      esp, 4
  0x00418158: 6a01                 push     1
  0x0041815a: e881160500           call     0x4697e0 ; exit(1)
  0x0041815f: 83c404               add      esp, 4
  0x00418162: 6898894900           push     0x498998 ; "n_Sysg_2.pic"
  0x00418167: e834f30300           call     0x4574a0 ; File_LoadToMemory
  0x0041816c: 83c404               add      esp, 4
  0x0041816f: a388305500           mov      dword ptr [0x553088], eax
  0x00418174: 85c0                 test     eax, eax
  0x00418176: 7517                 jne      0x41818f
  0x00418178: 6874894900           push     0x498974 ; "Error while loading N_SYSG_2.PIC\n"
  0x0041817d: e83e340400           call     0x45b5c0 ; Log_Printf
  0x00418182: 83c404               add      esp, 4
  0x00418185: 6a01                 push     1
  0x00418187: e854160500           call     0x4697e0 ; exit(1)
  0x0041818c: 83c404               add      esp, 4
  0x0041818f: 8d442408             lea      eax, [esp + 8]
  0x00418193: 686c894900           push     0x49896c ; "SYS.COL"
  0x00418198: 50                   push     eax
  0x00418199: e822140500           call     0x4695c0 ; sprintf
  0x0041819e: 8d442410             lea      eax, [esp + 0x10]
  0x004181a2: 83c408               add      esp, 8
  0x004181a5: 50                   push     eax
  0x004181a6: e8f5f20300           call     0x4574a0 ; File_LoadToMemory
  0x004181ab: 83c404               add      esp, 4
  0x004181ae: a3fc3b5600           mov      dword ptr [0x563bfc], eax
  0x004181b3: 85c0                 test     eax, eax
  0x004181b5: 7517                 jne      0x4181ce
  0x004181b7: 684c894900           push     0x49894c ; "Error while loading SYS.COL\n"
  0x004181bc: e8ff330400           call     0x45b5c0 ; Log_Printf
  0x004181c1: 83c404               add      esp, 4
  0x004181c4: 6a01                 push     1
  0x004181c6: e815160500           call     0x4697e0 ; exit(1)
  0x004181cb: 83c404               add      esp, 4
  0x004181ce: 6a00                 push     0
  0x004181d0: 6830894900           push     0x498930 ; "baltazar\\data\\red_dark.lft"
  0x004181d5: e846e20300           call     0x456420 ; Font_Load
  0x004181da: 83c408               add      esp, 8
  0x004181dd: a3d02f5500           mov      dword ptr [0x552fd0], eax
  0x004181e2: 6a00                 push     0
  0x004181e4: 6814894900           push     0x498914 ; "baltazar\\data\\red_lite.lft"
  0x004181e9: e832e20300           call     0x456420 ; Font_Load
  0x004181ee: 83c408               add      esp, 8
  0x004181f1: a3d42f5500           mov      dword ptr [0x552fd4], eax
  0x004181f6: 6a00                 push     0
  0x004181f8: 68f8884900           push     0x4988f8 ; "baltazar\\data\\bluedark.lft"
  0x004181fd: e81ee20300           call     0x456420 ; Font_Load
  0x00418202: 83c408               add      esp, 8
  0x00418205: a3d82f5500           mov      dword ptr [0x552fd8], eax
  0x0041820a: 6a00                 push     0
  0x0041820c: 68dc884900           push     0x4988dc ; "baltazar\\data\\bluelite.lft"
  0x00418211: e80ae20300           call     0x456420 ; Font_Load
  0x00418216: 83c408               add      esp, 8
  0x00418219: a3dc2f5500           mov      dword ptr [0x552fdc], eax
  0x0041821e: 6a00                 push     0
  0x00418220: 68c0884900           push     0x4988c0 ; "baltazar\\data\\red_grey.lft"
  0x00418225: e8f6e10300           call     0x456420 ; Font_Load
  0x0041822a: 83c408               add      esp, 8
  0x0041822d: a3e02f5500           mov      dword ptr [0x552fe0], eax
  0x00418232: 6a00                 push     0
  0x00418234: 68a4884900           push     0x4988a4 ; "baltazar\\data\\bluegrey.lft"
  0x00418239: e8e2e10300           call     0x456420 ; Font_Load
  0x0041823e: 83c408               add      esp, 8
  0x00418241: a3e42f5500           mov      dword ptr [0x552fe4], eax
  0x00418246: 6a00                 push     0
  0x00418248: 6894884900           push     0x498894 ; "fonts\\mini.lft"
  0x0041824d: e8cee10300           call     0x456420 ; Font_Load
  0x00418252: 83c408               add      esp, 8
  0x00418255: a3e82f5500           mov      dword ptr [0x552fe8], eax
  0x0041825a: 33f6                 xor      esi, esi
  0x0041825c: bf01000000           mov      edi, 1
  0x00418261: 6a00                 push     0
  0x00418263: 6884884900           push     0x498884 ; "fonts\\small.lft"
  0x00418268: e8b3e10300           call     0x456420 ; Font_Load
  0x0041826d: 83c408               add      esp, 8
  0x00418270: a3ec2f5500           mov      dword ptr [0x552fec], eax
  0x00418275: 8b0cb5d02f5500       mov      ecx, dword ptr [esi*4 + 0x552fd0]
  0x0041827c: 8d0489               lea      eax, [ecx + ecx*4]
  0x0041827f: 8d0480               lea      eax, [eax + eax*4]
  0x00418282: c1e006               shl      eax, 6
  0x00418285: 83f9ff               cmp      ecx, -1
  0x00418288: 89b8ecf26300         mov      dword ptr [eax + 0x63f2ec], edi
  0x0041828e: 89b8f0f26300         mov      dword ptr [eax + 0x63f2f0], edi
  0x00418294: 7523                 jne      0x4182b9
  0x00418296: 56                   push     esi
  0x00418297: 6860884900           push     0x498860 ; "Could not get a font handle (%d).\n"
  0x0041829c: 68f0356000           push     0x6035f0 ; g_gameErrorMessage
  0x004182a1: e81a330400           call     0x45b5c0 ; Log_Printf
  0x004182a6: 83c40c               add      esp, 0xc
  0x004182a9: 893d70f95400         mov      dword ptr [0x54f970], edi
  0x004182af: 6aff                 push     -1
  0x004182b1: e82a150500           call     0x4697e0 ; exit(-1)
  0x004182b6: 83c404               add      esp, 4
  0x004182b9: 46                   inc      esi
  0x004182ba: 83fe08               cmp      esi, 8
  0x004182bd: 7cb6                 jl       0x418275
  0x004182bf: 5f                   pop      edi
  0x004182c0: 5e                   pop      esi
  0x004182c1: 83c434               add      esp, 0x34
  0x004182c4: c3                   ret
```

## Shared palette pointer and graphics diagnostics

The file-loader result is stored at VA 0x00563BFC by Game_InitFonts.
Game_InitResources later reads the pointer and advances it eight bytes
before installing the palette. These are the two original HIGHLOW operands
targeting the four-byte cell. The next mapped cell is the HUD source
pointer at 0x00563C00.

Ten original HIGHLOW operands reference the same diagnostic storage at
0x006035F0 across font, display and track setup. Graphics-mode failures
format text there. The failed-font branch at 0x0041829C passes the existing
buffer as the first argument to Log_Printf, after the two font-field
stores using the failed index. The 256-byte buffer ends at the existing
player-quit flag array at 0x006036F0. Both resource objects lie within the
PE's writable virtual zero tail.

## Complete VC++ 4.2 match

The fifteen source paths, format strings and diagnostics form one writable
380-byte span at VA 0x00498860. Each field has a single HIGHLOW reference
from this routine. The first field is the invalid-font diagnostic and the
last is the system graphics picture filename. The next text starts at
0x004989DC. The field widths preserve the original NULs and alignment.

The final loop scales the signed font ID to a 32-bit byte displacement.
It stores one to the proportional and extra-spacing fields at displacements
12 and 16 before taking the failure branch. In the previous translation,
constructing a FontSlot pointer introduced a separate addition of the array
base. Applying the displacement at each field restores both original
absolute operands. VC++ 4.2 emits the complete 405-byte procedure in C,
including the two writes one slot before the array when Font_Load returns -1.
