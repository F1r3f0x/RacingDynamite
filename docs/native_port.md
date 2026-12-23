# Native Linux Port & Headless Runner

This document covers the architecture, C-source adapters, and `rd_headless` differential replay capabilities of the native C++20/SDL3 port in `port/`. For building and playing, see the root [README](../README.md); for the 21-target CTest matrix and replay commands, see [testing.md](testing.md); for the integrated launcher and bit-exact `GL_RG8UI` OpenGL 3.3 Core Enhanced Edition, see [enhanced_edition_plan.md](enhanced_edition_plan.md).

## Native build architecture & C adapters

Phases 7 and 8 are **complete on Linux `x86_64`** (ARM64 Phase 9 cross-build is deferred). See the [Linux behavior inventory](linux_inventory.md) for the full 68-module breakdown (**803 functions: 498 verified, 254 partial, 51 missing**, with zero live-reachable missing functions) and run `python -B tools/linux_inventory.py` for all Windows review targets.
The [native C compilation probe](linux_inventory.md#what-the-native-build-uses) reports which Windows source files compile unchanged on Linux. Both Linux build paths compile selected C sources directly from `decomp/src/` alongside the C++20 core.

For architecture-independent 80-bit extended precision (matching x87 `FPCW 0x037f` on future ARM64 builds without hardware x87), see [Portable Software 80-Bit Extended Precision (`SoftExt80`)](soft_ext80.md). `SoftExt80` auto-enables on ARM/non-x86 and can be enabled on `x86_64` via `-DRD_SOFT_EXT80=ON` (CMake) or `--soft-ext80` (Ninja). For CTest, differential replay, and pre-commit verification commands, see [docs/testing.md](testing.md).

The native game [saves settings and ghosts](portable_cpp_plan.md#native-profile) in SDL's per-user preference directory. Pass `--profile DIR` for an isolated profile.

With [the extracted assets and music](portable_cpp_plan.md#running-the-sdl3-game) in `build/port-assets`, both build paths use Python to select portable [collision](../port/obstacle_math.py), [weather](../port/weather_c.py) and [pause screen](../port/pause_c.py) functions from the Windows source. They also adapt [Race_ShadeBlit](../port/shade_c.py) for native pointer widths and use the C loading progress calculation and localized strings from `race.c`. The [menu preview adapter](../port/menu_preview.py) uses the car drawing passes from `Menu_DrawPageFrame` and the input clock and delay logic from `menu.c`.

## Headless runner (`rd_headless`) & portable C++ subsystem replays

The headless build uses `pkg-config` with the `sndfile` and `nlohmann_json` development packages. See [CD playback and verification](portable_cpp_plan.md#cd-playback-and-verification) for FLAC playback, WAV output and comparison with the original disc.

### Graphics, Audio & Input

- The [portable C++ graphics tests](portable_cpp_plan.md#fixed-camera-windows-replay) compare indexed frames and palettes against the Windows rasterizer on all seven retail tracks using local assets and the authenticated executable.
- The [software mixer replay](portable_cpp_plan.md#software-mixer-replay) checks stereo PCM and voice state against the original Windows mixer.
- The [keyboard replay](portable_cpp_plan.md#keyboard-replay-and-joystick-controls) compares buffered input, repeat timing and character history with Windows.
- Add `--wav-out FILE` to record [live race sounds](portable_cpp_plan.md#live-race-sounds).

### Menus, Settings & Startup

- The [menu replay](portable_cpp_plan.md#headless-menu-navigation) checks navigation against the Windows page and route tables. Use repeated `--tap` options with `rd_headless` to script key presses.
- Use `--settings-in` and `--settings-out` to [load and export menu settings](portable_cpp_plan.md#menu-settings) in the original version 30 format. Export requires a new file.
- The [offline race startup replay](portable_cpp_plan.md#offline-race-startup) checks menu confirmation, racer selection and initial track loading on all seven tracks.
- The [startup trace comparison](portable_cpp_plan.md#startup-trace-comparison) covers CD detection and menu entry.
- The [animated menu backdrop](portable_cpp_plan.md#animated-menu-backdrop) plays all 24 sequences from `DEFAULT.PSQ`.
- The menu draws [joined panels](portable_cpp_plan.md#menu-panel-backgrounds) behind labels and values.
- The [car selector](portable_cpp_plan.md#car-selection-models) renders three rotating models.
- Each [course loading screen](portable_cpp_plan.md#track-loading-screen) shows the original artwork and localized progress indicator.
- A [wave transition](portable_cpp_plan.md#menu-and-race-transitions) closes the menu and reveals the race grid.
- Save the final [indexed frame](portable_cpp_plan.md#indexed-menu-pages) with `--frame-out FILE.tga`.

### Track, Vehicle & Scene Construction

- The [road replay](portable_cpp_plan.md#road-construction) compares recentered meshes, placements, route branches and headings with Windows.
- The [vehicle setup replay](portable_cpp_plan.md#vehicle-setup-and-starting-grid) checks AI car choices, model geometry, torque tables, starting positions and camera offsets.
- The [scene replay](portable_cpp_plan.md#offline-scene-construction) checks object creation and placement against Windows on all seven tracks with scenery detail enabled and disabled.
- [Track splines and ghost playback](portable_cpp_plan.md#track-splines-and-ghost-playback) cover both rails, moving scenery and recorded car poses. Use:
  ```sh
  port/build-san/rd_headless --ghost-in build/ghosts/original/MOOSEJAW.GST --render-ghost --trace-out replay.jsonl
  ```
  to trace the recording with indexed frame hashes. The trace includes the [ground material](portable_cpp_plan.md#ground-contacts) at the car origin and [wheel materials and lap crossings](portable_cpp_plan.md#wheel-surfaces-and-lap-crossings).

### Driving, Physics, Hazards & Particles

- For [full headless races](portable_cpp_plan.md#full-headless-races), `--auto-drive` gives the first car to the AI. Use `--auto-drive-both` to include the second local car in split screen. `--until-results` stops on the first results frame.
- The [countdown and starting grid](portable_cpp_plan.md#countdown-and-starting-grid) run in solo and split screen.
- The [dynamics](portable_cpp_plan.md#vehicle-dynamics) and [powertrain](portable_cpp_plan.md#vehicle-powertrain) replays check motion and engine force separately.
- [Keyboard driving](portable_cpp_plan.md#keyboard-driving) and [joystick driving](portable_cpp_plan.md#joystick-driving) work in the headless race loop for one or two local players.
- [Computer drivers](portable_cpp_plan.md#computer-drivers) follow the track and race against local players.
- [Vertical motion](portable_cpp_plan.md#vertical-motion) includes gravity, ride height, rebound and landing sounds.
- [Water landings](portable_cpp_plan.md#water-landings) produce a splash before the car returns to the road.
- [Front wheels and body lean](portable_cpp_plan.md#front-wheels-and-body-lean) respond to steering and acceleration. The attachment on model 7 bends with the body.
- [Vehicle collisions](portable_cpp_plan.md#vehicle-collisions) can push other cars on the grid or temporarily flatten one car on close contact.
- [Scenery hazards](portable_cpp_plan.md#scenery-hazards) can wreck a car, launch it, flatten it or send it into a spin. USA emitters and Iceland spins throw rotating fragments with smoke trails.
- [Austria’s hazards](portable_cpp_plan.md#rolling-wrecks) can send a car tumbling before it returns to the road.
- [Wreck recovery](portable_cpp_plan.md#wreck-recovery) returns cars to the road once the landing area is clear.
- [Smoke](portable_cpp_plan.md#smoke-particles) rises from track emitters, rear tires and flattened cars. Cars kick up dust at all four wheels when they land on dusty surfaces. Rolling wheels throw [loose dirt](portable_cpp_plan.md#loose-dirt) on three materials.
- [Track boundaries](portable_cpp_plan.md#track-boundaries) use exposed mesh edges for wall response.
- [Turbo](portable_cpp_plan.md#turbo) uses right Shift for player one by default. Turbo activation produces a ten-puff burst. Model 8 also emits exhaust from two pipes under throttle.
- [Race weather](portable_cpp_plan.md#race-weather) adds rain in Canada, ambient sound in the USA and snow in Austria.

### Modes, HUD, Ghosts & Results

- [Race standings](portable_cpp_plan.md#race-standings) track progress and finish order.
- [Time-trial recording](portable_cpp_plan.md#time-trial-recording) exports a new GST with `--ghost-out FILE`.
- Solo time trials retain faster ghosts for rematches. Use `--ghost-out FILE` to export a run.
- Use `--race-ghost FILE` to [drive against a GST](portable_cpp_plan.md#live-ghost-opponent) and `--hold SCAN BEGIN END` to schedule a held key by tick.
- The [road signs](portable_cpp_plan.md#road-signs) include a wrong-way warning in each local view.
- [Race panels](portable_cpp_plan.md#race-panels) show the start sequence, gear and turbo charge.
- The [instruments](portable_cpp_plan.md#race-instruments) include lap times, position, RPM and speed.
- Use P or Escape to [pause a race](portable_cpp_plan.md#local-pause-menu).
- Hold [rear view](portable_cpp_plan.md#rear-view) with the apostrophe key for player one or S for player two.
- [Pursue mode](portable_cpp_plan.md#pursue-eliminations) marks the last driver with a smoke trail and eliminates them on each lap.
- Press Tab to cycle [finish cameras](portable_cpp_plan.md#finish-cameras) during results.
- [Race results](portable_cpp_plan.md#local-race-results) show track times, championship points and Pursue ranks. Press the grave accent key to hide or show the standings.
- [Championship retries](portable_cpp_plan.md#championship-retries) cost one credit per attempt. Each tire on the retry screen represents one remaining credit.
- [Winning a solo championship](portable_cpp_plan.md#solo-championship-awards) unlocks another car. Use `--settings-out FILE` to keep progress.
- [Split-screen championships](portable_cpp_plan.md#split-screen-championship-awards) show both drivers’ final ranks and points without changing unlocks.
- Use `--settings-out FILE` to save updated [Best Times](portable_cpp_plan.md#best-times-after-a-race).

### Music & Intro Clips

- The [soundtrack](portable_cpp_plan.md#automatic-cd-music) follows the menu and course. Use `--no-music` to isolate effects.
- Use `--intro` for the [six intro clips](portable_cpp_plan.md#menu-intro-playback) with optional WAV recording.
