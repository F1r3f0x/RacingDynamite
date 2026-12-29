# Asset Pack, HD Override & Mod Content Architecture

This document specifies the design, manifest schema, dual resolution architecture (`LayeredVfs` + semantic `AssetRegistry`), renderer integration bridging `GL_RG8UI` indexed rendering and `RGBA8` true-color overrides, procedural HD chrome shaders, audio/intro override hooks, additive custom content rules, authoring tools, and phased implementation roadmap for adding new and high-resolution assets to **Racing Dynamite** (Enhanced Edition).

> **Phase 2 menu chrome and beveled fonts are implemented**, including Pause and Results. HD badges, trophies and pack infrastructure remain planned. Phases 1–5 preserve the **zero-core-touch invariant** (`git diff port/core/ decomp/` empty). Phase 6 describes the limits on single-slot custom content and the optional core changes needed for larger rosters. **Play Original** remains unaffected. **`F1` / Gamepad `R3`** bypasses HD and pack overrides whenever Original Graphics is active.

---

## 1. Overview, Goals & Design Principles

### In-Scope Asset Categories

1. **2D UI, Menus, HUD, Loading Screens & Fonts** — High-resolution `RGBA8` PNG sprites and sheets (`IGN_LOGO`, car banners, track cards, flags, lobby icons, badges, trophies, HUD dials/gears/signs/start lights, track loading backdrops) plus `.TTF`/`.OTF` fonts with styled metallic bevel rendering.
2. **Procedural HD Chrome** — Analytical GLSL signed-distance-field (SDF) replacements for `MENUBKG.DAT` stepped pill bands, `N_SYSGFX.PIC` quarter-circle rounded screen corners, and the `800×405` `Game_InitViewGradientTable` wave transition table — crisp at any resolution without upscaling bitmaps.
3. **3D Textures (`.TEX` Overrides)** — True-color `RGBA8` page and sub-rect overrides for `MENUCAR.TEX`, `TEST.PFM` menu backdrop banks (`BALTAZAR/DATA/TEXTURES/*.TEX`), race vehicle sheets (`CARS/CARS.TEX`), shared effects (`GENERAL/*.TEX`), and circuit texture banks (`LEVELS/<TRACK>/<TRACK>.TEX`).
4. **Audio & Intro Videos** — `.WAV`/`.FLAC`/`.OGG` SFX and soundtrack overrides decoded via `libsndfile` + `LayeredVfs`, plus HD intro clip overrides replacing the six `320×200` `IGN*.CDP` animations while keeping `rd_core` timing, skip inputs, SFX, and fades synchronized.
5. **Additive Gameplay Content** — New custom tracks and custom cars declared through the same `pack.json` manifest, storing records and ghosts in `<profile>/enhanced_save.json` (`"custom_content"`) and `<profile>/enhanced_ghosts/` without modifying `IGN_WIN.BTZ`.

### Core Architectural Invariants

- **Read-only retail installation**: Extracted retail game files (`launcher.json` `assets_dir`) are never modified, overwritten, or repackaged.
- **Unified pack format**: Both **built-in / bundled packs** (`<app>/packs/`) and **user / community mod packs** (`<profile>/packs/`) share the exact same `pack.json` manifest format, validation rules, and layered priority resolution.
- **Per-asset fallback**: A partial pack that overrides only one logo, one road-sign sheet, or one track texture page seamlessly falls back to retail assets for every other Asset ID.
- **Zero new heavy dependencies**: Reuses libraries already present and verified in the port build (`nlohmann_json 3.12`, `libpng 1.6`, `freetype2 26.7`, `libsndfile 1.2`, `SDL3 3.4`, OpenGL 3.3 Core).
- **Strict Classic isolation**: **Play Original** never mounts Enhanced asset packs. Inside Enhanced Edition, toggling **`F1` / Gamepad `R3`** into Original Graphics bypasses `AssetRegistry`, procedural chrome, HD fonts, HD intros, and RGBA 3D textures so the frame matches `ctx.primary_surface` identically.

---

## 2. Pack Distribution, Directory Layout & `pack.json` Manifest

### Discovery Roots & Resolution Precedence

Packs are discovered from four roots and stacked from **lowest** to **highest** precedence (higher priority overrides lower priority per Asset ID and per VFS relative path):

| Priority Layer | Root | Purpose | Enabled In |
| :--- | :--- | :--- | :--- |
| **1 (Lowest)** | `assets_dir` (`launcher.json` / `--assets`) | Extracted retail 1997 game data (strictly read-only). | Original + Enhanced |
| **2** | `<app>/packs/` | Built-in / bundled packs (e.g., `builtin_procedural_chrome`, optional first-party HD packs). | Enhanced only |
| **3** | `<profile>/packs/` | User-installed / community mod packs, enabled and ordered via `enhanced.json` `"enabled_packs"`. | Enhanced only |
| **4 (Highest)** | `--pack DIR` (repeatable CLI flag) | Developer / test override packs mounted last without editing `enhanced.json`. | Enhanced only |

Within the same root, ties break by manifest `"priority"` (ascending: higher integer wins), then lexicographically by `"id"` for deterministic resolution.

### Pack Directory Layout

Initially, every pack is a plain directory containing `pack.json` and referenced assets. Reading is abstracted behind an `IPackSource` interface (`exists`, `read_file`, `list_dir`) so a `.zip` / `.rdpack` archive backend can be added later without changing `AssetRegistry` or any renderer:

