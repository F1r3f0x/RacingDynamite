# Windows Menu: Menu_DrawNotifications (0x00404380)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404380`
- **Relative Virtual Address (RVA)**: `0x4380`
- **Byte Size**: `99` bytes
- **FPO Record**: `(99, 0, 0, 5131)` -> 99 bytes, 0 locals, 0 parameters, flags 5131 (ebx/esi/edi saved)
- **SHA-256 Digest**: `7be6706dfe6b770bc28b61ae44375f5f1196e7c46453d60d16f35922610dc1a5`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_DrawNotifications` (`0x00404380`) renders all active notifications on screen and updates their expiration timers based on frame delta time.

### Behavior

1. Iterates through all 10 notification slots `i = 0..9`.
2. Checks if slot `i` has an active timeout (`g_menuNotificationTimeouts[i] > 0.0`).
3. If active:
   - Computes vertical screen coordinate `y = i * 15`.
   - Calls `Font_DrawText(g_menuNotificationTexts[i], g_SystemFonts[0], 0, y)` to render the message at X=0 using the primary system font (`g_SystemFonts[0]`).
   - Decrements `g_menuNotificationTimeouts[i]` by `g_menuDeltaTime` (`0x004BEB40`).
   - If the decremented timeout is `<= 0.0`, clamps it to `0.0` (expiring the notification).

### Signature

```c
void Menu_DrawNotifications(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `void`
