# Ignition (1997) `.AIS`, Diagnostic Logs & DirectPlay Wire Packets

## 1. `CARS/TEST.AIS` (AI Vehicle Tuning — 1,398 bytes)

`CARS/TEST.AIS` on the retail disc is a CRLF plain-text tuning file defining seven entries (`car 1` .. `car 7`), each with nine named parameters:

```text
car 1

acc             .95
carebed         .80
caresight       .75
careother       .50
maintain        .75
aggr            .30
sight           6
curveinflu      .55
slopeinflu      .75
```

`IGN_WIN.EXE` keeps the literal `"CARS\\TEST.AIS"` in `g_menuSplineDumpText` ([`decomp/src/menu.c`](../../decomp/src/menu.c#L4349)) without opening it at runtime. Instead, [`Race_LoadTrackSplines`](../../decomp/src/track_spline_load.c#L17-L140) (VA `0x00414E40`) copies its compiled-in 11-row × 9-double table `g_trackSplineModelTuning[11]` into each racer's 124-byte `g_pRacerStats` record, scaling `values[0]` (`acc`) by `0.7` (tier `1`) or `0.4` (tiers `2`/`3`) according to `ign_win.btz` `+0x00C` and truncating `values[6]` (`sight`) to `int32_t` at `stats + 72`.

---

## 2. Diagnostic & Log Text Outputs

* **`ailists.txt` ([`Menu_DumpAISplineLists`](../../decomp/src/menu.c#L4353), VA `0x004161C0`):** Dumps `g_pTrackSplinePointers[i]` as:
  ```text
  appsEnv[%d]:	0x%.8x points to:  0x%.8x(type%3d)...  NULL
  ```
* **`Default.fil` ([`decomp/src/log.c`](../../decomp/src/log.c)):** Default log filename stored in `g_logFileName[32]` (VA `0x004BAB88`), enabled when `g_logWriteToFile` (VA `0x004BAC8A`) equals `1`. (`boot.log` appears only in legacy `decomp/src/main.c`.)

---

## 3. DirectPlay Multiplayer Wire Packets

Transport goes through `Network_Send` (VA `0x0045A140`) and `Network_Receive` (VA `0x0045A1F0`) in [`decomp/src/network_transport.c`](../../decomp/src/network_transport.c). All messages are little-endian and begin with a 32-bit `type` word. See [menu-ready.md](../ports/menu-ready.md) and [windows_game_network_events.md](../ghidra/windows_game_network_events.md) for barrier and event semantics.

| Type | Size (bytes) | Direction | Structure / Contents | Source Reference |
| ---: | ---: | :--- | :--- | :--- |
| **`1`** | 8 | Host → Peer | `{ uint32_t type = 1; uint32_t slot; }` (`slot = i + 1`). | `Menu_NetworkLobbyTick` (`0x0040CEC0`) |
| **`3`** | 4 | Peer → Host | Start-ready request (`Menu_WaitForStartReady`, RVA `0xD5C0`). | `decomp/src/menu.c` |
| **`4`** | 4 | Host → Peers | Start-ready broadcast reply (`Menu_WaitForStartReady`, RVA `0xD5C0`). | `decomp/src/menu.c` |
| **`5`** | 198 | Peer ↔ Host | `MenuRaceStatePacket` (in-race sync): `type`, `uint16_t` `player_index`, `command`, `event`, `event_player`, racer words (`0x0008..0x05A8`), camera words (`0x0028..0x01CC`), and 6 trailing flag bytes (`+0xC0..0xC5`). | [`menu.h`](../../decomp/include/menu.h#L642-L700) |
| **`6`** | 244 | Host → Peers | `MenuLobbySettingsPacket`: `type`, `track`, `field_0c`, `field_14`, `difficulty`, `players`, `active_count`, `player_flags[8]`, `cars[8]`, `options[8]`, `char names[8][15]`. | [`menu.c`](../../decomp/src/menu.c#L15172-L15182) |
| **`7`** | 27 | Peer → Host | `MenuLobbyPlayerPacket` (first 27 bytes sent): `{ int32_t type = 7; int32_t car; int32_t flag; char name[15]; }`. | [`menu.c`](../../decomp/src/menu.c#L15177-L15301) |
| **`8`** | 4 | Host → Peers | Race launch trigger (`g_menuNetworkPacketBuffer[0] = 8`). | `Menu_SyncMultiplayerTransition` (`0x0040D200`) |
| **`9`** | 4 | Peer → Host | Load-ready request (`Menu_WaitForLoadReady`, RVA `0xD3D0`). | [menu-ready.md](../ports/menu-ready.md) |
| **`10`** | 4 | Host → Peers | Load-ready broadcast reply (`Menu_WaitForLoadReady`, RVA `0xD3D0`). | [menu-ready.md](../ports/menu-ready.md) |

### In-Race `event` Codes (`MenuRaceStatePacket.event`, `+0x08`)

Processed by `Game_ProcessNetworkHostEvents` (VA `0x00417D20`, [windows_game_network_events.md](../ghidra/windows_game_network_events.md)):

* **`100`:** Host departure.
* **`101`:** Host restart.
* **`102`:** Player departure (`event_player` mapped via `Menu_FilterCarIndex`).