```text
<pack_root>/
├── pack.json              # Required manifest (schema_version = 1)
├── raw/                   # Optional 1:1 LayeredVfs retail-path overrides (.WAV, .PAT, .COL, .MSH, .SRF, ...)
├── ui/                    # Menu/system RGBA8 PNGs (IGN_LOGO, flags, car banners, track cards, badges)
├── hud/                   # Race HUD RGBA8 PNGs (dial, gears, signs, start lights, trophies, podium banners)
├── loading/               # Track loading backdrops (loading.track.0..6)
├── fonts/                 # Optional .TTF/.OTF fonts or upscaled .LFT glyph sheets
├── textures/              # Optional HD RGBA8 .TEX page or sub-rect PNG overrides
├── audio/                 # Optional remapped .WAV/.FLAC/.OGG SFX and music tracks
├── video/                 # Optional HD intro frame sequences (or future encoded video clips)
├── tracks/                # Optional additive custom track bundles + <TRACK>.json sidecars
└── cars/                  # Optional additive custom car bundles + <CAR>.json sidecars
```

### `pack.json` Manifest Schema

```json
{
  "schema_version": 1,
  "id": "example_hd_pack",
  "name": "Example HD Remaster Pack",
  "version": "1.0.0",
  "author": "Author Name",
  "description": "High-resolution UI, HUD, textures, audio, and custom content example.",
  "priority": 100,
  "style_flags": {
    "procedural_chrome": true,
    "analytical_wave": true,
    "prefer_beveled_ttf": false
  },
  "vfs_overrides": "raw/",
  "overrides": {
    "ui.logo": {
      "path": "ui/ign_logo.png",
      "logical_size": [173, 57],
      "pivot": [0.0, 0.0],
      "filter": "linear",
      "mipmaps": true
    },
    "ui.car_banner.*": {
      "path": "ui/cars/car_{index}.png",
      "indices": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10]
    },
    "ui.flag.sheet": {
      "path": "ui/flags_hd.png",
      "grid": [1, 12],
      "maps_to": "ui.flag.{index}"
    },
    "hud.sign.sheet": {
      "path": "hud/signs_hd.png",
      "grid": [4, 4],
      "maps_to": "hud.sign.{index}"
    },
    "hud.atlas": {
      "path": "hud/panel_hd.png",
      "rects": {
        "hud.dial": { "rect": [0, 0, 512, 512], "logical_size": [128, 128] },
        "hud.dial_hub": { "rect": [512, 0, 128, 128], "logical_size": [32, 32] }
      }
    },
    "loading.track.0": "loading/canada.png",
    "font.menu.red_lite": {
      "ttf": "fonts/eurostile_bold.ttf",
      "style": "bevel_red_lite",
      "bevel_px": 2.0,
      "shadow_offset": [1.0, 1.5]
    },
    "tex.menucar.page.0": "textures/menucar_page0.png",
    "tex.track.canada.page.0": {
      "path": "textures/canada_page0.png",
      "mipmaps": true,
      "anisotropy": 8
    },
    "tex.track.canada.page.3.sub.0": {
      "path": "textures/canada_asphalt_tile.png",
      "uv_rect": [0, 0, 128, 128]
    }
  },
  "audio": {
    "music.track.02": "audio/music/track02.flac",
    "sfx.cars.cooper.00_a": "audio/sfx/cooper_idle_hq.wav"
  },
  "video": {
    "video.intro.ign1": {
      "kind": "png_sequence",
      "dir": "video/ign1",
      "pattern": "frame_{index:04d}.png",
      "frame_count": 150,
      "fps": 18.0
    }
  },
  "tracks": [
    {
      "id": "custom_alpine_loop",
      "name": "ALPINE LOOP",
      "dir": "tracks/alpine_loop",
      "manifest": "tracks/alpine_loop/track.json",
      "base_theme": 4,
      "mount_slot": null
    }
  ],
  "cars": [
    {
      "id": "custom_rally_gt",
      "name": "RALLY GT",
      "dir": "cars/rally_gt",
      "manifest": "cars/rally_gt/car.json",
      "base_slot": null
    }
  ]
}
```

### New `enhanced.json` Fields

[`EnhancedConfig`](../port/enhanced/include/rd/enhanced/enhanced_config.hpp) reads and writes `procedural_chrome` and `hd_fonts` in schema version 1. Missing keys use the defaults below. Unrecognized font modes also select `auto`. The `enabled_packs` and `hd_textures` fields are planned.

```json
{
  "enabled_packs": ["builtin_procedural_chrome", "example_hd_pack"],
  "procedural_chrome": true,
  "hd_textures": true,
  "hd_fonts": "auto"
}
```

| Field | Values | Default | Behavior |
| :--- | :--- | :--- | :--- |
| `"enabled_packs"` | `string[]` (pack IDs, lowest → highest priority) | `["builtin_procedural_chrome"]` | Controls active packs and explicit override order. |
| `"procedural_chrome"` | `bool` | `true` | Live **Enhanced Settings → GRAPHICS → HD CHROME** switch for menu and race capsules, hints, toasts, rounded corners and the iris. Works without a pack. |
| `"hd_textures"` | `bool` | `true` | Enables the `RgbaSceneRenderer` path whenever active packs supply `RGBA8` `.TEX` overrides for the current scene. |
| `"hd_fonts"` | `"auto"` \| `"lft"` \| `"beveled_ttf"` | `"auto"` | Live **GRAPHICS → HD FONTS** choice. AUTO follows HD CHROME. OFF selects `.LFT` bitmaps. ON requests beveled FreeType text regardless of chrome. |

---

## 3. Dual Resolution Architecture & Module Map

