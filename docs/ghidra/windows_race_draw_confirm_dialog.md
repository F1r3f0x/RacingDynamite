# Race_DrawConfirmDialog (0x00438880)

Historical behavioral notes below predate the byte-matching workflow. Current
complete-extent, frame and live-read evidence is in
[the native matching record](windows_race_confirm_dialog_matching.md). In particular,
unsupported prompt values read an unset width DWORD; no zero default exists in
the original. Font, language and prompt reads must retain their native schedule.
The old harness receipts below do not establish current function/image equality.

## Overview

`Race_DrawConfirmDialog` (`IGN_WIN.EXE @ 0x00438880`, RVA `0x38880`) renders the in-race modal confirmation prompt dialog when a player attempts to restart or quit an ongoing race. Depending on `g_ConfirmationPromptType` (`1` = Quit, `2` = Restart), it selects the appropriate localized string ("RESTART? (Y/N)" or "QUIT? (Y/N)" across 6 languages), computes its text width, draws a styled menu background backing box, renders the centered prompt text, and composites the dialog onto the main game backbuffer via `Race_ShadeBlit` (`0x00446240`).

## Binary Provenance

- **Target Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **Virtual Address**: `0x00438880`
- **Relative Virtual Address (RVA)**: `0x38880`
- **Code Size**: 466 bytes (`0x00438880` - `0x00438A51`, followed by 14 `0xCC` alignment bytes to `0x00438A60`)
- **SHA-256 Digest**: `10eeb71287da0e39d931295ac64fb0984ac1f1552e74db42b1029bb7c68230ac`
- **FPO Record**: `(466, 1, 0, 780)`
  - Byte size: 466
  - Local DWORDs: 1 (`sub esp, 4`)
  - Parameters: 0
  - Flags: `780` (FPO frame, 3 saved registers: `ebx`, `esi`, `edi`)
- **Calling Convention**: `cdecl` (void parameter list)
- **Classification**: `game`
- **Fidelity**: `EXACT`

## Function Signature

```c
void Race_DrawConfirmDialog(void);
```

## Global Dependencies

| Variable | Address | Type | Description |
|---|---|---|---|
| `g_pGameSurfaceBuffer563D40` | `0x00563D40` | `uint8_t * volatile` | Scratch/offscreen surface base pointer (`+0x25800` is dialog temp surface) |
| `g_pGameColorLookup` | `0x00525E64` | `uint8_t * volatile` | Active color palette / lookup table |
| `g_spriteRenderLookup` | `0x0063F2D8` | `volatile unsigned int` | Active sprite/font render shade table pointer |
| `g_ConfirmationPromptType` | `0x00601674` | `volatile int32_t` | Active dialog mode: `1` = Quit, `2` = Restart |
| `g_FontId_Medium` | `0x00552FD4` | `int32_t` | Medium font identifier handle |
| `g_gameLanguageId` | `0x00639933` | `volatile int32_t` | Active localization language index (0..5) |
| `g_restartConfirmStrings` | `0x00495300` | `const char[6][30]` | Localized "RESTART? (Y/N)" prompt strings |
| `g_quitConfirmStrings` | `0x00495248` | `const char[6][30]` | Localized "QUIT? (Y/N)" prompt strings |
| `g_fonts` | `0x0063F2E0` | `FontSlot[30]` | Font configuration table (stride 1600 bytes; `+0x04` is alignment) |
| `g_pShadeTable5DFE64` | `0x005DFE64` | `uint8_t * volatile` | Master game shade table |
| `g_gameWidth553000` | `0x00553000` | `int32_t` | Screen width in pixels (e.g. 320, 640) |
| `g_gameHeight563C10` | `0x00563C10` | `int32_t` | Screen height in pixels (e.g. 200, 480) |
| `g_gameSurfaceBuffer563DB0` | `0x00563DB0` | `uint8_t[]` | Main game render backbuffer |

## Authentic Disassembly

