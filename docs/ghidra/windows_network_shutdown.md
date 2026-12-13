# Windows multiplayer session and transport routines

The standard `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and image base `0x00400000`. Local Ghidra 12.2 MCP verified that program and
inspected the multiplayer session and transport cluster (`RVA 0x59E10..0x5A3B5`
and callback `RVA 0x5ACD0`). Original source filename and compiler are unknown.

| C89 symbol | RVA | VA | Bytes | FPO | SHA-256 |
| --- | --- | --- | --- | --- | --- |
| Network_CloseSession | 0x59E10 | 0x00459E10 | 97 | (97, 0, 0, 0) | d6e9a50b53d9511ddb4d78f5447c120bb2c5c1b081b9337314f0416f9d03a578 |
| Network_PollPlayers | 0x59E80 | 0x00459E80 | 683 | (683, 12, 0, 5139) | 41dc7e505c7a1adc773efad319a2511b94c6ee4fc09f3919e93e42c9f3e3da68 |
| Network_GetConstantTwo | 0x5A130 | 0x0045A130 | 6 | (6, 0, 0, 0) | 7140f35dee6220b79b12aecc27acf5105bf3b77d1588e89fce345de7c16c72b7 |
| Network_Send | 0x5A140 | 0x0045A140 | 168 | (168, 0, 3, 0) | 19b0b24d85acb89cb644aa4015edfb939b351563105b8ade6308b878f7cc7ea3 |
| Network_Receive | 0x5A1F0 | 0x0045A1F0 | 184 | (184, 1, 4, 5132) | ca3f42e959016174143b3c71f46aa3a8b3bde132fa295d63bf1f8df152558ecc |
| Network_HandleSystemMessage | 0x5A2B0 | 0x0045A2B0 | 96 | (96, 0, 3, 0) | 9139558813851c5fa66850a6933de5d5730927f5c753c29c871bfaccb1b75394 |
| Network_ResolveSenderSlot | 0x5A310 | 0x0045A310 | 166 | (166, 0, 5, 261) | 1079ef9f2e72b1226dfc9b5c0caebfbad0e42c26660da0ed9c4d0db343516877 |
| Network_EnumPlayersCallback | 0x5ACD0 | 0x0045ACD0 | 125 | (125, 0, 5, 521) | a5cae4ffd8cc7e1b35ca2c7bcb2c360a17463ce8b1ecf3cb6ee208d6e90649f2 |

`Network_CloseSession` (`RVA 0x59E10`) returns 1. When the session pointer at
VA `0x004BAB04` is non-NULL and the shared multiplayer mode at VA `0x0050F9E4`
is 3 or 4, it invokes stdcall vtable slots `+0x24` (`DestroyPlayer`), `+0x10`
(`Close`), and `+0x08` (`Release`), passing the local player ID at VA
`0x0050F874` to the first, then clears `0x004BAB04`. In all modes it clears
`0x0050F9E4` and `0x004BAB00`.

`Network_EnumPlayersCallback` (`RVA 0x5ACD0`) is a 5-argument `__stdcall`
callback returning 1. When `g_networkEnumCount` (`VA 0x004BAAFC`) is below 23,
it stores `player_id` in `g_networkEnumPlayerIds` (`VA 0x0050F8D8`), copies
`short_name` and `long_name` into `g_networkEnumShortNames` (`VA 0x0050FC70`,
stride 20) and `g_networkEnumLongNames` (`VA 0x0050FA90`, stride 20), and
increments `g_networkEnumCount`.

`Network_PollPlayers` (`RVA 0x59E80`) returns `0xFFFE` unless `g_networkMode`
is 3 or 4 and `g_pNetworkSession` is non-NULL. It resets `g_networkEnumCount`,
calls vtable `+0x30` (`EnumPlayers(session, 0, Network_EnumPlayersCallback, 0, 0)`),
returns `0xFFFF` on nonzero HRESULT, calls vtable `+0x38` (`GetCaps`) into a
40-byte `DPCAPS` frame (`dwSize = 0x28`), updates `0x0050F860..0x0050F870`,
reconciles enumerated IDs against the 23-slot active table (`0x0050F7A8`,
`0x0050F808`, `0x0050F878`, `0x0050F938` stride 100), and queries vtable
`+0x4C` (`GetPlayerCaps`) for newly joined slots before returning
`g_networkPlayerCount` (`VA 0x004BAAF8`).

`Network_GetConstantTwo` (`RVA 0x5A130`) returns 2. `Network_Send` (`RVA 0x5A140`)
validates `g_networkMode` (3 or 4) and `g_pNetworkSession`, maps `target_slot < 0`
to target ID `0` or requires `g_networkPlayerActive[target_slot] != 0`, and
calls vtable `+0x54` (`Send`), mapping `0` to `0`, `0x8877001E` (`DPERR_BUSY`)
to `0xFFFD`, and other results to `0xFFFF`. `Network_Receive` (`RVA 0x5A1F0`)
loops over vtable `+0x44` (`Receive` with flags `1`), dispatching sender `0`
to `Network_HandleSystemMessage` (`RVA 0x5A2B0`) and nonzero senders to
`Network_ResolveSenderSlot` (`RVA 0x5A310`), copying `copied_length` bytes to
the caller buffer and storing line `0x16B` into `g_fileErrorLine` (`VA 0x004BAB34`).

`uv run python tools/verify_network_shutdown.py --record` compiles the complete
C89 network module and shared state in the focused PE32 DLL and runs 569
original/C emulated pairs across all 8 routines (including 13 callback-induced
fault prefixes).

This is a bounded emulation contract, not a real DirectPlay session, native
Windows execution or whole-game acceptance. Concurrency, arbitrary invalid
vtable addresses, original compiler, raw/instruction equivalence, startup,
interactive menus, audio and races remain unproven.