```mermaid
flowchart TD
    PACKS["Pack Roots (app/packs, profile/packs, --pack)"] --> PM["PackManager (manifest scan, order, validation)"]
    RETAIL["Retail assets_dir (read-only)"] --> LVFS["LayeredVfs (hal::IFileSystem)"]
    PM -->|"raw/ VFS layers"| LVFS
    PM -->|"semantic overrides"| REG["AssetRegistry (rd_assets_core - zero SDL/GL)"]

    ORIG["Play Original / F1 Classic"] -->|"Bypass packs completely"| RETAIL_DIRECT["Direct PosixCaseInsensitiveVfs + ctx.primary_surface"]

    ENH["EnhancedRunner (port/enhanced/)"] --> LVFS
    ENH --> REG
    LVFS -->|"1:1 .WAV/.PAT/.COL/.MSH/.SRF/.TRI"| CORE["port/core/ (librd_core.a) - UNTOUCHED"]
    REG --> CACHE["GpuAssetCache (RGBA8 mipmaps, LRU, hot-reload)"]
    CACHE --> OVL["HdOverlayPass (post-resolve RGBA8 quads + iris mask)"]
    CACHE --> RGBA3D["RgbaSceneRenderer (opt-in when HD .TEX active)"]
    ENH --> UI["GlUiRenderer"]
    UI --> MENU["IgnitionMenuRenderer"]
    MENU --> PROC["rd_ui_gl ProceduralChromeRenderer (SDF bands, corners, wave)"]
    ENH --> PIPE["GlIndexedPipeline (bit-exact GL_RG8UI default path)"]
    PIPE --> OVL
    PIPE -->|"resolved menu or race scene"| MENU
    RGBA3D --> OVL
    OVL --> CLAY["ClayGlRenderer (port/ui/)"]
    CLAY --> IMGUI["ImGuiHost (racing_dynamite_tools only)"]
```

### Why Both `LayeredVfs` and `AssetRegistry` Are Required

1. **`LayeredVfs`** implements [`rd::hal::IFileSystem`](../port/core/include/rd/core/hal/vfs.hpp) on top of [`PosixCaseInsensitiveVfs`](../port/backends/headless/headless_backend.hpp). It transparently serves **format-compatible retail overrides** — `.WAV`/`.PAT` audio, `music/track02..08.{flac,ogg,wav}`, `.COL` palettes, or custom retail-format `.MSH`/`.PLC`/`.SRF`/`.TRI` track files — with zero changes to `port/core/`.
2. **`AssetRegistry`** resolves modern **true-color HD assets** (`RGBA8` PNGs, `.TTF`/`.OTF` fonts, HD intro sequences, and additive content metadata) by **stable semantic Asset IDs**. This insulates artists and mod authors from fragile 1997 byte offsets (such as `0xfb4e` inside `N_SYSGFX.PIC`, `rd_menu_image()` slices in `BILAR.PIC`/`TRK_SPR.PIC`, `rd_hud_layouts` pixel rectangles, or `999`/`0x567e`/`0x56d7` offsets inside `N_SYSG_2.PIC`) and lets the renderer distinguish indexed retail bitmaps from true-color `RGBA8` replacements.

### Module & Build-Target Map

All new libraries, executables, and tests are registered in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py) (compiling third-party headers with `-isystem` where applicable):

| Module / Directory | Target | Dependencies | Responsibility |
| :--- | :--- | :--- | :--- |
| `port/assets/` *(headless)* | `rd_assets_core` (STATIC) | `rd_core`, `nlohmann_json`, `libpng` | `IPackSource` (`FolderPackSource`), `PackManager`, `pack.json` validation, `LayeredVfs`, semantic `AssetRegistry`, PNG decoder, and retail template exporter logic. **Zero SDL/GL dependency** (fully headless-testable). |
| `port/assets/` *(SDL3 + GL3)* | `rd_assets_gl` (STATIC) | `rd_assets_core`, `rd_ui_gl`, `SDL3`, `freetype2` | `GpuAssetCache` (lazy `RGBA8` upload, mipmaps, anisotropy, hot-reload), `HdOverlayPass` (ordered post-resolve quads with wave/iris mask uniforms) and `IIntroClipSource`. |
| `port/ui/` | `rd_ui_gl` | SDL3, OpenGL 3.3 Core | `IgnitionMenuRenderer::render_layers` coordinates the foreground with `ProceduralChromeRenderer` bands, corners and iris in the resolved framebuffer. |
| `port/enhanced/` | `rd_enhanced` / `rd_enhanced_sdl` | `rd_assets_gl` *(new)* | Wires `AssetRegistry` into `HdInGameMenuRenderer`, `GlRaceRenderer` (including native Pause/Results + `RgbaSceneRenderer`), and `EnhancedRunner` (loading screens, intros, `F2` pack manager). |
| `port/mod_tools/` | `racing_dynamite_tools` | `rd_mod_tools`, `rd_assets_gl` | Adds `--export-assets OUT_DIR` CLI template exporter and dockable **Asset Pack Inspector** (`IModTool`) with texture preview and one-click hot-reload. |
| `port/tests/` | `rd_assets_tests`, `rd_assets_gl_tests` | `rd_assets_core` / `rd_assets_gl` | CTest suites verifying manifest parsing, priority stacking, path-traversal rejection, `LayeredVfs`, per-asset fallback, procedural SDF rendering, iris masking, and `F1`/`R3` bypass. |

---

## 4. Complete Semantic Asset ID Catalog

Every visual, font, texture, audio, and video asset inventoried from the retail disc receives a stable semantic Asset ID. Retail dimensions reflect the original files inspected from `IGN_WIN.EXE` assets (see [`formats/pic.md`](formats/pic.md), [`formats/menubkg_dat.md`](formats/menubkg_dat.md), [`formats/lft.md`](formats/lft.md), [`formats/cdp.md`](formats/cdp.md), and [`formats/tex_tab.md`](formats/tex_tab.md)).

### 4.1 Menus & System UI

