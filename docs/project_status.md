# Project Status, Roadmap & Behavioral Coverage

This document tracks the current status of Racing Dynamite across the Windows pure C oracle (`decomp/`), the native Linux/ARM64 C++20 port (`port/`), and the reviewed behavioral coverage notes.

## Project status

| Area | Status | Notes |
| --- | --- | --- |
| Pure C port (Windows oracle) | **803 / 803 complete** | `355` inherited pure C, `448` behaviorally accepted, `0` remaining (`0` assembly, hybrid, C++, or unreviewed C). |
| Native Linux port (`x86_64`) | **Phases 7 & 8 complete** | **803 functions**: `498` verified, `254` partial, `51` missing (`0` live-reachable missing); **21/21** CTest (`18` core/SDL + `3` launcher/enhanced) across Clang Release, Clang ASan/UBSan, and GCC Release. See [docs/linux_inventory.md](linux_inventory.md). |
| Enhanced Edition & Launcher | **Implemented & verified** | Phases 1–4 + bit-exact `GL_RG8UI` OpenGL 3.3 Core race renderer + OpenGL 3.3 3Dfx Glide pipeline (`.TFX` import/composition, Classic 3Dfx Edition `Play Classic 3Dfx` / `--mode 3dfx`, Enhanced `3DFX EFFECTS` / `3D TEX FILTER` toggles, `decomp/3DFX/` reference decompilation) with zero edits to `port/core/` or existing `decomp/`; Hor+ widescreen, arbitrary resolutions, instant in-race Original ↔ Enhanced graphics toggle (`F1` / Gamepad `R3`), physics-preserving high-FPS interpolation, seam-seal pass, Software-vs-GL `800×600` parity checks, and `274.5 FPS @ 1080p` / `153.4 FPS @ 1440p` / `73.3 FPS @ 4K` (CANADA Release benchmark). See [docs/enhanced_edition_plan.md](enhanced_edition_plan.md). |
| In-Game Track Viewer & Editor | **Work in Progress (WIP)** | Integrated Dear ImGui 3D Track Viewer/Editor (`TRACK EDITOR (WIP)` / `--mode editor`) with zero edits to `port/core/` or `decomp/`: 3D overlays, retail track editing, Material Painter, Geometry tool (Auto-Bridge Gap, primitives, click-to-plot, multi-face copy/move, vertex grab/snap), 3D Translate/Rotate/Scale gizmos, fast `.SRF` rebuild, non-destructive `<profile>/tracks/` overlays (multiple saves + Fixed Standard versions), instant 36 Hz `F5` playtest, spline ribbon creator, and in-app Tool Guide & Manual. Pending: full `.POS` animation authoring. See [docs/track_architecture_and_editor.md](track_architecture_and_editor.md). |
| Portable 80-bit math (`SoftExt80`) | **Verified on `x86_64` (ARM64-ready)** | Zero-dependency IEEE-754 binary80 (`-DRD_SOFT_EXT80=ON` / `--soft-ext80`, auto-enabled on ARM/non-x86); `0` ULP arithmetic, `<=1` ULP trig, `0` x87 instructions in `librd_core.a`, `9/9` math/race replays PASS, `1,378/1,378` exact AI on 45s Canada Pursue. See [docs/soft_ext80.md](soft_ext80.md). |
| Tracked binary inventory | **1,152 functions** | `803` reconstructed (`802` game, `0` unknown, `1` thunk) + `349` analyzed CRT functions. |
| Symbol readability | **Complete** | `0` raw `sub_*`, hex-suffixed partial names, or `g_menuStateSlot*` globals in `decomp/` or tracked `symbol_name` entries; `456` symbols mapped in [`tracking/renames.json`](../tracking/renames.json). See [symbol rename remediation](symbol_renames.md). |
| Documentation sync | **Complete** | `docs/ghidra/`, `docs/ports/`, and `docs/formats/` updated to canonical names; `docs/symbol_renames.md` summarizes the 4-commit series and VC4.2 `/O2` pins. |
| Gameplay smoke testing | **In progress** | Earlier paired runs completed a Championship race (`fafe6a2`, `3144784`) and loaded an original `.GST` ghost (`82515167`); full parity at current `HEAD` remains open. See [Windows gameplay smoke tests](game_smoke.md). |
| Build & contract verification | **Verified** | Full staged pre-commit hook qualifies all 803 functions via VC4.2 `/TC` compilation, full link, and 448 differential/native replays (`project_bytes` ~79.4%, `fixture_bytes` ~27.5%). |

## Roadmap

1. **Gameplay & parity verification at current `HEAD`** ([`docs/game_smoke.md`](game_smoke.md))
   - Run paired original vs. pure C smoke tests through full race completion, results, Championship progression, and menu return.
   - Investigate the capture/display-mode difference (`320×200` original vs. `1024×768` with `320×200` upper-left game region) with display mode/window/surface tracing.
   - Perform human listening checks for audio fidelity, verify `.GST` ghost save/load parity with `tools/port_ghost_diff.py`, and expand coverage across tracks, vehicles, weather, and multiplayer.
