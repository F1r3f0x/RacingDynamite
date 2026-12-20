# Pure C port: `Menu_DrawPageFrame` (`0x9fb0`)

`Menu_DrawPageFrame` (`0x9fb0`, original 6,127 bytes hybrid C + inline assembly in
`decomp/src/menu.c`) is now assembly-free pure C (6,136 bytes compiled under
pinned VC4.2 `/TC`).

## Change and preserved behavior

- Replaced the sole remaining inline `__asm` macro (`FRAME_ROTATE`) with explicit `volatile double` intermediate steps (`_dt * g_menuFrameRotationFactors.units`, then `* factor`, then `(int32_t)(uint32_t)(int64_t)` conversion).
- All existing pure C page handling remains unchanged: editor key restore, empty-name normalization, CD track cap, joystick enables, dirty sprite rebuilds (car, track, flags), script preview frame update, credit title sprites, shade blits, rotating car models, network lobby page (`8`), and border draws.

## Verification

- Differential contract `menu-draw-page-frame-v1` (`tests/menu_draw_page_frame/run.py`) extracts the compiler-emitted `.rdata` float constants from `menu.obj` and passes 15/15 cases byte-for-byte against original `0x409fb0`, 14/15 mutation detections (`keys[14] = 250` -> `251`), and native caller `0`/`86`.
- Result: `build/menu-draw-page-frame/a2ab8ac3e2494670bd59d707524d2fd5/result.json`.
- All 6 existing `Menu_DrawPageFrame` dependent contracts passed unmodified (`menu_car/run.py`, `menu_script_frame/run.py`, `menu_records/run.py`, `menu_apply_settings/run.py`, `network_menu/run_lobby.py`, `menu_background/run.py`).
- Excluded: unmasked FP exceptions, arbitrary invalid item pointers, and end-to-end gameplay.
