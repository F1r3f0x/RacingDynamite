# Pure C port: `Menu_Tick` (`0x2c00`)

`Menu_Tick` (`0x2c00`, original 3,307 bytes assembly in `decomp/src/menu.c`) is now
implemented in assembly-free pure C (3,797 bytes compiled under pinned VC4.2 `/TC`,
net -595 lines in `decomp/src/menu.c`).

## Preserved behavior

- Early return of `g_menuUnknown4be5a0` when `g_menuSubState != 0`.
- Multi-step `g_menuDeltaTime` loop with fractional final step (`g_menuStepDeltaTime`), joystick page skips, button/axis edge latches, and deadzone `0x19`.
- CDP timer progression (`g_menuTimer850`, `g_menuTimer560`), frame decode/wrap loop, end-of-stream advance through all 6 slots, palette updates, view distance trigger (`1312.56`), and completion voice release (`1335.6`).
- Idle animation (`g_menuTimer598`), wave timer (`g_menuTimer5a8`), settings timer (`g_menuTransitionTimerA`, exit `3`), multiplayer timer (`g_menuTransitionTimerStorageB`, exit `2`, preserving the `network_state != 2` / `ready == 1` sync gate).
- Controller/notice/preview timers, CD polling and track selection (`-1` random, `0` -> `7`, explicit), master volume (`* 6553`), `g_menuStartupTables.resources.flag_47dc48` intro-voice branch (preserving the exact `mov eax, [...]` / `mov dword ptr [...], 0` operand pattern), and 6-slot `Menu_FreeCdpBuffers` helper.
- Preview update (`-1` triggers `Menu_SetViewDistanceA(0, 6)`), preview adjustment, three clamped transition waves, notification draw, flip, and `g_menuUnknown4be72c` increment.
- Explicit NaN-bit unordered float comparisons (`Menu_LtOrUnord`, `Menu_LeOrUnord`) and signed-zero timer activity checks (`Menu_StoredDoubleNonZero`, `Menu_DoubleBitsNonZero`).

## Verification

- Differential contract `menu-tick-v1` (`tests/menu_tick/run.py`) binds the 7 static helpers out of `menu.obj` and passes 20/20 cases byte-for-byte against original `0x402c00`, mutation detected (`substate != 0` return `g_menuUnknown4be5a0` -> `+ 1`), and native caller `0`/`86`.
- Result: `build/menu-tick/c03849a3e39546a4a05bc56993c047d8/result.json`.
- All 10 existing `Menu_Tick` dependent contracts passed unmodified (`transition_wave/run_menu.py`, `network_menu/run_sync.py`, `network_menu/run_poll.py`, `menu_vehicle_update/run.py`, `menu_cdp/{run_blend,run_open,run_frame}.py`, `menu_setup/run_assets.py`, `menu_apply_settings/run.py`, `game_state_dispatcher/run.py`).
- Excluded: unmasked FP exceptions, arbitrary faulting pointers, and end-to-end gameplay.