2. **Final naming & codebase hygiene**
   - All 60 `g_menuStateSlot*` globals, 25 confirmed `g_menuSettingSlot*` macros, 28 `MenuPersistentSettings` struct fields, and all 19 previously `unknown`-classified functions now have domain names/classifications; unused `decomp/src/lisa_attribute_line_body.h` and legacy unlinked DOS (`MAINDOS.EXE`) source/header files and mixed-header DOS declarations have been removed, and `ChaseCameraConfig`, `RacerAiStats`, and `GamePlayerDescriptor` are typed in `decomp/include/race_structures.h`.
   - Only 9 write-only unread `ign_win.btz` default slots (`g_menuSettingSlot05, 15, 16, 22, 27, 28, 30, 31, 34`) and `unknown_4bf5bc` remain indexed in `menu_settings.h` (no runtime readers in `IGN_WIN.EXE`).
   - Keep `decomp/src/` clean and readable without altering verified VC4.2 `/O2` behavior (mindful of the ordering pins documented in [`docs/symbol_renames.md`](symbol_renames.md#vc42-o2-ordering-pins)).
3. **Cross-platform portability & future enhancements**
   - Compare the native SDL3 game with the VC4.2 Windows build across the remaining gameplay and rendering cases.
   - Keep any enhancements (higher resolutions, widescreen, bug fixes, modding support) strictly separate from faithful original-behavior mode.

Historical planning notes live in [`docs/roadmap.md`](roadmap.md) and [`docs/windows_playable_roadmap.md`](windows_playable_roadmap.md).

## Behavioral coverage notes

Run `python tools/port_status.py` in a qualified checkout for live progress counts.
Each behavioral acceptance includes comparisons with the original executable and a native caller test.
The following notes describe what each test covers and where coverage ends.

- **Rendering and color**
  [Textured polygon batch](lisa_batch_port.md) · [Points, rectangle clear and lookup triangles](ports/lisa-lookup.md) · [Sprite and triangle viewports](ports/sprite-viewport.md) · [Triangle draw lists](ports/draw-list.md) · [Depth buckets](ports/lisa_depth_buckets.md) · [Palette bands](ports/color-bands.md) · [Palette arithmetic](ports/color-rgb.md) · [Table initializers](ports/table-initializers.md) · [Race transparency table](ghidra/windows_color_generate_transparency.md) · [Shade blit and frame presentation](ports/race-shade.md) · [Surface clear and recovery](ports/surface-clear-restore.md) · [Surface blit and shutdown](ports/surface-blit-shutdown.md) · [Surface lock](ports/surface-lock.md) · [Surface pixel copy](ports/surface-pixel-copy.md)
- **Menus and tracks**
  [HUD font loading](ports/hud-font-loader.md) · [Bitmap text](formats/lft.md#2-windows-ignitionfnt-layout) · [Text measurement and drawing](ports/font-scan.md) · [Menu background tiles](ports/menu-background.md) · [Menu triangles](ports/menu-triangles.md) · [Track placement groups](ports/track-groups.md) · [Multiplayer readiness](ports/menu-ready.md)
- **Graphics resources**
  [Memory pools](ports/memory-pools.md) · [Mesh image loaders](ports/mesh-images.md) · [Resource ID arrays](ports/gfx-id-list.md) · [Pointer tables](ports/gfx-table-walk.md) · [Sprite-page allocation](ports/gfx-aligned-allocation.md) · [Resource color cube](ports/resource-cube.md) · [Sprite copies and name lookup](ports/resource-lookup.md) · [Sprite creation](ports/sprite-creation.md) · [Sprite storage](ports/sprite-storage.md) · [Graphics table growth](ports/graphics-growth.md) · [Named resources](ports/named-resources.md) · [Parameter chains](ports/parameter-chains.md) · [Kind 1 primitives](ports/primitive-kind1.md)
- **Sound files**
  [Sound directories](ports/audio-directories.md) · [Raw samples and envelopes](ports/audio-sample.md) · [PAT and XI samples](ports/audio-instruments.md) · [WAV samples](ports/audio-wave.md)
- **Mixer and playback**
  [Audio high product](ports/audio-high-product.md) · [Audio sample reciprocal](ports/audio-reciprocal.md) · [Virtual voice cursor](ports/audio-voice-cursor.md) · [Mixer tick](ports/audio-mixer.md) · [DirectSound buffers](ports/audio-buffer.md)
- **Windows and files**
  [Window procedure](ports/window-procedure.md) · [Backend selection](ports/startup-backend.md) · [Chunk-tail predicate](ports/chunk-remaining.md)

For the game's engine, file formats and Windows reverse-engineering notes, see the [Ignition technical documentation](README.md).
For the repo-wide function and global rename remediation (mapping old `sub_*` and placeholder names to canonical names via [`tracking/renames.json`](../tracking/renames.json)), see [symbol rename remediation](symbol_renames.md).
