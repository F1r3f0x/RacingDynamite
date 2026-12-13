# Windows frontend caller and shared-state bindings

The standard Windows `IGN_WIN.EXE` has image base `0x400000` and SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Existing authenticated Windows routine evidence, local discard-only Ghidra
inspection and original instruction execution establish these bindings. DOS
interfaces are not used to determine the Windows calls.

| Caller RVA | Callee RVA | Production binding |
|---|---|---|
| `12230` | `172B0` | `Game_ProcessFrame` → `Game_StateDispatcher` |
| `172B0` | `29A0` | Integer `Menu_InitMenuData` result, tested in EAX |
| `29A0` | `3E80` | Return the actual `Menu_InitAssets` result |
| `4610` | `59E10`, `59E80` | Network close and player polling |
| `172B0` | `3E6C0`, `3EDF0` | Race presentation thunk and wrong-way warning |
| `172B0` | `5B5C0` | `Log_Printf` |

The old call names left unresolved symbols even though the callees were already
reconstructed. The dispatcher also referenced a second name for VA `5285C0`;
this now uses the race module's existing `g_ActiveVehicleIndex`.

Six race-ordering cells previously existed only in validation fixtures. The
production race module now owns the double at VA `5285D8`, DWORDs at `553068`,
`552F54`, `6035E0`, `5530E0`, and the pointer at `563D7C`. Authentic PE section
bounds establish loader zero initialization. Existing focused race and shared
builds must reuse those definitions. Platform-only fixtures still explicitly
model external race state. The legacy `main.h` declarations for `g_pTrackCOL`
and `g_SplitScreenMode` use the independently verified race-owned qualifiers.

The `29A0` declaration and source now return an integer. Its final call leaves
EAX intact, and the dispatcher tests it at VA `4172E3`. Original file-reading,
font-spacing and camera-option descriptions have also been corrected in the
[initializer evidence](windows_menu_init_menu_data.md); those corrections do
not change the already reconstructed operations.

## Validation scope

`tools/verify_frontend_caller_bindings.py` compiles whole production platform,
game-state, menu and network modules and compares 174 caller-root pairs:
60 frame/dispatcher, 36 persistent WinMain (12 each for ticks, exit/cleanup and
race-load dispatch), six initializer/actual-assets, and 72 menu/network pairs.
It counts actual child entries and requires zero calls to replaced boundaries.
File-header bytes and named pointer targets are checked before normalization.
The two DLLs and per-case report are retained together as one proof artifact.
The separate existing platform contract retains its DEV-016 mismatch diagnostic.

OS, graphics, input, audio, menu and race-load dependencies remain modeled in
these scoped paths. The menu/network dialog and COM methods are modeled.
The original poll entry passes a pointer to uninitialized private stack context;
its callback does not read that context. Private context contents and private
file-header pointer identity are excluded, with named pointer identities and
file-header contents checked separately. DEV-016 remains an explicit known
dispatcher mismatch, not an equivalent case. A diagnostic production link still
has unresolved functions/imports; it is not a reconstructed executable.
Native interactive menus, instruction equivalence and whole-game acceptance
remain open.