```assembly
00438880: 83ec04       sub      esp, 4                       ; allocate 1 local DWORD
00438883: 53           push     ebx                          ; save callee registers
00438884: 56           push     esi
00438885: 57           push     edi
00438886: 8b35403d5600 mov      esi, dword ptr [0x563d40]    ; esi = g_pGameSurfaceBuffer563D40
0043888C: 81c600580200 add      esi, 0x25800                 ; esi += 0x25800 (temp surface)
00438892: 6a08         push     8                            ; option = 8
00438894: 68e0010000   push     0x1e0                        ; height = 480
00438899: 6840010000   push     0x140                        ; width = 320
0043889E: 6840010000   push     0x140                        ; stride = 320
004388A3: 8bfe         mov      edi, esi
004388A5: 56           push     esi                          ; pixels = temp_surface
004388A6: e815e40100   call     0x456cc0                     ; Gfx_ConfigureDispatch(...)
004388AB: 83c414       add      esp, 0x14
004388AE: a1645e5200   mov      eax, dword ptr [0x525e64]    ; eax = g_pGameColorLookup
004388B3: b9401f0000   mov      ecx, 0x1f40                  ; 8000 DWORDs = 32000 bytes (320x100)
004388B8: a3d8f26300   mov      dword ptr [0x63f2d8], eax    ; g_spriteRenderLookup = g_pGameColorLookup
004388BD: 33c0         xor      eax, eax
004388BF: f3ab         rep stosd dword ptr es:[edi], eax     ; clear top 320x100 pixels to 0
004388C1: a174166000   mov      eax, dword ptr [0x601674]    ; eax = g_ConfirmationPromptType
004388C6: 83f802       cmp      eax, 2                       ; RESTART?
004388C9: 7523         jne      0x4388ee
004388CB: a1d42f5500   mov      eax, dword ptr [0x552fd4]    ; eax = g_FontId_Medium
004388D0: 50           push     eax
004388D1: a133996300   mov      eax, dword ptr [0x639933]    ; eax = g_gameLanguageId
004388D6: 03c0         add      eax, eax                     ; lang * 2
004388D8: 8d0c40       lea      ecx, [eax + eax*2]           ; lang * 6
004388DB: 8d0489       lea      eax, [ecx + ecx*4]           ; lang * 30
004388DE: 0500534900   add      eax, 0x495300                ; &g_restartConfirmStrings[lang]
004388E3: 50           push     eax
004388E4: e8e7db0100   call     0x4564d0                     ; Font_GetTextWidth(...)
004388E9: 83c408       add      esp, 8
004388EC: eb31         jmp      0x43891f
004388EE: a174166000   mov      eax, dword ptr [0x601674]    ; g_ConfirmationPromptType
004388F3: 83f801       cmp      eax, 1                       ; QUIT?
004388F6: 7523         jne      0x43891b
004388F8: a1d42f5500   mov      eax, dword ptr [0x552fd4]    ; g_FontId_Medium
004388FD: 50           push     eax
004388FE: a133996300   mov      eax, dword ptr [0x639933]    ; g_gameLanguageId
00438903: 03c0         add      eax, eax
00438905: 8d0c40       lea      ecx, [eax + eax*2]
00438908: 8d0489       lea      eax, [ecx + ecx*4]
0043890B: 0548524900   add      eax, 0x495248                ; &g_quitConfirmStrings[lang]
00438910: 50           push     eax
00438911: e8badb0100   call     0x4564d0                     ; Font_GetTextWidth(...)
00438916: 83c408       add      esp, 8
00438919: eb04         jmp      0x43891f
0043891B: 8b44240c     mov      eax, dword ptr [esp + 0xc]   ; fallback text width
0043891F: 6a00         push     0                            ; flags = 0
00438921: b994000000   mov      ecx, 0x94                    ; ecx = 148
00438926: 99           cdq
00438927: 6a00         push     0                            ; field_c = 0
00438929: 50           push     eax                          ; width = text_width
0043892A: 6a00         push     0                            ; y = 0
0043892C: 2bc2         sub      eax, edx
0043892E: d1f8         sar      eax, 1                       ; text_width / 2
00438930: 2bc8         sub      ecx, eax                     ; x = 148 - (text_width / 2)
00438932: 51           push     ecx                          ; x
00438933: e80888fcff   call     0x401140                     ; Menu_AddBackgroundNode(...)
00438938: 83c414       add      esp, 0x14
0043893B: 6840010000   push     0x140                        ; pitch = 320
00438940: 56           push     esi                          ; temp_surface
00438941: e84a88fcff   call     0x401190                     ; Menu_DrawBackground(...)
00438946: 83c408       add      esp, 8
00438949: e8a287fcff   call     0x4010f0                     ; Menu_ClearBackgroundNodes()
0043894E: 8b0dd42f5500 mov      ecx, dword ptr [0x552fd4]    ; ecx = g_FontId_Medium
00438954: 8b1d74166000 mov      ebx, dword ptr [0x601674]    ; ebx = g_ConfirmationPromptType
0043895A: 8d1489       lea      edx, [ecx + ecx*4]
0043895D: 8d0492       lea      eax, [edx + edx*4]
00438960: c1e006       shl      eax, 6                       ; font_id * 1600 (0x640)
00438963: 83fb02       cmp      ebx, 2                       ; RESTART?
00438966: c780e4f2630001000000 mov      dword ptr [eax + 0x63f2e4], 1 ; g_fonts[font_id].alignment = 1 (center)
00438970: 751c         jne      0x43898e
00438972: 6a0c         push     0xc                          ; y = 12
00438974: a133996300   mov      eax, dword ptr [0x639933]
00438979: 68a0000000   push     0xa0                         ; x = 160 (center)
0043897E: 03c0         add      eax, eax
00438980: 51           push     ecx                          ; font_id
00438981: 8d0c40       lea      ecx, [eax + eax*2]
00438984: 8d0489       lea      eax, [ecx + ecx*4]
00438987: 0500534900   add      eax, 0x495300                ; &g_restartConfirmStrings[lang]
0043898C: eb29         jmp      0x4389b7
0043898E: a174166000   mov      eax, dword ptr [0x601674]
00438993: 83f801       cmp      eax, 1                       ; QUIT?
00438996: 7528         jne      0x4389c0
00438998: 6a0c         push     0xc                          ; y = 12
0043899A: a1d42f5500   mov      eax, dword ptr [0x552fd4]
0043899F: 68a0000000   push     0xa0                         ; x = 160
004389A4: 50           push     eax                          ; font_id
004389A5: a133996300   mov      eax, dword ptr [0x639933]
004389AA: 03c0         add      eax, eax
004389AC: 8d0c40       lea      ecx, [eax + eax*2]
004389AF: 8d0489       lea      eax, [ecx + ecx*4]
004389B2: 0548524900   add      eax, 0x495248                ; &g_quitConfirmStrings[lang]
004389B7: 50           push     eax                          ; text
004389B8: e8a3dc0100   call     0x456660                     ; Font_DrawText(...)
004389BD: 83c410       add      esp, 0x10
004389C0: a1d42f5500   mov      eax, dword ptr [0x552fd4]    ; g_FontId_Medium
004389C5: 8d0c80       lea      ecx, [eax + eax*4]
004389C8: 8b1564fe5d00 mov      edx, dword ptr [0x5dfe64]    ; g_pShadeTable5DFE64
004389CE: 8d0489       lea      eax, [ecx + ecx*4]
004389D1: 8b0d00305500 mov      ecx, dword ptr [0x553000]    ; g_gameWidth553000
004389D7: c1e006       shl      eax, 6
004389DA: 51           push     ecx                          ; destStride = g_gameWidth553000
004389DB: 6840010000   push     0x140                        ; srcStride = 320
004389E0: 52           push     edx                          ; pShadeTable = g_pShadeTable5DFE64
004389E1: c780e4f2630000000000 mov      dword ptr [eax + 0x63f2e4], 0 ; g_fonts[font_id].alignment = 0 (reset)
004389EB: a1103c5600   mov      eax, dword ptr [0x563c10]    ; g_gameHeight563C10
004389F0: 99           cdq
004389F1: 2bc2         sub      eax, edx
004389F3: d1f8         sar      eax, 1                       ; height / 2
004389F5: 83e80f       sub      eax, 0xf                     ; destY = (height / 2) - 15
004389F8: 50           push     eax
004389F9: 8bc1         mov      eax, ecx                     ; width
004389FB: 99           cdq
004389FC: 2bc2         sub      eax, edx
004389FE: d1f8         sar      eax, 1                       ; width / 2
00438A00: 2da0000000   sub      eax, 0xa0                    ; destX = (width / 2) - 160
00438A05: 50           push     eax
00438A06: 68b03d5600   push     0x563db0                     ; pDest = g_gameSurfaceBuffer563DB0
00438A0B: 6a22         push     0x22                         ; srcBottom = 34
00438A0D: 6840010000   push     0x140                        ; srcRight = 320
00438A12: 6a00         push     0                            ; srcTop = 0
00438A14: 6a00         push     0                            ; srcLeft = 0
00438A16: 56           push     esi                          ; pSrc = temp_surface
00438A17: e824d80000   call     0x446240                     ; Race_ShadeBlit(...)
00438A1C: 83c42c       add      esp, 0x2c
00438A1F: 8b0d103c5600 mov      ecx, dword ptr [0x563c10]
00438A25: 8b1500305500 mov      edx, dword ptr [0x553000]
00438A2B: 90           nop
00438A2C: 6a08         push     8                            ; option = 8
00438A2E: 51           push     ecx                          ; height = g_gameHeight563C10
00438A2F: 52           push     edx                          ; width = g_gameWidth553000
00438A30: 52           push     edx                          ; stride = g_gameWidth553000
00438A31: 68b03d5600   push     0x563db0                     ; pixels = g_gameSurfaceBuffer563DB0
00438A36: e885e20100   call     0x456cc0                     ; Gfx_ConfigureDispatch(...)
00438A3B: 83c414       add      esp, 0x14
00438A3E: 8b0d64fe5d00 mov      ecx, dword ptr [0x5dfe64]    ; g_pShadeTable5DFE64
00438A44: 890dd8f26300 mov      dword ptr [0x63f2d8], ecx    ; g_spriteRenderLookup = g_pShadeTable5DFE64
00438A4A: 90           nop
00438A4B: 5f           pop      edi                          ; restore registers
00438A4C: 5e           pop      esi
00438A4D: 5b           pop      ebx
00438A4E: 83c404       add      esp, 4                       ; free local DWORD
00438A51: c3           ret                                   ; return
```

