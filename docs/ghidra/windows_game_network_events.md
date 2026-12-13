# Windows Game Network Host Event Processor

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Game_ProcessNetworkHostEvents` (`0x00417D20`, RVA `0x17D20`) located in `platform.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00417D20` (RVA `0x17D20`)
- **Code Size**: 366 bytes
- **FPO Data**: `(366, 25, 0, 4622)`
  - Frame pointer omitted, 25 dwords (100 bytes) stack space allocated for message formatting, 0 params, 2 saved registers (`ebx`, `ebp`)
- **SHA-256**: `ae3c731397a3bd4937f018017d5142961d0d0963b708aa18072e398beb4075a8`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Game_ProcessNetworkHostEvents(void)`
- **Classification**: `production_code` (network game lifecycle, host disconnect and restart notifications, player quit state updates)

---

## 2. Global Variable Context and Memory Layout

The routine interacts with several global variables in `.data` and `.rdata`:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x0054F97C` | `g_gameNetworkEventCode` | `volatile int32_t` | Incoming multiplayer network event code (100 = Host Quit, 101 = Host Restart, 102 = Player Quit) |
| `0x005532AC` | `g_gameHostQuitFlag` | `volatile int32_t` | Flag indicating the host has disconnected/quit |
| `0x00563CE4` | `g_gameHostRestartFlag` | `volatile int32_t` | Flag indicating the host is restarting the game session |
| `0x0054F9A8` | `g_gameQuittingPlayerIndex` | `volatile int32_t` | Zero-based index of player associated with event 102 |
| `0x006036F0` | `g_gamePlayerQuitFlags` | `volatile int32_t[8]` | Per-player quit status flags (1 if player has left) |
| `0x00552FFC` | `g_pGamePlayers` | `uint8_t * volatile` | Pointer to array of 76-byte (`0x4C`) player structures (name at `+0x3C`) |
| `0x005DAFFC` | `g_pGameRacerStates` | `uint8_t * volatile` | Pointer to array of 18508-byte (`0x484C`) vehicle state structures |
| `0x00639933` | `g_gameLanguageId` | `volatile int32_t` | Active language index (`0` = English, `1` = German, `2` = Italian, `3` = Spanish, `4` = Swedish) |
| `0x00495BE8` | `s__s_HAS_QUIT_THE_GAME_00495be8` | `const char[750]` | 5-language localized string table (150 bytes per language: `%s HAS QUIT THE GAME` at +0, `HOST HAS QUIT THE GAME` at +50, `HOST IS RESTARTING GAME` at +100) |

---

## 3. Algorithm Walkthrough

The routine inspects `g_gameNetworkEventCode` and processes three specific network event cases:

1. **Host Quit Event (`100` / `0x64`)**:
   - Checks if `g_gameHostQuitFlag == 0`.
   - Computes localized string pointer: `s_HOST_HAS_QUIT_THE_GAME_00495c1a + g_gameLanguageId * 0x96`.
   - Calls `Race_AddNotification(text, 0x50, 8, -1)`.
   - Sets `g_gameHostQuitFlag = 1`.

2. **Host Restart Event (`101` / `0x65`)**:
   - Checks if `g_gameHostRestartFlag == 0`.
   - Computes localized string pointer: `s_HOST_IS_RESTARTING_GAME_00495c4c + g_gameLanguageId * 0x96`.
   - Calls `Race_AddNotification(text, 0x50, 8, -1)`.
   - Sets `g_gameHostRestartFlag = 1`.

3. **Remote Player Quit Event (`102` / `0x66`)**:
   - Checks if `g_gameHostQuitFlag == 0` and `g_gamePlayerQuitFlags[player_idx] == 0`.
   - Retrieves the quitting player's name from `g_pGamePlayers + player_idx * 0x4C + 0x3C`.
   - Formats localized message using `sprintf(msg, format, player_name)`.
   - Calls `Race_AddNotification(msg, 0x50, 8, -1)`.
   - Updates racer state table at `g_pGameRacerStates + player_idx * 0x484C`:
     - Sets field `+0x528` (quit / eliminated flag) to 1.
     - Sets field `+0x374` (active status) to 0.
   - If `player_idx == 0` (the host player quit), sets `g_gameHostQuitFlag = 1`.
   - Sets `g_gamePlayerQuitFlags[player_idx] = 1`.

---

## 4. Verification Evidence

- Implemented in `decomp/src/platform.c` and declared in `decomp/include/platform.h`.
- Validated via `tools/verify_platform.py` in differential Unicorn emulation against authentic `IGN_WIN.EXE`:
  - 30 comprehensive differential cases covering event codes 100, 101, 102, inactive codes, varying host flags, quitting player indices 0..7, previous quit flags, all 5 language IDs (0..4), string buffer formatting, and racer state memory writes.
  - Zero state mismatches across all global variables and memory buffers.

## Native instruction match and linked frame

The identity-first Ghidra reads agree with the authenticated 366-byte PE
extent and the two calls at VA `0x4174FF` and `0x4175C9`. Both calls
come from the game state dispatcher. The dispatcher's continuation and
the handler's 29 relocation sites retain their established address
correspondences.

The initial C body had the original extent and differed by six bytes in
the departure path. VC++ 4.2 exchanged ECX and EDX while computing the
player-name pointer and loading the language and event-table bases.
Changing the C arithmetic, declarations and optimization pragmas left
the register differences or changed the extent. The symbolic assembly
retains the original register schedule, volatile rereads and publication
order. The existing settings type supplies the language-field offset.

The 14-byte prologue allocates 100 bytes, reads and tests the event code,
and saves EBX and EBP. The single return restores both registers and the
stack adjustment. EBP serves as a working register. Code-order validation
checks the complete matching contribution, both frame boundaries, the
authenticated FPO record and the compiler's placeholder. Production
binding changes only the existing COFF debug row in the link copy.
