# Launcher and App Shell (`port/launcher/`, `port/apps/racing_dynamite/`)

## Intent

Ship one player executable (`racing_dynamite`) that validates or extracts retail assets once, shows a 5-option Pre-Game Main Menu, and launches Original Edition, Classic 3Dfx Edition, Enhanced Edition, or the in-game Track Editor (WIP).

## Design Decisions

- **Startup flow**: Resolve the asset and audio paths before you select a UI. Run Launcher when interactive startup cannot find valid assets or when `--launcher` is set. Then show the Pre-Game Main Menu (`Play Original`, `Play Classic 3Dfx`, `Play Enhanced`, `Track Editor (WIP)`, `Exit`). Highlighting `Play Classic 3Dfx` previews the 3Dfx `TEST.PFM` backdrop when `.TFX` files are available; activating it without valid `.TFX` files plays an error sound and shows a notice directing the user to Launcher or `--3dfx-dir`. Selecting `Track Editor (WIP)` attaches the Dear ImGui editor session to `UiHost` and returns to the Pre-Game Main Menu when closed. `--mode original|3dfx|enhanced|editor` skips the Main Menu (`--mode 3dfx` fails closed with exit code `1` when `.TFX` files are missing). `--track 0..6` selects the initial editor track. `--track-overlay DIR` loads a track overlay directory in Enhanced mode. `--3dfx-dir DIR` selects a 3Dfx `.TFX` patch directory explicitly. Scripted runs skip both menus unless you request Launcher.
- **Settings isolation**: Keep Enhanced Settings strictly inside Enhanced Edition (`F2`, Gamepad `Back`, or `Options -> Graphics`). Never show them in the Pre-Game Main Menu or Original Edition.
- **Read-only retail media**: Use an existing asset directory in place for reads only. Extract Retail CD, ISO-9660, CUE+BIN, or GOG files to a new private directory under the SDL preference directory. Check the new files separately. When the user selects Continue, replace `launcher.json` atomically. Keep the previous installation. Remove only the new import if the operation fails or the user cancels it.
- **Optional 3Dfx patch import**: Launcher can import a 3Dfx patch folder into `<pref_dir>/3dfx` via a staged swap. Copy only the 13 validated `.TFX` files, skip `.exe`, `.dll`, and document files, and leave retail `data/` read-only. Persist optional `tfx_dir` and `tfx_valid` fields in `launcher.json`.
- **Music without a physical CD**: Stream `.flac`, `.ogg`, `.wav`, or `.mp3` via `libsndfile` using `<assets>/toc.json` or `--music-dir`. Folder mode builds a CD TOC automatically.
- **Multiplayer**: Direct LAN/loopback TCP (`--host`/`--join` or the Network Game dialog) replaces DirectPlay without changing core race packet rules.

## Tricky Aspects

- Screenshot files (`IGN%d.TGA`) in `main.cpp` use `wbx` exclusive create loops so new sessions do not overwrite earlier captures even though the original counter starts at `IGN0.TGA`.
- Use `--assets` first, then a valid installation from `launcher.json`, then `build/port-assets` for local development. Use saved audio paths only with the saved installation. Use `--music-dir` first for audio.
- Let the file dialog callback finish during the SDL call or after the Launcher closes. Keep the callback data valid until completion.
- When Original Edition starts, read the list of connected joysticks. The Main Menu can consume the initial SDL events. Register each SDL device ID only once.

## References

- [Enhanced Edition plan](../../../docs/enhanced_edition_plan.md)
- [Project README](../../../README.md)