## Algorithmic Walkthrough

1. **Temporary Surface Configuration**:
   - Accesses offscreen scratch buffer at `g_pGameSurfaceBuffer563D40 + 0x25800`.
   - Configures Gfx dispatch on the 320x480 (8bpp, pitch 320) surface via `Gfx_ConfigureDispatch`.
   - Temporarily sets `g_spriteRenderLookup = (uint32_t)g_pGameColorLookup`.
   - Zero-initializes 8000 DWORDs (32000 bytes, or 320x100 pixels) on the temporary surface.

2. **Localized Prompt Selection & Measurement**:
   - Reads `g_ConfirmationPromptType` (`1` = Quit, `2` = Restart).
   - Indexes into `g_restartConfirmStrings` or `g_quitConfirmStrings` using `g_gameLanguageId` (stride 30 bytes).
   - Measures string width using `Font_GetTextWidth(prompt_str, g_FontId_Medium)`.

3. **Background Box Rendering**:
   - Computes horizontal position: `text_x = 148 - (text_width / 2)`.
   - Queues a background UI rectangle using `Menu_AddBackgroundNode(text_x, 0, text_width, 0, 0)`.
   - Renders the node into `temp_surface` via `Menu_DrawBackground(temp_surface, 320)`.
   - Clears background nodes via `Menu_ClearBackgroundNodes()`.

