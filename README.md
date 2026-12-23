# Racing Dynamite

Racing Dynamite is a pure C port of the Windows version of *Ignition* (1997). The target is the original `IGN_WIN.EXE`, built for 32-bit x86. All **803/803** reconstructed game functions are now pure C (compiled with pinned VC4.2 and verified against the original executable), and the repo-wide symbol rename remediation is complete. Compiler instruction choices and code sizes may differ. Full end-to-end gameplay, display, audio, and multiplayer parity verification remains open.

## Native Linux game

Phases 7 and 8 are **complete on Linux `x86_64`** (ARM64 Phase 9 cross-build is deferred). See the [Linux behavior inventory](docs/linux_inventory.md) for the full 68-module breakdown (**803 functions: 498 verified, 254 partial, 51 missing**, with zero live-reachable missing functions) and run `python -B tools/linux_inventory.py` for all Windows review targets.
The [native C compilation probe](docs/linux_inventory.md#what-the-native-build-uses)
reports which Windows source files compile unchanged on Linux. Both Linux build
paths compile selected C sources directly from `decomp/src/` alongside the C++20 core.

For architecture-independent 80-bit extended precision (matching x87 `FPCW 0x037f` on future ARM64 builds without hardware x87), see [Portable Software 80-Bit Extended Precision (`SoftExt80`)](docs/soft_ext80.md). `SoftExt80` auto-enables on ARM/non-x86 and can be enabled on `x86_64` via `-DRD_SOFT_EXT80=ON` (CMake) or `--soft-ext80` (Ninja). For CTest, differential replay, and pre-commit verification commands, see [docs/testing.md](docs/testing.md).

The native game [saves settings and ghosts](docs/portable_cpp_plan.md#native-profile)
in SDL's per-user preference directory. Pass `--profile DIR` for an isolated profile.

With [the extracted assets and music](docs/portable_cpp_plan.md#running-the-sdl3-game)
in `build/port-assets`, install SDL3, libsndfile, nlohmann_json, pkg-config,
Clang, Python 3 and Ninja. Both build paths use Python to select portable
[collision](port/obstacle_math.py), [weather](port/weather_c.py) and
[pause screen](port/pause_c.py) functions from the Windows source.
They also adapt [Race_ShadeBlit](port/shade_c.py) for native pointer widths
and use the C loading progress calculation and localized strings from race.c.
The [menu preview adapter](port/menu_preview.py) uses the car drawing
passes from Menu_DrawPageFrame and the input clock and delay logic from menu.c.
From this checkout run

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cc clang --cxx clang++
  ninja -C port/build-san -j6 racing_dynamite
  port/build-san/racing_dynamite
'
```

Press Enter to confirm the language. The six intro clips play automatically. Press Enter again to skip them. Choose
the default Championship, steer with the arrow keys, and use Escape to
pause. Alt+Enter switches between windowed and desktop fullscreen display. Alt+F4 exits. Add `--race-ghost build/ghosts/original/MOOSEJAW.GST`
to drive against a local recording.

### Music from Disk (No CD Required)

`racing_dynamite` streams Red Book music directly from disk via `libsndfile` (`.flac`, `.ogg`, `.wav`, and `.mp3`, including automatic resampling and mono upmix):

- **Default (`--assets DIR`)**: reads `<assets>/toc.json` and streams `<assets>/music/track02..08.{flac,ogg,wav,mp3}`.
- **Zero-`toc.json` folder mode (`--music-dir DIR`)**: pass `--music-dir /path/to/music` to scan a folder directly (supports `track02.*`, `02.*`, `ignition02.*`, etc.) and synthesize the CD TOC automatically without needing `toc.json`.
- **Extract / rip / import helpers (`tools/port_cd.py`)**:
  ```sh
  # Rip directly from a physical/virtual CD drive (/dev/sr0) to lossless FLAC + toc.json
  python3 tools/port_cd.py rip-cd --out build/port-assets --format flac

  # Import existing audio tracks (e.g. GOG OGG files or local FLAC/WAV/MP3) + generate toc.json
  python3 tools/port_cd.py import-music --src /path/to/music --out build/port-assets
  ```

### Default Gamepad Controls (Plug-and-Play)

Any SDL3-recognized gamepad (Xbox, PlayStation, Switch Pro, Steam Deck, 8BitDo, etc.) is automatically enabled on a fresh profile (Player 1, and Player 2 if a second controller is connected) in Ignition's analog **Joystick** mode (Mode 1), while keeping `port/core/` and `.BTZ` profiles 1:1 compatible with `IGN_WIN.EXE`:

| Gamepad Input | Racing (Default Mode 1) | Menus / Pause / Results |
| :--- | :--- | :--- |
| **Left Stick X / D-Pad Left–Right** | Analog steering (15% deadzone) / Digital full-lock | Change option / slider / CD track |
| **RT (`R2`)** / **LT (`L2`)** | Analog accelerate / brake & reverse (8% deadzone) | — |
| **D-Pad Up–Down / Left Stick Y** | Fallback accelerate / brake (axial-filtered against stick steer) | Navigate menu / pause / retry cursor |
| **A (`Cross`) / X (`Square`) / RB (`R1`)** | Turbo boost & horn (or Gas in Mode 3 / Shift Up in Mode 2) | **A**: Confirm / advance results / localized `Yes` on prompts |
| **B (`Circle`) / Y (`Triangle`) / LB (`L1`)** | Rear view (or Brake in Mode 3 / Shift Down in Mode 2) | **B**: Back / `No` on confirmation prompts |
| **Start (`Menu` / `Options`)** | Pause / resume race | Skip intro / cancel / back (`Esc`) |
| **Back (`View` / `Select`)** | — | Cycle results camera (`Tab`) |

## Project status

| Area | Status | Notes |
| --- | --- | --- |
| Pure C port (Windows oracle) | **803 / 803 complete** | `355` inherited pure C, `448` behaviorally accepted, `0` remaining (`0` assembly, hybrid, C++, or unreviewed C). |
| Native Linux port (`x86_64`) | **Phases 7 & 8 complete** | **803 functions**: `498` verified, `254` partial, `51` missing (`0` live-reachable missing); **18/18** CTest across Clang Release, Clang ASan/UBSan, and GCC Release. See [docs/linux_inventory.md](docs/linux_inventory.md). |
| Portable 80-bit math (`SoftExt80`) | **Verified on `x86_64` (ARM64-ready)** | Zero-dependency IEEE-754 binary80 (`-DRD_SOFT_EXT80=ON` / `--soft-ext80`, auto-enabled on ARM/non-x86); `0` ULP arithmetic, `<=1` ULP trig, `0` x87 instructions in `librd_core.a`, `9/9` math/race replays PASS, `1,378/1,378` exact AI on 45s Canada Pursue. See [docs/soft_ext80.md](docs/soft_ext80.md). |
| Tracked binary inventory | **1,152 functions** | `803` reconstructed (`802` game, `0` unknown, `1` thunk) + `349` analyzed CRT functions. |
| Symbol readability | **Complete** | `0` raw `sub_*`, hex-suffixed partial names, or `g_menuStateSlot*` globals in `decomp/` or tracked `symbol_name` entries; `456` symbols mapped in [`tracking/renames.json`](tracking/renames.json). See [symbol rename remediation](docs/symbol_renames.md). |
| Documentation sync | **Complete** | `docs/ghidra/`, `docs/ports/`, and `docs/formats/` updated to canonical names; `docs/symbol_renames.md` summarizes the 4-commit series and VC4.2 `/O2` pins. |
| Gameplay smoke testing | **In progress** | Earlier paired runs completed a Championship race (`fafe6a2`, `3144784`) and loaded an original `.GST` ghost (`82515167`); full parity at current `HEAD` remains open. See [Windows gameplay smoke tests](docs/game_smoke.md). |
| Build & contract verification | **Verified** | Full staged pre-commit hook qualifies all 803 functions via VC4.2 `/TC` compilation, full link, and 448 differential/native replays (`project_bytes` ~79.4%, `fixture_bytes` ~27.5%). |

The [portable C++ graphics tests](docs/portable_cpp_plan.md#fixed-camera-windows-replay)
can compare indexed frames and palettes against the Windows rasterizer on all seven
retail tracks using local assets and the authenticated executable. The
[software mixer replay](docs/portable_cpp_plan.md#software-mixer-replay)
checks stereo PCM and voice state against the original Windows mixer.
The [keyboard replay](docs/portable_cpp_plan.md#keyboard-replay-and-joystick-controls)
compares buffered input, repeat timing and character history with Windows.
The [menu replay](docs/portable_cpp_plan.md#headless-menu-navigation)
checks navigation against the Windows page and route tables. Use repeated
`--tap` options with `rd_headless` to script key presses.
For [full headless races](docs/portable_cpp_plan.md#full-headless-races),
`--auto-drive` gives the first car to the AI. Use `--auto-drive-both` to
include the second local car in split screen. `--until-results` stops
on the first results frame.
Use `--settings-in` and `--settings-out` to [load and export menu settings](docs/portable_cpp_plan.md#menu-settings)
in the original version 30 format. Export requires a new file.
The [offline race startup replay](docs/portable_cpp_plan.md#offline-race-startup)
checks menu confirmation, racer selection and initial track loading on all seven tracks.
The [road replay](docs/portable_cpp_plan.md#road-construction) compares
recentered meshes, placements, route branches and headings with Windows.
The [vehicle setup replay](docs/portable_cpp_plan.md#vehicle-setup-and-starting-grid)
checks AI car choices, model geometry, torque tables, starting positions and camera offsets.
The [scene replay](docs/portable_cpp_plan.md#offline-scene-construction)
checks object creation and placement against Windows on all seven tracks
with scenery detail enabled and disabled.
[Track splines and ghost playback](docs/portable_cpp_plan.md#track-splines-and-ghost-playback)
cover both rails, moving scenery and recorded car poses. Use
`port/build-san/rd_headless --ghost-in build/ghosts/original/MOOSEJAW.GST --render-ghost --trace-out replay.jsonl`
to trace the recording with indexed frame hashes. The trace includes the
[ground material](docs/portable_cpp_plan.md#ground-contacts) at the car origin and
[wheel materials and lap crossings](docs/portable_cpp_plan.md#wheel-surfaces-and-lap-crossings).
The [countdown and starting grid](docs/portable_cpp_plan.md#countdown-and-starting-grid)
run in solo and split screen. The [dynamics](docs/portable_cpp_plan.md#vehicle-dynamics) and
[powertrain](docs/portable_cpp_plan.md#vehicle-powertrain) replays check
motion and engine force separately. [Keyboard driving](docs/portable_cpp_plan.md#keyboard-driving)
and [joystick driving](docs/portable_cpp_plan.md#joystick-driving) work
in the headless race loop for one or two local players.
[Vertical motion](docs/portable_cpp_plan.md#vertical-motion) includes
gravity, ride height, rebound and landing sounds.
[Water landings](docs/portable_cpp_plan.md#water-landings) produce a splash before the car returns to the road. [Front wheels and body lean](docs/portable_cpp_plan.md#front-wheels-and-body-lean)
respond to steering and acceleration. The attachment on model 7 bends with the body. [Vehicle collisions](docs/portable_cpp_plan.md#vehicle-collisions)
can push other cars on the grid or temporarily flatten one car on close contact.
[Scenery hazards](docs/portable_cpp_plan.md#scenery-hazards) can wreck a car, launch it, flatten it or send it into a spin.
USA emitters and Iceland spins throw rotating fragments with smoke trails.
[Austria’s hazards](docs/portable_cpp_plan.md#rolling-wrecks) can send a car tumbling before it returns to the road.
[Wreck recovery](docs/portable_cpp_plan.md#wreck-recovery) returns cars to the road once the landing area is clear.
[Smoke](docs/portable_cpp_plan.md#smoke-particles) rises from track emitters,
rear tires and flattened cars. Cars kick up dust at all four wheels when
they land on dusty surfaces. Rolling wheels throw [loose dirt](docs/portable_cpp_plan.md#loose-dirt)
on three materials. [Track boundaries](docs/portable_cpp_plan.md#track-boundaries)
use exposed mesh edges for wall response. [Race standings](docs/portable_cpp_plan.md#race-standings)
track progress and finish order. [Time-trial recording](docs/portable_cpp_plan.md#time-trial-recording)
exports a new GST with `--ghost-out FILE`. [Computer drivers](docs/portable_cpp_plan.md#computer-drivers)
now follow the track and race against local players. [Turbo](docs/portable_cpp_plan.md#turbo)
uses right Shift for player one by default. Turbo activation produces
a ten-puff burst. Model 8 also emits exhaust from two pipes under
throttle. The [road signs](docs/portable_cpp_plan.md#road-signs)
include a wrong-way warning in each local view. [Race panels](docs/portable_cpp_plan.md#race-panels)
show the start sequence, gear and turbo charge. The [instruments](docs/portable_cpp_plan.md#race-instruments)
include lap times, position, RPM and speed. Use
`--race-ghost FILE` to [drive against a GST](docs/portable_cpp_plan.md#live-ghost-opponent) and
`--hold SCAN BEGIN END` to schedule a held key by tick. Add `--wav-out FILE` to record
[live race sounds](docs/portable_cpp_plan.md#live-race-sounds).
Use P or Escape to [pause a race](docs/portable_cpp_plan.md#local-pause-menu).
Hold [rear view](docs/portable_cpp_plan.md#rear-view) with the apostrophe key for player one or S for player two.
The [soundtrack](docs/portable_cpp_plan.md#automatic-cd-music) follows the menu and course. Use `--no-music` to isolate effects.
Use `--intro` for the [six intro clips](docs/portable_cpp_plan.md#menu-intro-playback) with optional WAV recording.
The [animated menu backdrop](docs/portable_cpp_plan.md#animated-menu-backdrop) plays all 24 sequences from DEFAULT.PSQ.
The menu draws [joined panels](docs/portable_cpp_plan.md#menu-panel-backgrounds) behind labels and values.
Each [course loading screen](docs/portable_cpp_plan.md#track-loading-screen) shows the original artwork and localized progress indicator.
A [wave transition](docs/portable_cpp_plan.md#menu-and-race-transitions) closes the menu and reveals the race grid.
[Race weather](docs/portable_cpp_plan.md#race-weather) adds rain in Canada, ambient sound in the USA and snow in Austria.
The [car selector](docs/portable_cpp_plan.md#car-selection-models) renders three rotating models.
[Pursue mode](docs/portable_cpp_plan.md#pursue-eliminations) marks the last driver with a smoke trail and eliminates them on each lap.
Press Tab to cycle [finish cameras](docs/portable_cpp_plan.md#finish-cameras) during results.
[Race results](docs/portable_cpp_plan.md#local-race-results) show track times, championship points and Pursue ranks. Press the grave accent key to hide or show the standings.
[Championship retries](docs/portable_cpp_plan.md#championship-retries) cost one credit per attempt. Each tire on the retry screen represents one remaining credit.
[Winning a solo championship](docs/portable_cpp_plan.md#solo-championship-awards) unlocks another car. Use `--settings-out FILE` to keep progress.
[Split-screen championships](docs/portable_cpp_plan.md#split-screen-championship-awards) show both drivers’ final ranks and points without changing unlocks.
Solo time trials retain faster ghosts for rematches. Use `--ghost-out FILE` to export a run.
Use `--settings-out FILE` to save updated [Best Times](docs/portable_cpp_plan.md#best-times-after-a-race).
The [startup trace comparison](docs/portable_cpp_plan.md#startup-trace-comparison) covers CD detection and menu entry.
Save the final [indexed frame](docs/portable_cpp_plan.md#indexed-menu-pages) with `--frame-out FILE.tga`.
The headless build uses `pkg-config` with the `sndfile` and `nlohmann_json`
development packages. See [CD playback and verification](docs/portable_cpp_plan.md#cd-playback-and-verification)
for FLAC playback, WAV output and comparison with the original disc.

## Roadmap

1. **Gameplay & parity verification at current `HEAD`** ([`docs/game_smoke.md`](docs/game_smoke.md))
   - Run paired original vs. pure C smoke tests through full race completion, results, Championship progression, and menu return.
   - Investigate the capture/display-mode difference (`320×200` original vs. `1024×768` with `320×200` upper-left game region) with display mode/window/surface tracing.
   - Perform human listening checks for audio fidelity, verify `.GST` ghost save/load parity with `tools/port_ghost_diff.py`, and expand coverage across tracks, vehicles, weather, and multiplayer.
2. **Final naming & codebase hygiene**
   - All 60 `g_menuStateSlot*` globals, 25 confirmed `g_menuSettingSlot*` macros, 28 `MenuPersistentSettings` struct fields, and all 19 previously `unknown`-classified functions now have domain names/classifications; unused `decomp/src/lisa_attribute_line_body.h` and legacy unlinked DOS (`MAINDOS.EXE`) source/header files and mixed-header DOS declarations have been removed, and `ChaseCameraConfig`, `RacerAiStats`, and `GamePlayerDescriptor` are typed in `decomp/include/race_structures.h`.
   - Only 9 write-only unread `ign_win.btz` default slots (`g_menuSettingSlot05, 15, 16, 22, 27, 28, 30, 31, 34`) and `unknown_4bf5bc` remain indexed in `menu_settings.h` (no runtime readers in `IGN_WIN.EXE`).
   - Keep `decomp/src/` clean and readable without altering verified VC4.2 `/O2` behavior (mindful of the ordering pins documented in [`docs/symbol_renames.md`](docs/symbol_renames.md#vc42-o2-ordering-pins)).
3. **Cross-platform portability & future enhancements**
   - Compare the native SDL3 game with the VC4.2 Windows build across the remaining gameplay and rendering cases.
   - Keep any enhancements (higher resolutions, widescreen, bug fixes, modding support) strictly separate from faithful original-behavior mode.

Historical planning notes live in [`docs/roadmap.md`](docs/roadmap.md) and [`docs/windows_playable_roadmap.md`](docs/windows_playable_roadmap.md).

## Behavioral coverage notes

Run `python tools/port_status.py` in a qualified checkout for live progress counts.
Each behavioral acceptance includes comparisons with the original executable and a native caller test.
The following notes describe what each test covers and where coverage ends.

- **Rendering and color**
  [Textured polygon batch](docs/lisa_batch_port.md) · [Points, rectangle clear and lookup triangles](docs/ports/lisa-lookup.md) · [Sprite and triangle viewports](docs/ports/sprite-viewport.md) · [Triangle draw lists](docs/ports/draw-list.md) · [Depth buckets](docs/ports/lisa_depth_buckets.md) · [Palette bands](docs/ports/color-bands.md) · [Palette arithmetic](docs/ports/color-rgb.md) · [Table initializers](docs/ports/table-initializers.md) · [Race transparency table](docs/ghidra/windows_color_generate_transparency.md) · [Shade blit and frame presentation](docs/ports/race-shade.md) · [Surface clear and recovery](docs/ports/surface-clear-restore.md) · [Surface blit and shutdown](docs/ports/surface-blit-shutdown.md) · [Surface lock](docs/ports/surface-lock.md) · [Surface pixel copy](docs/ports/surface-pixel-copy.md)
- **Menus and tracks**
  [HUD font loading](docs/ports/hud-font-loader.md) · [Bitmap text](docs/formats/lft.md#2-windows-ignitionfnt-layout) · [Text measurement and drawing](docs/ports/font-scan.md) · [Menu background tiles](docs/ports/menu-background.md) · [Menu triangles](docs/ports/menu-triangles.md) · [Track placement groups](docs/ports/track-groups.md) · [Multiplayer readiness](docs/ports/menu-ready.md)
- **Graphics resources**
  [Memory pools](docs/ports/memory-pools.md) · [Mesh image loaders](docs/ports/mesh-images.md) · [Resource ID arrays](docs/ports/gfx-id-list.md) · [Pointer tables](docs/ports/gfx-table-walk.md) · [Sprite-page allocation](docs/ports/gfx-aligned-allocation.md) · [Resource color cube](docs/ports/resource-cube.md) · [Sprite copies and name lookup](docs/ports/resource-lookup.md) · [Sprite creation](docs/ports/sprite-creation.md) · [Sprite storage](docs/ports/sprite-storage.md) · [Graphics table growth](docs/ports/graphics-growth.md) · [Named resources](docs/ports/named-resources.md) · [Parameter chains](docs/ports/parameter-chains.md) · [Kind 1 primitives](docs/ports/primitive-kind1.md)
- **Sound files**
  [Sound directories](docs/ports/audio-directories.md) · [Raw samples and envelopes](docs/ports/audio-sample.md) · [PAT and XI samples](docs/ports/audio-instruments.md) · [WAV samples](docs/ports/audio-wave.md)
- **Mixer and playback**
  [Audio high product](docs/ports/audio-high-product.md) · [Audio sample reciprocal](docs/ports/audio-reciprocal.md) · [Virtual voice cursor](docs/ports/audio-voice-cursor.md) · [Mixer tick](docs/ports/audio-mixer.md) · [DirectSound buffers](docs/ports/audio-buffer.md)
- **Windows and files**
  [Window procedure](docs/ports/window-procedure.md) · [Backend selection](docs/ports/startup-backend.md) · [Chunk-tail predicate](docs/ports/chunk-remaining.md)

For the game's engine, file formats and Windows reverse-engineering notes, see the [Ignition technical documentation](docs/README.md).
For the repo-wide function and global rename remediation (mapping old `sub_*` and placeholder names to canonical names via [`tracking/renames.json`](tracking/renames.json)), see [symbol rename remediation](docs/symbol_renames.md).

## Check the project

From the repository root, use Python 3.13 or later and Git to check the public records and inspect the frozen import:

```sh
python tools/port_check.py
python tools/port_status.py --baseline
```

In a qualified checkout, use the following commands to see how many pure C functions are verified at the current commit, list the remaining functions, or inspect one port:

```sh
python tools/port_status.py --fast
python tools/port_status.py
python tools/port_status.py --remaining --fast
python tools/port_status.py --rva 0x4b570
```

The former byte-matching workflow is preserved on the local branch `archive/byte-matching` at `ea68b28`. Current counts come from a private qualification receipt for the committed tree. The status output includes the path to its offline C progress dashboard. A fresh public clone can read the [reviewed behavioral verdicts](tracking/behavior/) and import history. To reproduce a qualification, supply the authenticated Windows executable and pinned VC4.2 toolchain, install dependencies with `uv sync --frozen`, and generate the local SQLite database with `python tools/port_records.py bootstrap`. The window procedure replay uses the authorized Wine runtime with a graphical session for hidden-window dispatch. [Build and verification workflow](docs/workflow.md) · [Import record](docs/migration.md)

The recovered source and tools retain their existing license and attribution. See [LICENSE](LICENSE) and [AUTHORS](AUTHORS).

## Maintaining a qualified checkout

Use `python tools/port_check.py --base origin/master` to check the working tree
against the previous public tip. Run `python tools/port_records.py refresh`
after tracking changes to update the local cache with a backup and preserve run
history. The [private workflow](docs/workflow.md) explains the guarded preflight
and `python tools/port_evidence.py` integrity and storage report.
The workspace launcher's optional `.racing-retained-storage.json` also counts
retained project evidence outside the workspace. See the
[storage setup](docs/workflow.md#before-a-private-build) before building with
such evidence and for instructions to install the optional parallel Linux
storage scanner.

Use `python tools/workflow.py targets --batch-size 2` to find ports sharing
an owner. [Qualify a group of ports](docs/workflow.md#qualify-a-group-of-ports)
with separate reviews and one full staged gate.

The staged gate (`behavior-v2`) compiles all C owners in parallel (default up to 8 isolated Wine workers; override with `RACING_REPLAY_WORKERS`), links `Ign_win.exe`, and incrementally replays only contracts whose compiled COFF body/relocations, test fixtures, or verdict record changed vs `HEAD`. Set `RACING_FORCE_FULL_GATE=1` to force a full replay of all accepted contracts. Contract replays run inside disposable scratch and retain only the compact production proof (~10.6 MB/commit) under `build/port-proofs/<tree>/run-*`. Use `python tools/port_retention.py --prune` to remove unreferenced historical proof runs and standalone `build/*` trial artifacts while preserving active worktree `HEAD`s, tagged receipts, doc references, `review.result` JSONs, and play/smoke directories.

For an optional [HUD bitmap comparison](docs/formats/lft.md#2-windows-ignitionfnt-layout),
run the following in the prepared workspace. Supply the installed font and a
current independent build manifest for `decomp/src/menu.c`. The four extra
cases run separately from staged qualification.

```sh
python ../run-build-scratch.py -- uv run --frozen python tests/hud_text/check_font.py /path/to/IGNITION.FNT /path/to/build.json
```

To compare all six [CDP intro clips](docs/formats/cdp.md) against the
qualified local build, provide the authenticated GOG data track. This
optional check emulates the two Windows decoders and compares indexed
pixels and stream state separately from the staged tests.

```sh
python ../run-build-scratch.py -- uv run --frozen python tests/menu_cdp/check_clips.py /path/to/game.gog
```

[Windows gameplay smoke tests](docs/game_smoke.md) exercise the original and
qualified game in a private Wine session. They record startup, menu, loading,
non-demo race and return transitions separately. Use `--through race --start-race` to
exercise the default selections on an isolated Xwayland display. A complete
race requires observing the graphics, sound, finish and results.

For open-ended interactive play, recording [`.GST` ghost files](docs/formats/gst.md)
in the original game, loading them into the pure C build, and diffing saved
ghosts, see [interactive play and ghost recording](docs/game_smoke.md#interactive-play-and-ghost-recording):

```sh
uv run --frozen python tools/port_play.py
uv run --frozen python tools/port_play.py --target build --load-ghosts
uv run --frozen python tools/port_ghost_diff.py
```
