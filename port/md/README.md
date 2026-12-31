# Racing Dynamite Intent (`port/md`)

Racing Dynamite combines an 803/803 pure C89 Windows oracle (`decomp/`) of *Ignition* (1997, `IGN_WIN.EXE`) with a native C++20/SDL3 port (`port/`) for Linux `x86_64` and future ARM64.

## Module Map

- `decomp/`: frozen pure C89 reconstruction of `IGN_WIN.EXE` (behavioral oracle).
- `port/core/`: OS-free C++20 simulation, physics, AI, audio mixer, formats, and software renderer (`librd_core.a`).
- `port/backends/`: platform implementations for `rd_core` (`headless` and `sdl3`).
- `port/assets/`: Enhanced pack discovery, manifest validation, PNG/font decoding and artwork export.
- `port/enhanced/`: OpenGL 3.3 Core race renderer, HAL proxies, Hor+, interpolation, and settings.
- `port/ui/`: Clay layout, `IgnitionMenu` engine, HD `TEST.PFM` backdrop, fonts, transitions, and `UiHost`.
- `port/launcher/`: read-only retail media detection, extraction, validation, and setup UI.
- `port/mod_tools/`: isolated Dear ImGui editor shell (`racing_dynamite_tools`).
- `port/apps/`: player executable (`racing_dynamite`), headless runner (`rd_headless`), and tools executable.
- `port/tests/`: CTest unit/GL suites and Python differential replay scripts.
- `docs/`: formal specs, binary format tables, reverse-engineering notes, and detailed plans.
- `tmp/`: ephemeral plans and `TODO.md` notes (ignored by Git).

## Core Invariants

- Do not alter frozen `tracking/` baselines or weaken `decomp/` qualification.
- Do not modify `port/core/` or `decomp/` from Enhanced Edition, Launcher, UI, or Mod Tools (zero-core-touch invariant).
- Route all 80-bit extended-precision math through `rd/core/math/x87_trig.h` so `SoftExt80` builds contain zero x87 instructions.
- Register every new port target, source file, and test in both `port/CMakeLists.txt` and `port/configure_ninja.py`.
- Keep `IGN_WIN.BTZ` and `GHOSTS/*.GST` 1:1 compatible with `IGN_WIN.EXE`.

## Rules

- Update `port/md/` first when intent, architecture, or invariants change. Then update code and tests.
- When behavior, architecture, invariants, setup, or commands change, update `port/md/` (and `## File Index`), `../../docs/`, and `../../README.md` in the same change.
- Write all files in `port/md/` in Simplified Technical English (ASD-STE100).
- Keep formal specifications, format byte tables, and reverse-engineering logs in `../../docs/`. Link to them instead of copying them here.
- Put temporary plans and `TODO.md` files in `tmp/`.

## File Index

- [features/core-engine.md](features/core-engine.md): OS-free C++20 engine, HAL boundaries, C adapters, and 80-bit math rules
- [features/asset-packs.md](features/asset-packs.md) defines pack order, image, font, audio, intro video, 3D `.TEX` and custom session limits, menu/results/trophy/loading/HUD artwork, custom fonts, soundtrack/SFX overrides, HD intro clip sources, hybrid RGBA8 3D scene textures, custom track/car slot mounting, car bank assembly, isolated custom saves/ghosts, 3Dfx `.TFX` patch validation and non-destructive composition, pack manager, hot reload, exporters and isolation from Original Graphics.
- [features/enhanced-edition.md](features/enhanced-edition.md): zero-core-touch HAL proxies, GL_RG8UI renderer, OpenGL 3.3 3Dfx Glide pipeline, Enhanced 3Dfx settings (`tfx_effects`, `texture_filter_3d`), Classic 3Dfx Edition preset, race menu text and chrome, Hor+, network timing, input transitions, interpolation, startup wipe and F1/R3 toggle
- [features/ui-system.md](features/ui-system.md): Clay and Ignition-native menus, retail font bytes, mouse input, HUD notices, HD capital letter proportions, larger tooltips and footer instructions, Car Select label alignment, HD menu chrome, HD and 3Dfx TEST.PFM backdrop, `glide_materials`, and mod tools isolation
- [features/track-editor.md](features/track-editor.md): in-game Dear ImGui Track Viewer/Editor (WIP), Pre-Game Main Menu entry, GL attach/detach hygiene, fast .SRF rebuild, `<profile>/tracks/` overlays, instant playtest, and spline track creator
- [features/launcher-and-shell.md](features/launcher-and-shell.md): single executable flow, 5-option main menu with Classic 3Dfx preview, safe retail and optional 3Dfx `.TFX` import, asset selection, `--mode 3dfx`, `--3dfx-dir`, controller startup, and main menu boundaries
- [data/profiles-and-saves.md](data/profiles-and-saves.md): unified profile layout (Original + Classic 3Dfx + Enhanced), Original display settings, .BTZ/.GST compatibility, `launcher.json` `tfx_dir`, atomic writes, and JSON sidecars
- [infrastructure/decomp-oracle.md](infrastructure/decomp-oracle.md): Windows C89 oracle rules, VC4.2 qualification, and historical reports
- [infrastructure/build-and-testing.md](infrastructure/build-and-testing.md): compiler targets, guarded builds, required GL tests, and replay suites
