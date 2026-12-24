# Launcher and App Shell (`port/launcher/`, `port/apps/racing_dynamite/`)

## Intent

Ship one player executable (`racing_dynamite`) that validates or extracts retail assets once, shows a 3-option edition picker, and launches Original or Enhanced Edition.

## Design Decisions

- **Startup flow**: Run Launcher only when assets are missing/invalid or `--launcher` is set. Then show the Pre-Game Main Menu (`Play Original`, `Play Enhanced`, `Exit`). `--mode original|enhanced` skips the Main Menu.
- **Settings isolation**: Keep Enhanced Settings strictly inside Enhanced Edition (`F2`, Gamepad `Back`, or `Options -> Graphics`). Never show them in the Pre-Game Main Menu or Original Edition.
- **Read-only retail media**: `port/launcher/` extracts from Retail CD, ISO-9660, CUE+BIN, or GOG installers into `assets_dir` and validates files. Never modify original installation media.
- **Music without a physical CD**: Stream `.flac`, `.ogg`, `.wav`, or `.mp3` via `libsndfile` using `<assets>/toc.json` or `--music-dir`. Folder mode builds a CD TOC automatically.
- **Multiplayer**: Direct LAN/loopback TCP (`--host`/`--join` or the Network Game dialog) replaces DirectPlay without changing core race packet rules.

## Tricky Aspects

- Screenshot files (`IGN%d.TGA`) in `main.cpp` use `wbx` exclusive create loops so new sessions do not overwrite earlier captures even though the original counter starts at `IGN0.TGA`.
- `resolve_default_assets_dir` checks explicit `--assets`, then saved `launcher.json`, then falls back to `build/port-assets` for local development.

## References

- [Enhanced Edition plan](../../../docs/enhanced_edition_plan.md)
- [Project README](../../../README.md)
