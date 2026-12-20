# Windows graphics dispatch pointer recovery

Owners: graphics_dispatch and surface. No production C/header or flags change.
Authenticated target SHA-256: 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Preflight covers complete production owners, including all dispatch wrappers and
installers. Ghidra identity, instructions and xrefs are inspected through the
project-local launcher before using complete PE/FPO instruction evidence.

## Direct operand and installer evidence

These are 34 distinct volatile function-pointer DWORDs in loader-zeroed .data.
The complete original extents and pinned-compiler COFF instructions agree after
masking only actual four-byte relocation fields. Every binding below is an
original indirect CALL operand or installer MOV destination, independently
cross-checked against the declared named source pointer and its call signature.
No pointer value is inferred from table spacing. The installer stores actual
implementation addresses; those callees remain separately mapped by authenticated
function inventory. Null/uninstalled entries remain zero until original writes.

| COFF symbol | Original VA | Original instruction evidence |
| --- | --- | --- |
| `_g_surfaceConfigure` | `0x50eb68` | 0x456b24 call dword ptr [0x50eb68]; 0x45b690 mov dword ptr [0x50eb68], 0x45b730 |
| `_g_surfaceBlit` | `0x50eb7c` | 0x456b58 call dword ptr [0x50eb7c]; 0x45b6c2 mov dword ptr [0x50eb7c], 0x45c160 |
| `_g_surfaceCopyPixels` | `0x50eb80` | 0x456b9d call dword ptr [0x50eb80]; 0x45b6cc mov dword ptr [0x50eb80], 0x45c1d0 |
| `_g_surfaceClear` | `0x50eb84` | 0x456bb5 call dword ptr [0x50eb84]; 0x45b6d6 mov dword ptr [0x50eb84], 0x45c3d0 |
| `_g_surfaceOpen` | `0x50eb6c` | 0x456bc0 call dword ptr [0x50eb6c]; 0x45b69a mov dword ptr [0x50eb6c], 0x45b740 |
| `_g_spriteOpen` | `0x50eba0` | 0x456bcd jmp dword ptr [0x50eba0]; 0x456e60 mov dword ptr [0x50eba0], 0x456f20 |
| `_g_surfaceRebuild` | `0x50eb70` | 0x456be0 jmp dword ptr [0x50eb70]; 0x45b6a4 mov dword ptr [0x50eb70], 0x45bd70 |
| `_g_surfaceShutdown` | `0x50eb74` | 0x456bf0 call dword ptr [0x50eb74]; 0x45b6ae mov dword ptr [0x50eb74], 0x45c060 |
| `_g_spriteShutdown` | `0x50eba4` | 0x456bfd jmp dword ptr [0x50eba4]; 0x456e6a mov dword ptr [0x50eba4], 0x456f30 |
| `_g_surfaceLock` | `0x50eb90` | 0x456c1a call dword ptr [0x50eb90]; 0x45b6f4 mov dword ptr [0x50eb90], 0x45c530 |
| `_g_surfaceUnlock` | `0x50eb94` | 0x456c35 call dword ptr [0x50eb94]; 0x45b6fe mov dword ptr [0x50eb94], 0x45c680 |
| `_g_surfaceSetPalette` | `0x50eb98` | 0x456c45 call dword ptr [0x50eb98]; 0x45b708 mov dword ptr [0x50eb98], 0x45c6d0 |
| `_g_surfaceRestore` | `0x50eb9c` | 0x456c50 jmp dword ptr [0x50eb9c]; 0x45b712 mov dword ptr [0x50eb9c], 0x45c730 |
| `_g_surfaceConfigureSurface` | `0x50eb78` | 0x456c79 call dword ptr [0x50eb78]; 0x45b6b8 mov dword ptr [0x50eb78], 0x45c150 |
| `_g_surfacePresent` | `0x50eb88` | 0x456c95 call dword ptr [0x50eb88]; 0x45b6e0 mov dword ptr [0x50eb88], 0x45c4b0 |
| `_g_spriteClose` | `0x50eba8` | 0x456ca0 jmp dword ptr [0x50eba8]; 0x456e74 mov dword ptr [0x50eba8], 0x456f40 |
| `_g_spriteOption` | `0x50ebac` | 0x456cb5 call dword ptr [0x50ebac]; 0x456e7e mov dword ptr [0x50ebac], 0x456f50 |
| `_g_spriteConfigure` | `0x50ebb0` | 0x456cd9 call dword ptr [0x50ebb0]; 0x456e88 mov dword ptr [0x50ebb0], 0x456f60 |
| `_g_spriteSetClip` | `0x50ebb4` | 0x456d04 call dword ptr [0x50ebb4]; 0x456e92 mov dword ptr [0x50ebb4], 0x457020 |
| `_g_spriteDrawList` | `0x50ebb8` | 0x456d15 call dword ptr [0x50ebb8]; 0x456e9c mov dword ptr [0x50ebb8], 0x457250 |
| `_g_spriteDraw` | `0x50ebbc` | 0x456d2f call dword ptr [0x50ebbc]; 0x456ea6 mov dword ptr [0x50ebbc], 0x4571b0 |
| `_g_spriteHandleOp` | `0x50ebc0` | 0x456d4a call dword ptr [0x50ebc0]; 0x456eb0 mov dword ptr [0x50ebc0], 0x45c830 |
| `_g_spriteUninstalledCallback1` | `0x50ebc4` | 0x456d6a call dword ptr [0x50ebc4] |
| `_g_spriteUninstalledCallback2` | `0x50ebc8` | 0x456d85 call dword ptr [0x50ebc8] |
| `_g_spriteUninstalledCallback3` | `0x50ebcc` | 0x456d9a call dword ptr [0x50ebcc] |
| `_g_spriteUninstalledCallback4` | `0x50ebd0` | 0x456db5 call dword ptr [0x50ebd0] |
| `_g_spriteImageOp` | `0x50ebd8` | 0x456dca call dword ptr [0x50ebd8]; 0x456eba mov dword ptr [0x50ebd8], 0x461360 |
| `_g_spriteCreateDescriptor` | `0x50ebd4` | 0x456dea call dword ptr [0x50ebd4]; 0x456ec4 mov dword ptr [0x50ebd4], 0x45c920 |
| `_g_spriteFreeDescriptor` | `0x50ebdc` | 0x456e05 call dword ptr [0x50ebdc]; 0x456ece mov dword ptr [0x50ebdc], 0x45c940 |
| `_g_spriteCopyDescriptor` | `0x50ebe0` | 0x456e1a call dword ptr [0x50ebe0]; 0x456ed8 mov dword ptr [0x50ebe0], 0x45c960 |
| `_g_spriteReserved` | `0x50ebe4` | 0x456e35 call dword ptr [0x50ebe4]; 0x456ee2 mov dword ptr [0x50ebe4], 0x461a80 |
| `_g_spriteGetState` | `0x50ebec` | 0x456e45 call dword ptr [0x50ebec]; 0x456eec mov dword ptr [0x50ebec], 0x457110 |
| `_g_spriteSetState` | `0x50ebe8` | 0x456e55 call dword ptr [0x50ebe8]; 0x456ef6 mov dword ptr [0x50ebe8], 0x457170 |
| `_g_surfaceReserved` | `0x50eb8c` | 0x45b6ea mov dword ptr [0x50eb8c], 0x45c520 |

