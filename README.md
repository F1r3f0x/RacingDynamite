# Racing Dynamite

Racing Dynamite is a pure C reconstruction of the Windows version of *Ignition* (1997, `IGN_WIN.EXE`) paired with a native C++20/SDL3 port for Linux `x86_64` (ARM64-ready via [`SoftExt80`](docs/soft_ext80.md)). All **803/803** game functions have been reconstructed in pure C and verified against the original executable. Original game assets are required and are not included.

## Features

- **Enhanced Edition, Classic 3Dfx Edition, HD UI, integrated launcher & Track Editor (WIP)**: Single `racing_dynamite` executable with a Clay + *Ignition*-styled OpenGL 3.3 Core CD/GOG/optional 3Dfx `.TFX` asset launcher, 5-option Main Menu (`Play Original` / `Play Classic 3Dfx` / `Play Enhanced` / `Track Editor (WIP)` / `Exit`), native-resolution `TEST.PFM` moving menu backdrop and HD in-game menus (with spinning 3D `MENUCAR.MSH` previews), bit-exact `GL_RG8UI` race renderer with arbitrary resolutions, Hor+ widescreen, optional OpenGL 3.3 3Dfx Glide pipeline (Launcher `.TFX` import or `--3dfx-dir`, Classic 3Dfx Edition, and Enhanced `3DFX EFFECTS` + `3D TEX FILTER` toggles), and toggleable load-time 3D track seam repair, unified Original ↔ Enhanced graphics switching (`F1` / Gamepad `R3`, with GPU horizontal cross-wipe and live Classic resolution preservation), physics-preserving high-FPS frame interpolation, in-game Enhanced Settings (`F2` / Gamepad `Back` or **Options → Graphics**), unified profile sidecars (`enhanced.json` / `enhanced_save.json`), and an in-game Dear ImGui Track Viewer/Editor (WIP: 3D overlays, retail editing, geometry/material/gizmo tools, fast `.SRF` rebuild, `<profile>/tracks/` VFS overlays, instant `F5` playtest, and spline ribbon creator; never active during Original, Classic 3Dfx, or Enhanced gameplay). Standalone mod tools also ship in `racing_dynamite_tools`. See [docs/enhanced_edition_plan.md](docs/enhanced_edition_plan.md), [docs/track_architecture_and_editor.md](docs/track_architecture_and_editor.md), and [docs/ui_framework_plan.md](docs/ui_framework_plan.md).
- **Complete playable modes & tracks**: All 7 retail tracks, Single Race, Championship (with retries and car unlocks), Pursue, Time Trial with `.GST` ghosts, 2-player split-screen, the 6 intro clips, animated 3D menus, track weather, and localization.
- **Faithful C/C++20 core**: Compiles selected pure C sources from `decomp/src/` alongside a portable C++20 engine, with optional IEEE-754 software 80-bit math (`SoftExt80`) for platforms without hardware x87.
- **Music from disk (no CD required)**: Streams Red Book soundtrack tracks via `libsndfile` (`.flac`, `.ogg`, `.wav`, `.mp3`, with automatic resampling and mono upmix), using either `toc.json` or a plain music directory (`--music-dir`).
- **Plug-and-play SDL3 gamepads**: Automatically enables up to 2 connected controllers (Xbox, PlayStation, Switch Pro, Steam Deck, 8BitDo, etc.) while keeping `.BTZ` profiles 1:1 compatible with `IGN_WIN.EXE`.
- **Direct LAN / loopback multiplayer**: Built-in host/join networking dialog (or `--host`/`--join` flags) for trusted peers without DirectPlay.
- **Per-user profiles**: Saves settings and ghosts in SDL's per-user preference directory, or an isolated folder via `--profile DIR`.

## How to Build and Play

### Prerequisites

