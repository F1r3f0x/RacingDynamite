# Windows Authentic Race: Race_DrawLoadingProgress (Loading Screen Progress Bar Rendering)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

The medium-font ID consumed here shares the resource-owned font array at
`g_SystemFonts[1]`; see [system resources](windows_system_resources.md).

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the loading screen progress bar rendering routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_DrawLoadingProgress` | `0x18A60` / `0x00418A60` | 257 bytes | `(257, 1, 1, 782)` | `ecb865ea4f079dfbb57944e1e638751303f16a083b5e2b5b1a67af1dae8ab239` |

The routine allocates 4 bytes of stack frame, preserves `EBX`, `ESI`, and `EDI`, takes 1 argument `int32_t progress` (cdecl), and returns via `pop edi; pop esi; pop ebx; add esp, 4; ret`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
00418A60:  sub     esp, 4
00418A63:  xor     edx, edx
00418A65:  mov     ecx, 0x1b          ; 27 scanlines
00418A6A:  nop
00418A6B:  push    ebx
00418A6C:  push    esi
00418A6D:  push    edi
; Loop 1: Restore background area under loading bar (27 rows x 191 cols)
00418A6E:  mov     edi, 0x68          ; col = 104
00418A73:  lea     eax, [edx + edi]
00418A76:  mov     esi, [0x525e94]    ; g_variable525E94 (loading screen background buffer)
00418A7C:  inc     edi
00418A7D:  cmp     edi, 0x127         ; 295
00418A83:  mov     bl, [eax + esi + 0x34e]
00418A8A:  mov     [eax + 0x563db0], bl ; g_gameSurfaceBuffer563DB0
00418A90:  jl      0x418a73
00418A92:  add     edx, [0x553000]    ; g_gameWidth553000
00418A98:  dec     ecx
00418A99:  jne     0x418a6e

; Query localized "LOADING" text width
00418A9B:  mov     eax, [0x552fd4]    ; g_FontId_Medium
00418AA0:  push    eax
00418AA1:  mov     eax, [0x639933]    ; g_gameLanguageId
00418AA6:  add     eax, eax
00418AA8:  lea     ecx, [eax + eax*2]
00418AAB:  lea     eax, [ecx + ecx*4] ; eax = lang * 30
00418AAE:  add     eax, 0x4953b8      ; g_variable4953B8 (localized strings table)
00418AB3:  push    eax
00418AB4:  call    0x4564d0          ; Font_GetTextWidth(text, font_id)
00418AB9:  add     esp, 8

; Calculate progress bar x-extent:
; scaled_progress = (int)((double)((text_width + 20) * progress) * 0.0119)
00418ABC:  add     eax, 0x14
00418ABF:  imul    eax, [esp + 0x14]  ; progress
00418AC4:  mov     [esp + 0xc], eax
00418AC8:  fild    dword ptr [esp + 0xc]
00418ACC:  fmul    qword ptr [0x479818] ; 0.0119
00418AD2:  call    0x46950c          ; __ftol
00418AD7:  mov     esi, eax

; Blit 1: Filled bar portion (srcTop=50, srcBottom=75, x from 0 to width/3 + esi)
00418AD9:  mov     ecx, [0x553000]    ; destStride = g_gameWidth553000
00418ADF:  push    ecx
00418AE0:  mov     eax, [0x5dfe64]    ; pShadeTable = g_pShadeTable5DFE64
00418AE5:  push    0x140              ; srcStride = 320
00418AEA:  mov     ebx, 3
00418AEF:  push    eax
00418AF0:  push    4                  ; destY = 4
00418AF2:  push    0                  ; destX = 0
00418AF4:  mov     eax, ecx
00418AF6:  cdq
00418AF7:  idiv    ebx                ; eax = g_gameWidth553000 / 3
00418AF9:  push    0x563db0           ; pDest = g_gameSurfaceBuffer563DB0
00418AFE:  add     eax, esi           ; srcRight = (g_gameWidth553000 / 3) + scaled_progress
00418B00:  push    0x4b               ; srcBottom = 75
00418B02:  mov     ecx, [0x563d40]    ; pSrc = g_pGameSurfaceBuffer563D40
00418B08:  push    eax
00418B09:  push    0x32               ; srcTop = 50
00418B0B:  push    0                  ; srcLeft = 0
00418B0D:  push    ecx
00418B0E:  call    0x446240           ; Race_ShadeBlit(...)
00418B13:  add     esp, 0x2c

; Blit 2: Unfilled bar portion (srcTop=100, srcBottom=125, x from width/3 + esi to 320)
00418B16:  mov     eax, [0x553000]
00418B1B:  cdq
00418B1C:  idiv    ebx
00418B1E:  mov     edx, [0x5dfe64]
00418B24:  nop
00418B25:  lea     ecx, [esi + eax]   ; x_pos = (g_gameWidth553000 / 3) + scaled_progress
00418B28:  mov     eax, [0x553000]
00418B2D:  push    eax                ; destStride = g_gameWidth553000
00418B2E:  push    0x140              ; srcStride = 320
00418B33:  push    edx                ; pShadeTable = g_pShadeTable5DFE64
00418B34:  push    4                  ; destY = 4
00418B36:  push    ecx                ; destX = x_pos
00418B37:  push    0x563db0           ; pDest = g_gameSurfaceBuffer563DB0
00418B3C:  push    0x7d               ; srcBottom = 125
00418B3E:  push    0x140              ; srcRight = 320
00418B43:  push    0x64               ; srcTop = 100
00418B45:  push    ecx                ; srcLeft = x_pos
00418B46:  mov     ecx, [0x563d40]    ; pSrc = g_pGameSurfaceBuffer563D40
00418B4C:  push    ecx
00418B4D:  call    0x446240           ; Race_ShadeBlit(...)
00418B52:  add     esp, 0x2c

; Present screen to display
00418B55:  call    0x446410           ; Race_PresentScreen()
00418B5A:  pop     edi
00418B5B:  pop     esi
00418B5C:  pop     ebx
00418B5D:  add     esp, 4
00418B60:  ret
```

## 3. C89 Representation

```c
void Race_DrawLoadingProgress(int32_t progress) {
    int32_t row;
    int32_t col;
    int32_t row_offset = 0;
    int32_t text_width;
    int32_t scaled_progress;
    int32_t third_width;
    int32_t x_pos;
    const double factor = 0.0119;

    for (row = 0; row < 27; row++) {
        for (col = 104; col < 295; col++) {
            int32_t offset = row_offset + col;
            g_gameSurfaceBuffer563DB0[offset] = g_variable525E94[offset + 0x34e];
        }
        row_offset += g_gameWidth553000;
    }

    text_width = Font_GetTextWidth(g_variable4953B8[g_gameLanguageId], g_FontId_Medium);
    scaled_progress = (int32_t)((double)((text_width + 20) * progress) * factor);

    third_width = g_gameWidth553000 / 3;
    x_pos = third_width + scaled_progress;

    Race_ShadeBlit(
        g_pGameSurfaceBuffer563D40,
        0,
        50,
        x_pos,
        75,
        g_gameSurfaceBuffer563DB0,
        0,
        4,
        g_pShadeTable5DFE64,
        320,
        g_gameWidth553000
    );

    Race_ShadeBlit(
        g_pGameSurfaceBuffer563D40,
        x_pos,
        100,
        320,
        125,
        g_gameSurfaceBuffer563DB0,
        x_pos,
        4,
        g_pShadeTable5DFE64,
        320,
        g_gameWidth553000
    );

    Race_PresentScreen();
}
```