4. **Centered Text Rendering**:
   - Sets font alignment to center: `g_fonts[g_FontId_Medium].alignment = 1`.
   - Draws prompt text at centered position `(160, 12)` via `Font_DrawText(prompt_str, g_FontId_Medium, 160, 12)`.
   - Restores font alignment back to default: `g_fonts[g_FontId_Medium].alignment = 0`.

5. **Screen Shaded Blit**:
   - Blits a 320x34 region from `temp_surface` (starting at `(0, 0)`) into `g_gameSurfaceBuffer563DB0` at `((width / 2) - 160, (height / 2) - 15)` using `Race_ShadeBlit` and `g_pShadeTable5DFE64`.

6. **State & Dispatch Restoration**:
   - Restores Gfx dispatch to the primary game surface `g_gameSurfaceBuffer563DB0` (width = `g_gameWidth553000`, height = `g_gameHeight563C10`).
   - Restores `g_spriteRenderLookup = (uint32_t)g_pShadeTable5DFE64`.

## Verification Strategy

- 30 randomized differential emulation trials in `tools/verify_race.py`:
  - Mode 1 (Quit) and Mode 2 (Restart).
  - All 6 localization languages (English, German, Italian, Spanish, Swedish, French).
  - Standard (320x200), high resolution (640x480), and non-standard screen dimensions.
  - Verification of background node queuing, text measurement, text rendering, and shade blit.
  - Preservation of callee-saved registers (`EBX`, `ESI`, `EDI`).
  - Restoration of font alignment and Gfx dispatch state.
  - Byte-for-byte frame buffer parity against authentic `IGN_WIN.EXE`.
