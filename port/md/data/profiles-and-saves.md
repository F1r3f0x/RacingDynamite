# Profiles and Saves (`profile.hpp`, `enhanced_save.hpp`, `launcher_config.hpp`)

## Intent

Share progress, unlocks, best times, and ghosts between Original, Classic 3Dfx, and Enhanced Edition in one `<profile>/` directory while keeping binary saves 100% compatible with `IGN_WIN.EXE`.

## Layout

- `<profile>/IGN_WIN.BTZ`: untouched 1,431-byte version-30 retail binary settings, unlocks, key bindings, and records (Original + Classic 3Dfx + Enhanced).
- `<profile>/GHOSTS/*.GST`: untouched 302,412-byte Time Trial ghosts for the 7 retail tracks (Original + Classic 3Dfx + Enhanced).
- `<profile>/enhanced.json`: versioned (`schema_version = 1`) display, frame-rate, interpolation, rendering settings (including `tfx_effects` and `texture_filter_3d`), the ordered `enabled_packs` list, and optional `track_overrides` and `car_overrides` (Enhanced only; Classic 3Dfx never reads or writes this file). Do not save command-line pack or track-overlay paths.
- `<profile>/enhanced_save.json`: versioned (`schema_version = 1`) Enhanced progression (`unlocks`, `track_records`, `championships`, and isolated Phase 7 `custom_content` sessions, records, and ghost metadata) (Enhanced only).
- `<profile>/enhanced_ghosts/`: isolated Time Trial `.GST` ghost directory for Phase 7 custom track and custom car sessions (Enhanced only).
- `<profile>/tracks/<id>/`: non-destructive track overlays and spline projects (`track.json`, optional `spline.json`, and `<BASE>.{PLC,MSH,SRF,TRI,POS}`).
- `<profile>/track_editor_imgui.ini`: saved Dear ImGui docking layout for the in-game Track Editor.
- `<pref>/launcher.json`: versioned (`schema_version = 1`) asset root, music/TOC paths, optional `tfx_dir` and `tfx_valid` 3Dfx patch fields, source kind, and validation timestamp (Launcher).

## Tricky Aspects

- Enhanced must keep the Original display values from profile load. Save shared progress and controls with the original resolution and both screen size fields. Keep changes to the Enhanced Classic display in the sidecar.

- **Atomic writes**: Write `.BTZ`, `.GST`, and all JSON sidecars to a temporary file, then replace the target with `rename()`. This prevents corrupt saves on crash.
- **Safe ghost reset**: `Profile::store(..., reset=true)` pins `<profile>/GHOSTS` with `open(..., O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC | O_PATH)`. It removes the 7 retail ghost filenames with `unlinkat()` in `ghost_reset_order` so symlink redirection cannot delete outside files.
- **Never extend `IGN_WIN.BTZ`**: Put every new setting or progression field in `enhanced.json` or `enhanced_save.json`. Do not use binary `.BTZ` padding or unread slots.

## References

- [BTZ format](../../../docs/formats/btz.md)
- [GST format](../../../docs/formats/gst.md)
- [Enhanced Edition plan](../../../docs/enhanced_edition_plan.md)