- **Assets**: Extract the retail game assets (and optional music) into `build/port-assets/data` — see [running the SDL3 game](docs/portable_cpp_plan.md#running-the-sdl3-game).
- **Build tools & libraries**: SDL3, `freetype2`, `libsndfile`, `libpng` 1.6 or later, `nlohmann_json`, `pkg-config`, Clang or GCC, Python 3, and Ninja (or CMake).
- **Optional HD menu lettering** uses a bold sans-serif font installed on Linux. If the face or a glyph is unavailable, the game uses the original bitmap lettering.

### Build

From this checkout (`RacingDynamite-port/`), wrap builds with `run-build-scratch.py`:

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cc clang --cxx clang++
  ninja -C port/build-san -j6 racing_dynamite
  port/build-san/racing_dynamite
'
```

- **CMake**: Pass `-DRD_BUILD_SDL3=ON` to build the same `racing_dynamite` target with CMake (see [docs/testing.md](docs/testing.md)).
- Both build systems select `SoftExt80` for non-x86 compiler targets. On x86 you can select it with `--soft-ext80` (Ninja) or `-DRD_SOFT_EXT80=ON` (CMake). The x86 software build uses `objdump` or `llvm-objdump` to check the core archive for x87 instructions.
- For release verification, add `-DRD_REQUIRE_GL_TESTS=ON` to the SDL3 CMake build. CTest runs the three `opengl` suites with the system video driver and fails if they cannot run. See [the test matrix](docs/testing.md).

### Music from Disk (Optional)

`racing_dynamite` streams music in two ways:

- **Default (`--assets DIR`)**: reads `<assets>/toc.json` and streams `<assets>/music/track02..08.{flac,ogg,wav,mp3}`.
- **Folder mode (`--music-dir DIR`)**: scans a folder directly (`track02.*`, `02.*`, `ignition02.*`, etc.) and synthesizes the CD TOC automatically without needing `toc.json`.

Helpers in `tools/port_cd.py`:

```sh
# Rip directly from a physical/virtual CD drive (/dev/sr0) to lossless FLAC + toc.json
python3 tools/port_cd.py rip-cd --out build/port-assets --format flac

# Import existing audio tracks (e.g. GOG OGG files or local FLAC/WAV/MP3) + generate toc.json
python3 tools/port_cd.py import-music --src /path/to/music --out build/port-assets
```

### Playing & CLI Options

Launch with `port/build-rel/racing_dynamite` (recommended Release build for Enhanced GPU performance) or `port/build-san/racing_dynamite`. Common flags:

- `--launcher`: Force-open the CD/GOG Launcher setup UI even if assets are already valid.
- `--mode original|3dfx|enhanced|editor`: Bypass the Main Menu and launch the specified edition or the in-game Track Editor (WIP) directly (`--mode 3dfx` fails closed if validated `.TFX` files are missing; `--track 0..6` selects the initial editor track).
- `--3dfx-dir DIR`: Use a 3Dfx `.TFX` patch directory explicitly (validated for the 13 `.TFX` files; never reads `.exe`/`.dll` files). In `--mode 3dfx`, an invalid directory exits with status `1`. In Enhanced mode, an invalid directory logs a diagnostic and falls back to software shading without searching default `.TFX` folders.
- `--track-overlay DIR`: Mount a `<profile>/tracks/<id>/` overlay directory in Enhanced Edition for this session (bypassed in Original Edition, LAN multiplayer, and retail `.GST` ghost trials).
- `--assets DIR` takes priority over the saved installation in `launcher.json` and the local `build/port-assets` fallback. This also applies to scripted, ghost and LAN launches.
- `--music-dir DIR`: Stream soundtrack tracks from a folder without `toc.json`.
- `--profile DIR`: Use an isolated settings and ghost profile directory.
- `--pack DIR` loads a [menu artwork pack](#enhanced-menu-artwork-packs) for this Enhanced session. Repeat the option to apply packs in order.
- `--no-intro`: Skip the 6 intro clips on startup.
- `--race-ghost FILE`: Drive against a recorded `.GST` ghost (e.g. `build/ghosts/original/MOOSEJAW.GST`).
- `--host IPv4:PORT` / `--join IPv4:PORT`: Bypass the Network Game dialog to connect directly.

The launcher reads existing asset folders in place. Each import uses a new private directory under the SDL preferences folder. Select **Continue** to activate a validated import. Canceling or failing an import leaves the previous installation intact. Successful reimports keep previous installations on disk.

Enhanced Edition shows the automatic switch to HD graphics only on the first visit to the in-game main menu. Opening a submenu during the intro fade or the switch skips the effect for the rest of the session. You can still switch graphics manually with **F1** or **R3**.

Press `F2` and open **GRAPHICS** (2 subpages: rows `0..6` on Page 1, 3Dfx settings and `BACK` on Page 2) to adjust menus, 3D textures, and 3Dfx effects live and save them in `enhanced.json`.

- **HD CHROME** (`procedural_chrome`) draws menu capsules, rounded corners and iris transitions at display resolution. It defaults to **ON**.
- **HD FONTS** (`hd_fonts`) draws solid yellow lettering with a thin bevel and black outline. Menu labels use 92% of their original size. Capital letters keep consistent proportions across different menu fonts. Option descriptions and footer instructions use 104% when space allows. The buttons and click areas keep their original positions and sizes. **AUTO** follows HD CHROME by default. Choose **OFF** for the original bitmap letters or **ON** to keep beveled text even with HD CHROME off. Install Liberation Sans Bold or DejaVu Sans Bold if the game falls back to bitmap letters.
- **HD TEXTURES** (`hd_textures`) enables Phase 6 true-color `.TEX` pack overrides in Enhanced 3D scenes (coexists with 3Dfx effects).
- **3DFX EFFECTS** (`tfx_effects`: `AUTO` / `ON` / `OFF`) enables the OpenGL 3.3 3Dfx Glide pipeline (translucent/additive/darken blends, glowing ghost cars, smooth shadows and skidmarks, additive rain/snow, and 3Dfx `TEST.PFM` backdrops) when validated `.TFX` files are installed via Launcher or `--3dfx-dir`. Without `.TFX` files, Enhanced falls back gracefully to software shading.
- **3D TEX FILTER** (`texture_filter_3d`: `AUTO` / `NEAREST` / `BILINEAR`) controls `P_8` bilinear filtering on 3D textures independently of `.TFX` files (`AUTO` follows `3DFX EFFECTS`). `F1`/`R3` Original 1997 Software comparison always stays pure software.

**Classic 3Dfx Edition** (`Play Classic 3Dfx` or `--mode 3dfx`) recreates the authentic 1998 Release 3 3Dfx Voodoo look: locked `640×480` `4:3` offscreen rendering, locked 36 Hz uninterpolated simulation, `2×` retail bitmap menus over the 3Dfx `TEST.PFM` backdrop, native `wide_panel` HUD (`1×`), and 3Dfx effects plus bilinear filtering locked ON. The four software graphics options on **Options → Graphics** (Resolution, Screen Size, Mipmapping, Perspective) are intentionally greyed out, matching `Ign_3dfx.exe`. Enhanced Settings, `F1`/`R3`, Free Cam, asset packs, and custom overrides are disabled. Classic 3Dfx shares `IGN_WIN.BTZ` and `GHOSTS/*.GST` with Original and Enhanced Edition, preserves Original display preferences, and never reads or writes `enhanced.json`.

The pre-game edition picker uses both HD effects. Original Graphics and Play Original bypass them. The race HUD keeps its original fonts, sprites and scale. See the [menu rendering details](docs/asset_pack_architecture.md#52-procedural-hd-chrome-proceduralchromerenderer).

Both editions share records, unlocks and ghosts. Enhanced keeps its display choices separate and preserves Original’s resolution and viewport on race exit. In a LAN race, the simulation continues during local pause, Enhanced Settings and focus loss. Enhanced skips duplicate software drawing after texture sampling finishes. Switching back to Original graphics uses the next fresh software frame without advancing the simulation for the switch.

### Enhanced menu artwork packs

Enhanced Edition accepts 128 menu, results, trophy, loading, and in-race HUD images as PNGs. You can replace the logo, language flags, car banners and selection frame, track cards, lobby and results cars, credit logos, rank badges, credit icon, game-over banner, championship trophies, track loading screens, the loading emblem, and all in-race HUD sprites (speedometer dial/hub, gears, boost bezel, turbo icons, readout labels, road signs, start lights, podium banners, and pursue progress bar/markers). Each replacement is optional.

To start with the original images, build `racing_dynamite_tools` and export to a **new directory** outside the retail data folder. The exporter runs without a display or profile.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --build-dir port/build-rel --no-sanitizers
  ninja -C port/build-rel -j6 racing_dynamite_tools racing_dynamite
'
port/build-rel/racing_dynamite_tools --assets build/port-assets --export-assets build/menu-pack
port/build-rel/racing_dynamite_tools --assets build/port-assets --export-media build/media-pack
port/build-rel/racing_dynamite_tools --assets build/port-assets --export-textures build/tex-pack
port/build-rel/racing_dynamite_tools --assets build/port-assets --export-cars build/car-pack
port/build-rel/racing_dynamite --mode enhanced --pack build/menu-pack
```

The artwork exporter writes `pack.json` and individual PNGs in `ui/`, `hud/` and `loading/`. The media exporter writes `pack.json`, all 131 retail sound effects as 8-bit mono RIFF `.WAV` files under `audio/sfx/` (preserving sample rates and loop points), and all 6 intro `.CDP` clips as 522 `320×200` `RGBA8` PNG frames under `video/<clip>/`. The 3D texture exporter writes `pack.json` and all 164 retail `.TEX` pages (`tex.menucar.*`, `tex.menu_bg.*`, `tex.cars.*`, `tex.general.*`, and `tex.track.*`) as opaque `256×256` `RGBA8` PNGs under `textures/` (packs can supply whole-page PNGs or `uv_rect` sub-rectangle patches, toggled live via **F2 → Graphics → HD Textures**). Keep exported game artwork, textures and media local. Edit the files you want, remove unused entries from `overrides`/`textures`/`audio`/`video` and restart Enhanced Edition. For a car banner, include the stat labels in your image. The game adds beveled labels only to retail banners.

To build a complete `4×` HD remaster pack locally (128 2D UI/HUD/loading sprites, 164 atlas-aware `1024×1024` 3D `.TEX` pages with `.SHD`/`.PAN` LUT decoding and optional `tfx_path` 3Dfx variants, and 522 `1280×800` intro video frames) using an isolated PyTorch + `spandrel` CUDA runtime under `../runtime/hd-upscale-venv`, and capture offscreen OpenGL 3.3 comparison sheets across all 7 tracks, menus, and intro clips:

```sh
python3 tools/build_hd_pack.py bootstrap
python3 tools/build_hd_pack.py build --assets build/port-assets --out build/packs/ignition_hd --qa-dir build/packs/ignition_hd_qa --overwrite
python3 tools/build_hd_pack.py render-qa --assets build/port-assets --pack build/packs/ignition_hd --qa-dir build/packs/ignition_hd_qa
port/build-rel/racing_dynamite --mode enhanced --pack build/packs/ignition_hd
```

Packs can also override all 12 menu, UI, and in-race HUD fonts (`font.menu.{red_lite,red_dark,red_grey,blue_lite,blue_dark,blue_grey}`, `font.ui.{small,mini,result}`, and `font.hud.{pos,speed,yellow}`) with any `.ttf` or `.otf` file plus an optional `"bevel": {"face": [r,g,b], "shine": [r,g,b], "shade": [r,g,b]}` color table, soundtrack tracks (`"audio": {"audio.music.track.02..08": "..."}`), all 131 sound effects (`"audio": {"audio.sfx.*": "..."}`), HD intro PNG sequences (`"video": {"video.intro.{ign1,ign2,ign3_0..ign3_3}": {"kind": "png_sequence", "dir": "..."}}`), and additive custom tracks & cars (`"tracks"` and `"cars"` arrays, exported as standalone templates with `--export-cars`, selectable in **F2 → Custom Tracks** and **F2 → Custom Tracks → Custom Cars**). Custom sessions isolate their unlocks, best times, resets, and Time Trial ghosts in `<profile>/enhanced_save.json` and `<profile>/enhanced_ghosts/` without ever modifying retail `IGN_WIN.BTZ` or `GHOSTS/*.GST` (bypassed automatically in LAN multiplayer and CLI `--race-ghost`). `F1`/`R3` switches graphics only, so custom audio and custom tracks/cars stay active while HD intro videos fall back to retail `.CDP` in Original Graphics. To export installable standalone `.ttf` fonts of the upscaled Ignition HD lettering (both color beveled `IgnitionHD-Beveled.ttf` and vector `IgnitionHD-Mono.ttf`), run:

```sh
python3 tools/export_beveled_ttf.py --out-dir build/ignition-fonts --all-styles --keep-sheets
```

For a single logo, put `logo.png` beside this `pack.json` file. A transparent 692×228 PNG gives four times the original resolution on each axis.

```json
{
  "schema_version": 1,
  "id": "my_logo",
  "overrides": { "ui.logo": { "path": "logo.png" } }
}
```

Try it once with `port/build-rel/racing_dynamite --mode enhanced --pack /path/to/my_logo` (or inspect live overrides and validation warnings with `port/build-rel/racing_dynamite_tools --pack /path/to/my_logo`). For a persistent choice, put the pack directory in `<profile>/packs/` or in `packs/` beside the executable, then open **F2 → Asset Packs** in Enhanced Edition to toggle packs (`Enter`), reorder priority (`Left`/`Right`, later wins), save to `enhanced.json`, and **Reload Packs** live without restarting. Failed reloads preserve the previous valid pack set. You can also edit `"enabled_packs"` directly in `enhanced.json`. An empty list disables installed packs.

The last valid entry wins. Command-line packs take precedence over the saved list. Invalid files produce a diagnostic and fall back to the preceding valid image or the retail sprite. Original Graphics and Play Original retain retail art. See [the pack format and supported IDs](docs/asset_pack_architecture.md#active-menu-pack-format).

### Controls

**Keyboard**: Press **Enter** to confirm the language and skip the intro clips. Steer with the **Arrow keys**, use **Right Shift** for turbo (Player 1), **`'`** (Player 1) or **`S`** (Player 2) for rear view, **Esc** or **P** to pause, **F1** to toggle Original ↔ Enhanced graphics in-race and in-game menus (in Enhanced Edition, disabled on Language Selection; **Numpad `+`/`-`** switches classic `320×200`/`640×480`/`800×600` in Original mode), **F2** to open Enhanced Settings, **F3** to toggle the performance overlay, **F10** to toggle Free Cam in Enhanced races (Mouse look, `WASD`/Arrows to move, `E`/`Space` up, `Q`/`C` down, `Shift`/`Ctrl`/Mouse Wheel for speed, `R` to reset to car; returns to car on exit), **F11** to toggle the geometry & race debug overlay, **F12** to save a PNG screenshot (including active overlays) to `<profile>/screenshots/`, **Tab** to cycle results cameras, **Alt+Enter** to toggle fullscreen, and **Alt+F4** to exit.

**Gamepad (default Mode 1)**:

| Gamepad Input | Racing (Default Mode 1) | Menus / Pause / Results |
| :--- | :--- | :--- |
| **Left Stick X / D-Pad Left–Right** | Analog steering (15% deadzone) / Digital full-lock | Change option / slider / CD track |
| **RT (`R2`)** / **LT (`L2`)** | Analog accelerate / brake & reverse (8% deadzone) | — |
| **D-Pad Up–Down / Left Stick Y** | Fallback accelerate / brake (axial-filtered against stick steer) | Navigate menu / pause / retry cursor |
| **A (`Cross`) / X (`Square`) / RB (`R1`)** | Turbo boost & horn (or Gas in Mode 3 / Shift Up in Mode 2) | **A**: Confirm / advance results / localized `Yes` on prompts |
| **B (`Circle`) / Y (`Triangle`) / LB (`L1`)** | Rear view (or Brake in Mode 3 / Shift Down in Mode 2) | **B**: Back / `No` on confirmation prompts |
| **Start (`Menu` / `Options`)** | Pause / resume race | Skip intro / cancel / back (`Esc`) |
| **Back (`View` / `Select`)** | Open Enhanced Settings (Enhanced Edition) | Cycle results camera (`Tab`) / Enhanced Settings |
| **R3 (Right Stick Click)** | Original ↔ Enhanced graphics toggle (Enhanced Edition) | Original ↔ Enhanced graphics toggle (except Language Selection) |

## Documentation

- [Code intent & architecture notes (`src/md`)](port/md/README.md)
- [Project status, roadmap & behavioral coverage](docs/project_status.md)
- [Native port internals, C adapters & `rd_headless` replays](docs/native_port.md)
- [Checking & maintaining a qualified checkout](docs/qualified_checkout.md)
- [Linux 68-module behavior inventory](docs/linux_inventory.md)
- [Portable C++20 core & multi-platform plan](docs/portable_cpp_plan.md)
- [Enhanced Edition architecture (launcher, bit-exact RG8UI GPU renderer, Hor+, interpolation)](docs/enhanced_edition_plan.md)
- [Track architecture, world bounds & real-time editor feasibility](docs/track_architecture_and_editor.md)
- [UI framework migration, HD moving backdrop & mod tools plan (Clay + Dear ImGui)](docs/ui_framework_plan.md)
- [Portable software 80-bit extended precision (`SoftExt80`)](docs/soft_ext80.md)
- [Testing & verification guide](docs/testing.md)
- [3Dfx Release 3 Glide reference decompilation](decomp/3DFX/README.md)
- [Windows gameplay smoke tests & ghost diffing](docs/game_smoke.md)
- [Windows C89 build & verification workflow](docs/workflow.md)
- [Windows tools and historical byte-matching reports](tools/README.md) — use `python tools/port_status.py` for current qualification counts.
- [Symbol rename remediation](docs/symbol_renames.md)
- [Ignition technical documentation (engine, formats & Ghidra notes)](docs/README.md)

## License & Attribution

The recovered source and tools retain their existing license and attribution. See [LICENSE](LICENSE) and [AUTHORS](AUTHORS).