| Semantic Asset ID | Retail Source File | Original Dimensions | Where Used |
| :--- | :--- | :--- | :--- |
| `ui.logo` | `BALTAZAR/DATA/IGN_LOGO.PIC` | `173×57` | Main/in-game menu header logo |
| `ui.flag.{0..11}` | `BALTAZAR/DATA/FLAGGOR.PIC` | `61×53` ea. (`61×636` sheet) | Language selection screen (page `24`) |
| `ui.car_banner.{0..10}` | `BALTAZAR/DATA/BILAR.PIC` | `186×671` sliced (`rd_menu_image(0, id)`) | Car selection banners (pages `16`/`17`) |
| `ui.track_card.{0..6}` | `BALTAZAR/DATA/TRK_SPR.PIC` | `115×693` sliced (`rd_menu_image(1, slot)`) | Track selection cards (page `15`) |
| `ui.car_select_frame` | `BALTAZAR/DATA/CAR_SEL.PIC` | `255×74` | Car selection foreground frame |
| `ui.lobby_car.{0..11}` | `N_SYSGFX.PIC` (`0x34e`, 4×3 grid) | `51×44` ea. | Multiplayer lobby & results car icons |
| `ui.credit_logo.{0..1}` | `N_SYSGFX.PIC` (`0xfb4e`, `0x1354e`) | `253×58`, `126×106` | Idle credits screen logos |
| `ui.loading_emblem` | `N_SYSGFX.PIC` (`0xc1e7`) | `61×58` | Track loading screen emblem |
| `ui.rank_badge.{0..5}` | `N_SYSGFX.PIC` (`x=227, y=80+24*i`) | `29×24` ea. | Race results rank badges (`1st`–`6th`) |
| `ui.credit_icon` | `N_SYSGFX.PIC` (`x=204, y=0`) | `28×25` | Championship credit / continue icon |
| `ui.game_over` | `N_SYSGFX.PIC` (`x=0, y=190`) | `153×50` | Out-of-credits Game Over popup |
| `ui.corner.{0..3}` | `N_SYSGFX.PIC` (`x=236, y=20*i`) | `20×20` ea. | 4 rounded screen corner masks *(or procedural SDF)* |
| `ui.panel_bands` | `MENUBKG.DAT` (`37,720` B) | `32×19` / `16×19` tiles + 24 fill stops | Menu, Pause & Results stepped pill bands *(or procedural SDF)* |

### 4.2 Track Loading Screens

| Semantic Asset ID | Retail Source File | Original Dimensions | Where Used |
| :--- | :--- | :--- | :--- |
| `loading.track.{0..6}` | `LEVELS/<TRACK>/<TRACK>.PIC` | `320×200` ea. | Track loading backdrops (`canada`, `usa`, `carib`, `brazil`, `austria`, `iceland`, `japan`) |

### 4.3 Race HUD & Championship Awards

Enhanced Edition selects tier 2 (`800×600` `H_` assets) where available via `select_hud_tier()` in [`gl_race_renderer.cpp`](../port/enhanced/src/gl_race_renderer.cpp). Note that retail start lights always source from `N_PANGFX.PIC` even in tier 2.

| Semantic Asset ID | Retail Source File (Tier 2 / High) | Original Dimensions | Where Used |
| :--- | :--- | :--- | :--- |
| `hud.dial` | `H_PAN1.PIC` (rect `3`) | `256×256` sheet | Speedometer dial face |
| `hud.dial_hub` | `H_PAN1.PIC` (rect `26`) | `256×256` sheet | Speedometer needle center cap |
| `hud.boost_bezel` | `H_PAN1.PIC` (rect `27`) | `256×256` sheet | Turbo bar foreground bezel |
| `hud.turbo_icon.{0..1}` | `H_PAN1.PIC` (rects `28`, `29`) | `256×256` sheet | Turbo ready / active indicator icons |
| `hud.gear.{0..8}` | `H_PAN2.PIC` (rects `4..12`) | `256×320` sheet | Gear indicator (`R`, `N`, `1`–`7` frames) |
| `hud.label.{lap,time,pos}` | `H_PAN1.PIC` (rects `0..2`) | `256×256` sheet | Race readout label plates |
| `hud.start_light.{0..3}` | `N_PANGFX.PIC` (rect `33` base) | `227×271` sheet | Starting countdown light sequence |
| `hud.sign.{0..15}` | `H_SIGNS.PIC` (4×4 grid) | `64×64` ea. (`256×256` sheet) | Turn, jump, fork & wrong-way road signs |
| `hud.podium_banner.{0..2}` | `N_SYSG_2.PIC` (`999`, `0x567e`, `0x56d7`) | `89×84` ea. (`242×172` sheet) | In-race 1st / 2nd / 3rd finish banners |
| `hud.trophy.{0..3}.{0..2}` | `POKAL.PIC` (4 leagues × 3 places) | `61×93` to `69×136` ea. (`207×426` sheet) | Championship podium & award trophies |
| `hud.pursue.{bar,car.*}` | Pursue progress sprites (`N_SYSGFX.PIC`) | Various | Pursue mode progress bar & racer markers |

### 4.4 Fonts

| Semantic Asset ID | Retail Source File | Original Height | Override Options |
| :--- | :--- | :--- | :--- |
| `font.menu.{red_lite,red_dark,red_grey}` | `BALTAZAR/DATA/RED_*.LFT` | `15 px` | Upscaled `.LFT` PNG atlas **or** `.TTF`/`.OTF` + metallic bevel style |
| `font.menu.{blue_lite,blue_dark,blue_grey}` | `BALTAZAR/DATA/BLUE*.LFT` | `15 px` | Upscaled `.LFT` PNG atlas **or** `.TTF`/`.OTF` + metallic bevel style |
| `font.ui.{small,mini,result}` | `FONTS/{SMALL,MINI,RESULT}.LFT` | `12 / 8 / 10 px` | Upscaled `.LFT` PNG atlas **or** `.TTF`/`.OTF` |
| `font.hud.{pos,speed,yellow}` | `FONTS/{POS,SPEED,YELLOW}_H.LFT` | `66 / 29 / 24 px` | Upscaled `.LFT` PNG atlas **or** `.TTF`/`.OTF` + bevel/outline |

### 4.5 3D Texture Banks

Both **whole-page overrides** (drop-in `1024×1024` / `2048×2048` PNG replacing a `256×256` page) and **sub-rect UV overrides** (`uv_rect: [x, y, w, h]` in original `256×256` coordinates) are supported so artists can replace individual textures without manually repacking entire sheets:

| Semantic Asset ID Pattern | Retail Source File | Page Count (`256×256`) | Used By |
| :--- | :--- | :--- | :--- |
| `tex.menucar.page.{0..5}` | `BALTAZAR/DATA/MENUCAR.TEX` | 6 | 3D car previews (`MENUCAR.MSH`) |
| `tex.menu_bg.<bank>.page.{i}` | `BALTAZAR/DATA/TEXTURES/<BANK>.TEX` | 0.5–16 (`CANADA`, `CARS`, `DIVSPR`, `LIGHT`, `SMOKE`, `DARKSMOK`, `BOOM`, `EXSMOKE`) | HD `TEST.PFM` moving menu backdrop |
| `tex.cars.page.{0..5}` | `CARS/CARS.TEX` | 6 | In-race vehicle bodies & wheels |
| `tex.general.<bank>` | `GENERAL/<BANK>.TEX` | 0.5–1 (`BOOM`, `DARKSMOK`, `DIVSPR`, `EXSMOKE`, `LIGHT`, `SMOKE`) | Explosions, smoke, dust, lights, flares |
| `tex.track.<name>.page.{0..N}` | `LEVELS/<TRACK>/<TRACK>.TEX` | 15.75–16.25 per track | Circuit terrain, roads, scenery, animated groups |

### 4.6 Audio & Intro Videos

| Semantic Asset ID Pattern | Retail Source File | Format | Override Mechanism |
| :--- | :--- | :--- | :--- |
| `audio.music.track.{02..08}` | `music/track02..08.flac` (from CD/GOG) | Red Book audio | `LayeredVfs` / `pack.json` `"audio"` → `TocCdAudio` (`libsndfile`) |
| `audio.sfx.<bank>.<name>` | `CARS/*/SOUND/*`, `LEVELS/*/SOUND/*`, menu banks | `.WAV` / `.PAT` PCM | `LayeredVfs` or `pack.json` `"audio"` → `SampleBanks` (`libsndfile`) |
| `video.intro.{ign1,ign2,ign3_0,ign3_1,ign3_2,ign3_3}` | `BALTAZAR/DATA/IGN*.CDP` (522 total frames) | `320×200` 8-bit RLE | `IIntroClipSource` (PNG sequence or future video codec) |

---

## 5. Renderer Integration (Bridging `GL_RG8UI` Indexed ↔ `RGBA8` True-Color)