Surface installer RVA 5b690 writes all 14 surface slots. Sprite installer
RVA 56e60 writes 16 of 20 sprite slots, intentionally leaving four uninstalled
entry points unchanged. Those four wrappers independently CALL their actual
pointer words (50ebc4, 50ebc8, 50ebcc, 50ebd0); no guessed stub target is assigned.

## Caller inspection

Complete inventoried range scans found 247 direct call sites. Representative
PUSH/call/cleanup instruction windows are retained in build/graphics-dispatch-bindings.json.
This scan does not claim absence of indirect or uninventoried callers.

- Gfx_SurfaceConfigureDispatch: 0 direct sites.
- Gfx_SurfaceBlitDispatch: 0 direct sites.
- Gfx_SurfaceCopyPixelsDispatch: 3 direct sites; 0x403dce Menu_FlipScreen, 0x446439 Race_PresentScreen, 0x44645d Race_PresentScreen.
- Gfx_ClearSurfaceNative: 1 direct sites; 0x403b31 Menu_InitDisplayMode.
- Gfx_Open: 4 direct sites; 0x40465a Menu_ToggleScreenModeCallback, 0x4046a5 Menu_ToggleScreenModeCallback, 0x41241b Game_WindowProc.
- Gfx_Rebuild: 10 direct sites; 0x403b7a Menu_InitDisplayMode, 0x417f25 Game_InitResources, 0x417f79 Game_InitResources.
- Gfx_Shutdown: 4 direct sites; 0x404638 Menu_ToggleScreenModeCallback, 0x404688 Menu_ToggleScreenModeCallback, 0x4123fa Game_WindowProc.
- Gfx_SurfaceLockDispatch: 0 direct sites.
- Gfx_SurfaceUnlockDispatch: 0 direct sites.
- Gfx_SetPaletteNative: 26 direct sites; 0x402a1a Menu_InitMenuData, 0x402f28 Menu_Tick, 0x40349d Menu_Tick.
- Gfx_SurfaceRestoreDispatch: 3 direct sites; 0x402c16 Menu_Tick, 0x40405d Menu_InitAssets, 0x417409 Game_StateDispatcher.
- Gfx_SurfaceConfigureSurfaceDispatch: 0 direct sites.
- Gfx_PresentSurfaceNative: 3 direct sites; 0x403b3e Menu_InitDisplayMode, 0x403ddb Menu_FlipScreen, 0x44646a Race_PresentScreen.
- Gfx_CloseDispatch: 0 direct sites.
- Gfx_OptionDispatch: 0 direct sites.
- Gfx_ConfigureDispatch: 53 direct sites; 0x402b0d Menu_InitMenuData, 0x40afae Menu_DrawPageFrame, 0x40b6b1 Menu_DrawPageFrame.
- Gfx_SetClipDispatch: 2 direct sites; 0x438ae9 Race_UpdateResultsUi, 0x43ef63 Race_DrawPlayerHud.
- Gfx_DrawListDispatch: 1 direct sites; 0x45f478 Gfx_FlushResourceDrawQueue.
- Gfx_DrawDispatch: 53 direct sites; 0x40b7c6 Menu_DrawSprite, 0x40b809 Menu_DrawSpriteTransformed, 0x411b36 Menu_DrawSpriteAlt.
- Gfx_HandleOpDispatch: 82 direct sites; 0x403932 Menu_Shutdown, 0x403946 Menu_Shutdown, 0x40395a Menu_Shutdown.
- Gfx_UninstalledSpriteCallback1: 0 direct sites.
- Gfx_UninstalledSpriteCallback2: 0 direct sites.
- Gfx_UninstalledSpriteCallback3: 0 direct sites.
- Gfx_UninstalledSpriteCallback4: 0 direct sites.
- Gfx_ImageOpDispatch: 0 direct sites.
- Gfx_CreateDescriptorDispatch: 0 direct sites.
- Gfx_FreeDescriptorDispatch: 0 direct sites.
- Gfx_CopyDescriptorDispatch: 0 direct sites.
- Gfx_ReservedDispatch: 0 direct sites.
- Gfx_GetStateDispatch: 0 direct sites.
- Gfx_SetStateDispatch: 0 direct sites.
- Gfx_InstallSpriteDispatch: 1 direct sites; 0x456afd Gfx_SelectBackend.
- Gfx_InstallSurfaceDispatch: 1 direct sites; 0x456af8 Gfx_SelectBackend.

## Validation and limits

Ghidra independently defines both installers and reports the backend selector's
calls at 00456af8 (surface) and 00456afd (sprite). The requested thin wrappers
at 00456b10, 00456d60, 00456d80, 00456d90 and 00456db0 are undefined in that
project; no Ghidra instruction or xref success is claimed for them. Their full
FPO extents and callers were inspected directly from the authenticated image.

The focused build compiles both complete production TUs with the pinned VC++
4.2 profile. All 33 selected functions match complete extents, including both
installers. The 34 new bindings are the only build-input change besides this
evidence document. Source bodies, volatile pointer types, layout assertions,
argument order, cdecl stack cleanup, return behavior and null dispatch behavior
are unchanged. These 33 functions were previously blocked on missing pointer
correspondences. All 113 established matches must remain through the full gate.

Focused complete-TU comparisons and the full workflow must preserve every
established match. Blocked/different results remain unfinished and are recorded
explicitly. This reconstructs dispatch pointer correspondences only; concrete
DirectDraw/sprite bodies, complete data placement, production linking and native
graphics certification remain separate requirements. Function matches do not
establish byte-identical executable equality.
