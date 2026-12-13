# Windows Menu: Menu_AddNotification (0x00404310)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00404310`
- **Relative Virtual Address (RVA)**: `0x4310`
- **Byte Size**: `111` bytes
- **FPO Record**: `(111, 0, 3, 773)` -> 111 bytes, 0 locals, 3 dwords parameter space, flags 773 (ebx/esi/edi saved)
- **SHA-256 Digest**: `62737f775425653dd45594a212993abf4b90adf8e823c62114bdf74a77ee4e90`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_AddNotification` (`0x00404310`) manages the on-screen notification queue in the menu and HUD systems. It allocates an available notification slot for incoming messages (such as lap times, split times, alerts, or status updates) and copies the message text and expiration timeout.

### Behavior

1. Scans slots `0` through `8` in `g_menuNotificationTimeouts` (`0x004BEA90`, array of 10 `double`s).
2. If an empty slot is found (where `timeout == 0.0`), selects that slot index.
3. If all slots `0..8` are active, defaults to slot `9` (overwriting the last slot).
4. Stores `timeout` into `g_menuNotificationTimeouts[slot]`.
5. Copies `text` into `g_menuNotificationTexts[slot]` (`0x004BD690`, array of 10 256-byte buffers) via `strcpy`.

### Signature

```c
void Menu_AddNotification(const char *text, double timeout);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters:
  - `const char *text`: Pointer to null-terminated notification string.
  - `double timeout`: Notification display duration in seconds (64-bit IEEE-754 float).
- Return value: `void`