Because [`GlIndexedPipeline`](../port/ui/include/rd/ui/gl_indexed_pipeline.hpp) stores 8-bit palette indices in `GL_RG8UI` until `resolve()`, true-color HD `RGBA8` PNGs and anti-aliased fonts cannot pass through `GL_RG8UI` without losing color fidelity and smooth alpha edges. The integration handles all three rendering tiers cleanly while preserving the 4-pass GL state contract from [`ui_framework_plan.md`](ui_framework_plan.md#strict-4-pass-gl-state-contract).

### 5.1 2D UI, Menus, Loading Screens, HUD, Pause & Results (`HdOverlayPass`)

Keep `GlIndexedPipeline` untouched for all un-overridden retail sprites and LUT compositing, and add an ordered post-resolve **`HdOverlayPass`** running after `GlIndexedPipeline::resolve()` (strict GL state order: **`GlIndexedPipeline` → `GlFrameBlitter` → `HdOverlayPass` / `ClayGlRenderer` → `ImGuiHost`**):

- **Per-item override dispatch**: At each draw site in [`HdInGameMenuRenderer`](../port/enhanced/include/rd/enhanced/hd_in_game_menu_renderer.hpp) and [`GlRaceRenderer`](../port/enhanced/src/gl_race_renderer.cpp):
  - If `AssetRegistry` has an `RGBA8` override for that Asset ID, **skip** writing the sprite into the `GL_RG8UI` scratch buffer and push a sorted `HdQuad` (layer index, logical `320×200` or HUD viewport rect, pivot/origin, rotation angle, scale, tint/alpha, linear mipmapped texture handle).
  - If no override exists, execute the exact existing `GL_RG8UI` path unchanged.
- **Wave & iris mask synchronization**: Supply the active wave/iris transition progress (`m.opening_timer` / `m.pending_callback` / countdown wave) to `HdOverlayPass`'s fragment shader so HD logos, banners, and cards are clipped and darkened identically during *Ignition*'s circle wave transitions instead of floating above them.
- **Pause and Results artwork** – The bands and beveled text already render at framebuffer resolution. Future `HdOverlayPass` work adds pack fonts, rank badges and trophies to the same foreground. Read `ctx.world.pause` and `ctx.world.results` without modifying their contents.
- **HD track loading screens**: In `EnhancedRunner`, check `AssetRegistry` for `loading.track.<track_index>` (plus `ui.loading_emblem`) before falling back to `GlFrameBlitter::draw_frame_4_3()`.

### 5.2 Procedural HD Chrome (`ProceduralChromeRenderer`)

[`ProceduralChromeRenderer`](../port/ui/src/procedural_chrome.cpp) implements three GLSL 330 Core passes in `rd_ui_gl`. The pre-game edition picker enables them even when it uses the fallback backdrop and fonts. Enhanced Edition enables them when **HD CHROME** is on and Original Graphics is off. Switching HD CHROME off restores bitmap bands, corner sprites and indexed `kWaveFrag`. The switch leaves layout and hit rectangles unchanged.

1. **Bands** use the [retail cross-section](formats/menubkg_dat.md) as a reference. Each `MenuBandRow` gives a text span starting at `x + 13` and a center at `cell * 19 + offset + 12 + 7.5`. Each label and value has its own 22-unit-high capsule with round ends, a white/black/white rim, translucent crimson or cobalt fill and an offset shadow. The 19-unit row pitch lets the three-unit rims overlap. The shader uses the nearer capsule's distance at each pixel, so the ends stay round even on equal-width rows. Each column, banner and tooltip draws separately.
2. **Corners** use a rounded box over the backdrop or race viewport. A radius of one twelfth of the box height replaces the four `20×20` sprites. The edge fades to black through a soft inner shadow. During a race the radius is capped at the scaled HUD corner size to keep the timer legible.
3. **Iris** uses the existing transition progress. The vertical radius is `4 × progress × canvas height / 200` and the horizontal radius scales by `0.75 × canvas width / canvas height`. The outer 14% feathers to black. An active iris at progress ≤ 0.01 is fully black before notices. The shader needs no gradient texture.

In Enhanced Edition, [`GlUiRenderer`](../port/enhanced/src/gl_ui_renderer.cpp) owns one [`IgnitionMenuRenderer`](../port/ui/src/ignition_menu_renderer.cpp). Its `render_layers` method draws the requested layers into the resolved target in order. Bands come first, followed by foreground content, rounded corners, the iris and active notices. This also applies to offscreen wipe targets.

- **Controller pages** include Enhanced Settings, the network dialog and retail pages `0..23`. [`HdInGameMenuRenderer`](../port/enhanced/src/hd_in_game_menu_renderer.cpp) supplies the indexed scene and uses the same controller path for all 24 retail pages. The backdrop, logo and showcase hooks finish before resolve. Captions and sliders follow the capsules. For bitmap glyphs, the foreground shader removes the matching retail band fill. Settings over a paused race omits the logo and corners.
- **Language Selection and idle credits** retain their `320×200` positions on a 4:3 canvas. `HdInGameMenuRenderer` draws the flags or credits artwork into the indexed scene. It submits credit rows, foreground text, corners, iris and notices to the shared renderer.
- **Race menus** use [`GlRaceRenderer`](../port/enhanced/src/gl_race_renderer.cpp) to supply Pause, quit and restart confirmations, Results and retry choices. The shared renderer places capsules below labels, icons and scores. It respects the row reveal in Results and draws the race corners and iris. The HUD retains its retail fonts, sprites and scale.
- **Hints and toasts** use Clay layout. `ClayGlRenderer` borrows the menu's chrome renderer for `ignition_pill` commands and multiplies the capsule opacity by the toast fade.

#### Beveled menu text

[`UiFontAtlas`](../port/ui/src/ui_font_atlas.cpp) searches Linux system font directories for a bold sans-serif face. The search prefers Liberation Sans Bold and also accepts DejaVu Sans Bold, Noto Sans Bold and Fira Sans Bold. [The glyph builder](../port/ui/src/beveled_font.cpp) fits FreeType outlines to the bitmap cells at six times their size. It uses the height of H for the cap height and its fitted width as the horizontal scale limit for capitals. This keeps the strokes of I, M and V consistent even in unusually wide `MINI.LFT` cells. Narrower cells still constrain the outline. FreeType strokes each outline in black. Two offset copies of the glyph mask put a thin highlight along the upper left edge and a shadow along the lower right edge. The renderer generates the atlas on first use, uploads it with mipmaps and releases the temporary pixels. The face stays a solid color. Focused choices use bright yellow (`#FFF100`), inactive choices use a deeper yellow (`#DCB700`) and disabled choices stay gray.

The pre-game picker, menu captions, credits, Pause, Results, hints and toasts share this style. The renderer measures each line with the original `.LFT` advances and accent codes. It scales standard HD text and letter spacing together to 92% around the center of each line. The shared menu controller uses 104% for focused option descriptions and footer instructions. The renderer measures tooltips at this size before wrapping them to one or two lines, then sizes the blue band to each line. Long lines fit within 396 logical units for tooltips and 444 for footers. Columns, line spacing, button capsules, hit rectangles and reveal boundaries keep their original positions. Race menus use the zero extra spacing set by `rd_font_menu`. Editable lowercase letters and punctuation have separate cells from the retail accents. Missing shapes fall back to retail glyphs. With HD FONTS forced on and HD CHROME off, the final indexed wave pass saves the light level above the two coverage bits of the `RG8UI` texture. The menu shader uses that level to shade letters and sliders before it draws notices. Both HD settings work without a pack. Original Graphics bypasses both, including on wipe targets.

On both Car Select pages, each of the eleven 186×61 cards in `BILAR.PIC` already contains ACC, TURBO, SPEED and GRIP. When a beveled font is available and active, the renderer copies the selected card and fills each label area with the background color from the same row. It fits the scaled glyphs to 92% of the original area’s width and height, aligned to the right and centered vertically. The fit uses the visible glyph bounds on both axes so the scale applies once. The labels scale with the preview. The gauges and vehicle logos keep their original pixels. HD FONTS OFF and the bitmap fallback use the unmodified card. At the midpoint of a car change, the card and its labels shrink to zero together.

**Remaining Phase 2 work** covers HD rank badges and trophies. Their retail sprites remain in use.

### 5.3 True-Color 3D `.TEX` Overrides (`RgbaSceneRenderer`)

Because `GlIndexedPipeline` rasterizes 3D triangles into `GL_RG8UI` and performs per-pixel `.TAB`/`.SHD`/`transparency` LUT lookups, true-color HD `.TEX` pages cannot be blended inside `GL_RG8UI`. A clean hybrid switch preserves both parity and HD capability:

- **Default (zero HD `.TEX` overrides active for the current scene)**: Uses the existing **100% bit-exact `GL_RG8UI` `GlIndexedPipeline`** with zero behavioral or performance change.
- **HD 3D mode** applies when `cfg.hd_textures` is true and an active pack supplies a `.TEX` override for the scene. `GlRaceRenderer`, `HdMenuBackdrop` and `HdInGameMenuRenderer::render_menu_cars_3d_mapped` would use `RgbaSceneRenderer` with an `RGBA8` target and the following shared features.
  - Identical 64-bit Hor+ projection and frustum culling ([`lisa_projection.cpp`](../port/enhanced/src/lisa_projection.cpp)).
  - Identical `16,384`-bucket painter's order and [`TrackSeamStitcher`](../port/enhanced/include/rd/enhanced/track_seam_stitcher.hpp).
  - **Per-page hybrid binding**: overridden pages bind mipmapped, anisotropically filtered `RGBA8` textures (with optional sub-rect patch compositing at load time onto an upscaled page copy); un-overridden pages bind retail indexed pixels resolved through the live `256×1` palette texture (supporting partial HD texture packs seamlessly).
  - **Analytic LUT-to-RGB shading & blending**: `.TAB` Gouraud shading becomes RGB brightness modulation; `.SHD` / `transparency` opcodes (`7`, `8`, `18`, `19`, `20`, `22`, `23`) extend and reuse [`fit_lut_blend_table()`](../port/enhanced/include/rd/enhanced/lut_blend.hpp) via `glBlendFunc(GL_ONE, GL_SRC_ALPHA)` (and alpha-cutout discard); live rain darkening and lightning flashes apply as a global RGB color-grade uniform derived from palette delta.
- **`F1` / `R3` Classic toggle**: Unaffected — Classic mode always presents `ctx.primary_surface` directly via `GlFrameBlitter`.

---

## 6. Audio & Intro Video Overrides

### Soundtrack & SFX

- Both [`TocCdAudio`](../port/backends/headless/headless_backend.hpp) and [`SampleBanks`](../port/core/include/rd/core/audio/sample_banks.hpp) already load through `hal::IFileSystem` and `libsndfile`.
- Mounting `LayeredVfs` in Enhanced mode immediately enables:
  - Drop-in replacement of `music/track02..08.{flac,ogg,wav}` and `CARS/`/`LEVELS/` `.WAV`/`.PAT` SFX via a pack's `raw/` directory.
  - Semantic remapping via `pack.json` `"audio"` entries (decoding high-sample-rate `.WAV`/`.FLAC`/`.OGG` through `libsndfile` into `formats::SoundSampleData` without touching `port/core/`).

### HD Intro Clips (`IGN1.CDP` … `IGN3_3.CDP`)

Add an `IIntroClipSource` hook checked by `EnhancedRunner` while `ctx.intro.elapsed > 0.0` (completely bypassed when `classic_graphics` is active):

- **Zero-dependency default backend**: `PngSequenceIntroSource` — reads numbered `RGBA8` PNG frames from the pack directory (`frame_0000.png`, …) with a small ring buffer of decoded frames.
- **Optional future codec backend**: `IIntroClipSource` keeps a clean seam for adding a lightweight video decoder (e.g., `pl_mpeg`, `libtheora`, or `dav1d`) later without coupling the core asset layer to any codec library.
- **Exact `rd_core` synchronization**: Frame selection tracks `ctx.intro.clip` and `ctx.intro.frame`, while `rd_core` continues to own skip inputs, audio playback, white/black palette fades (`rd_menu_fade`), and transition into the Main Menu.

---

## 7. Additive Gameplay Content (Custom Tracks & Custom Cars)

Building on [`track_architecture_and_editor.md`](track_architecture_and_editor.md) and [`EnhancedSave::custom_content()`](../port/enhanced/include/rd/enhanced/enhanced_save.hpp):

### Tier A — Zero-Core-Touch Single-Slot Mounting (Phases 6a)

- Packs declare `"tracks"` (compiled `.MSH`/`.PLC`/`.SRF`/`.TRI`/`.POS`/`.TEX`/`.COL`/`.TAB`/`.SHD`/`.PAN`/`.PIC` + `base_theme: 0..6` + `track.json`) and `"cars"` (`.MSH`/`.TEX` + handling metadata + `car.json`).
- Enhanced Edition mounts the selected custom track on demand into a retail slot through `LayeredVfs` while keeping all vanilla constraints (`≤ 51,200 × 51,200` world box, `Y ≤ 1,800`, `≤ 500–550` `.PLC` objects for unmodified `rd_core` safety).
- Leaderboard times, unlocks, and 32-bit ghost recordings persist strictly under `<profile>/enhanced_save.json` (`"custom_content"`) and `<profile>/enhanced_ghosts/` — `IGN_WIN.BTZ` stays byte-identical.

### Tier B — Expanded Roster Beyond 7 Tracks / 11 Cars (Future Optional Core Extension)

Adding *simultaneous* new tracks beyond index `6` or new cars beyond `11` requires parameterizing the hardcoded 1997 boundaries documented in [`track_architecture_and_editor.md`](track_architecture_and_editor.md#hardcoded-constants-to-parameterize):

- Track roster & bounds: `track_index < 7`, `names[7]`, wall-limit `limits[7]`, per-track weather/AI tables, `kTrackBg[7]`, `g_TrackFlybyCameras[7]`.
- Spatial & geometry caps: `51,200` world box / `+25,600` shift, `Y > 1800` reset ceiling, `1,500` object/road-section cap.
- Vehicle roster: hardcoded 11-car arrays in `CARS.MSH` / `MENUCAR.MSH`, `car_map`, and `rd_menu_image(0, car_id)`.

Any future expansion must be gated behind an explicit opt-in Enhanced config struct defaulting to exact 1997 values (`world_size = 51200, world_offset = 25600, max_objects = 1500, max_height = 1800`) so **Play Original** remains bit-exact.

---

## 8. Authoring Tooling, Asset Exporter & Hot-Reload (`port/mod_tools/`)

1. **Retail Template Exporter (`racing_dynamite_tools --export-assets OUT_DIR`)**:
   - Reads the user's extracted retail files via `PosixCaseInsensitiveVfs` and exports every UI sprite, sliced banner/card/icon, HUD tier-2 sheet/rect, road sign tile, podium banner, trophy, loading screen, `.LFT` glyph sheet, and `.TEX` page as cleanly named `RGBA8` PNGs (with transparent alpha from palette index `0`), alongside a pre-populated `pack.json` skeleton matching Section 4's Asset IDs.
   - Artists and AI/pixel-art upscalers can drop in `2×`/`4×`/`8×` replacements without decoding `.PIC`, `.LFT`, or packed byte offsets.
   - Exported retail PNGs are generated locally by the user and **never** committed to Git.
2. **In-Game Pack Manager (`F2` Enhanced Settings → Asset Packs)**:
   - Enables/disables and reorders discovered packs (saving `"enabled_packs"` atomically to `<profile>/enhanced.json`).
   - Adds **HD Textures** alongside the existing **HD CHROME** and **HD FONTS** settings.
3. **Mod Tools Inspector (`racing_dynamite_tools` — `AssetPackInspectorTool : IModTool`)**:
   - Lists every registered Asset ID, shows the winning pack (or `retail fallback`), dimensions, and override format.
   - Displays live `RGBA8` texture previews and `pack.json` validation warnings.
   - Provides a one-click **Reload Packs** button (`GpuAssetCache::invalidate_all()`) for instant artist iteration without restarting the app.

---

## 9. Phased Implementation Roadmap & Verification Gates

| Phase | Scope | Verification Gate |
| :--- | :--- | :--- |
| **Phase 1** | `rd_assets_core`: `IPackSource` (`FolderPackSource`), `PackManager`, `pack.json` parser/validator, `LayeredVfs`, semantic `AssetRegistry`, PNG decoder, and `--export-assets` template exporter. Dual CMake + Ninja wiring. | `rd_assets_tests` passes in `build-san` & `build-rel` (priority stacking, partial fallback, path-traversal rejection, `LayeredVfs`, exporter round-trip); `git diff port/core/ decomp/` empty. |
| **Phase 2** | **Implemented** shared SDF bands, analytical corners and iris, beveled FreeType text, live HD CHROME and HD FONTS settings and Original Graphics bypass. **Remaining** HD badges and trophies. | `rd_ui_gl_tests` checks 1080p, 1440p and 4K rendering and GL cleanup. `rd_enhanced_tests` checks persistence and live changes. `rd_enhanced_gl_tests` checks glyphs, both render paths, blackout, notices, Pause confirmations and Results reveal. Run Release and ASan/UBSan builds. |
| **Phase 3** | `GpuAssetCache` + `HdOverlayPass` wired into `HdInGameMenuRenderer`, `GlRaceRenderer::draw_hud_viewport`, and `EnhancedRunner` loading screens (with wave/iris masking). | Partial-pack override + fallback GL tests, iris-wipe clipping check, and `F1`/`R3` instant bypass test (`run_instant_classic_toggle_check`). |
| **Phase 4** | Audio overrides (`LayeredVfs` + `pack.json` `"audio"` via `libsndfile`) and `IIntroClipSource` (`PngSequenceIntroSource` synced to `ctx.intro.clip`/`frame` & `rd_menu_fade`). | Audio bank/music override tests and synthetic frame-sequence intro sync/skip tests pass in `build-san` & `build-rel`. |
| **Phase 5** | `RgbaSceneRenderer` opt-in 3D `RGBA8` pipeline supporting whole-page and sub-rect `.TEX` overrides across `MENUCAR.TEX`, `TEST.PFM`, and race tracks (hybrid per-page fallback + `fit_lut_blend_table` shading). | Partial HD `.TEX` fallback GL test across `1080p`/`1440p`/`4K`, zero-override bit-exact `GL_RG8UI` parity unchanged, and recorded `rd_enhanced_gl_tests --bench` frame-time check. |
| **Phase 6** | Additive Tier A custom track/car mounting (`enhanced_save.json` + `enhanced_ghosts/` isolation), `F2` **Asset Packs** submenu, and `racing_dynamite_tools` **Asset Pack Inspector** with live hot-reload. | Custom track mount test confirms `IGN_WIN.BTZ` remains byte-identical; hot-reload runs leak-free under ASan/UBSan; full CTest suite + `pre-commit` pass. |

---

## 10. Recorded Pitfalls & Architectural Invariants

1. **Zero-core-touch & `F1`/`R3` instant Classic bypass**: Never mutate `ctx.primary_surface`, `ctx.menu_graphics`, `ctx.world`, or `IGN_WIN.BTZ` when resolving or rendering HD overrides. When `classic_graphics` is enabled, bypass `AssetRegistry`, `ProceduralChromeRenderer`, `HdOverlayPass`, `RgbaSceneRenderer`, and `IIntroClipSource` completely.
2. **4-pass GL 3.3 Core state hygiene**: Every pass boundary (including post-resolve menu chrome) must explicitly restore `BindFramebuffer(0)`, viewport, `GL_SCISSOR_TEST`, `GL_DEPTH_TEST`, `GL_BLEND`, VAO `0`, and `GL_TEXTURE0` with texture 2D unbound.
3. **Resolution-independent logical coordinates** – Controller pages use `480×360` square-pixel units. Other callers pass their scene rectangle and logical dimensions to `render_layers`. Keep retail page geometry and race overlays aligned with their source viewport.
4. **Preserve dynamic lighting & transition effects**: Weather darkening, lightning flashes, `MENU.TAB` translucency, and circle/iris wave wipes must be passed as uniforms/masks to `HdOverlayPass` and `RgbaSceneRenderer` so HD assets integrate naturally rather than looking pasted over the scene.
5. **Security & path-traversal validation in `pack.json`**: Reject absolute paths, `..` traversal components, and symlinks escaping a pack or profile root (matching [`profile.hpp`](../port/apps/racing_dynamite/profile.hpp) conventions). Enforce bounded PNG dimensions (e.g., `<= 8192×8192`) and bounded file sizes before allocation.
6. **Dual build wiring & storage hygiene**: Register all new sources, libraries, and tests in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py). Keep exported retail PNGs, user packs, and large binary assets out of Git to honor the workspace storage discipline.
