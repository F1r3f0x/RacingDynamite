# Asset Pack, HD Override & Mod Content Architecture

The Enhanced Edition loads optional presentation assets by semantic ID. Phases 1–7 (plus 3Dfx `.TFX` patch composition) are complete: 128 menu, results, trophy, loading, and in-race HUD images, 12 custom menu/UI/HUD fonts (`font.menu.*`, `font.ui.*`, `font.hud.*`), 164 3D `.TEX` texture pages, 7 music tracks, 131 SFX samples, 6 intro video clips, and isolated custom track/car sessions. The tools executable exports all supported retail categories, beveled HD font glyph sheets, and 11 standalone car templates, and `tools/export_beveled_ttf.py` builds installable `.ttf` fonts from the glyph sheets. Procedural menu chrome and beveled fonts also work without packs.

**Play Original** never opens a pack. A graphics switch changes the presentation of the current game. It cannot undo data loaded into a running simulation. Keep all presentation overrides outside the engine file system. Custom tracks and cars require an isolated session in Phase 7. Phases 1–6 keep `port/core/` and `decomp/` unchanged.

---

## 1. Overview, Goals & Design Principles

### In-Scope Asset Categories

1. **2D UI, Menus, HUD, Loading Screens & Fonts** — High-resolution `RGBA8` PNG sprites and sheets (`IGN_LOGO`, car banners, track cards, flags, lobby icons, badges, trophies, HUD dials/gears/signs/start lights, track loading backdrops) plus `.TTF`/`.OTF` fonts with styled metallic bevel rendering.
2. **Procedural HD Chrome** — Analytical GLSL signed-distance-field (SDF) replacements for `MENUBKG.DAT` stepped pill bands, `N_SYSGFX.PIC` quarter-circle rounded screen corners, and the `800×405` `Game_InitViewGradientTable` wave transition table — crisp at any resolution without upscaling bitmaps.
3. **3D Textures (`.TEX` Overrides)** — True-color `RGBA8` page and sub-rect overrides for `MENUCAR.TEX`, `TEST.PFM` menu backdrop banks (`BALTAZAR/DATA/TEXTURES/*.TEX`), race vehicle sheets (`CARS/CARS.TEX`), shared effects (`GENERAL/*.TEX`), and circuit texture banks (`LEVELS/<TRACK>/<TRACK>.TEX`).
4. **Audio & Intro Videos** — `.WAV`/`.FLAC`/`.OGG` SFX and soundtrack overrides decoded by separate music and sample adapters, plus HD intro clip overrides replacing the six `320×200` `IGN*.CDP` animations while keeping `rd_core` timing, skip inputs, SFX, and fades synchronized.
5. **Additive Gameplay Content** — New custom tracks and custom cars declared through the same `pack.json` manifest, storing records and ghosts in `<profile>/enhanced_save.json` (`"custom_content"`) and `<profile>/enhanced_ghosts/` without modifying `IGN_WIN.BTZ`.

### Core Architectural Invariants

- **Read-only retail installation**: Extracted retail game files (`launcher.json` `assets_dir`) are never modified, overwritten, or repackaged.
- **Unified pack format**: Both **built-in / bundled packs** (`<app>/packs/`) and **user / community mod packs** (`<profile>/packs/`) share the exact same `pack.json` manifest format, validation rules, and layered priority resolution.
- **Per-asset fallback**: A partial pack that overrides only one logo, one road-sign sheet, or one track texture page seamlessly falls back to retail assets for every other Asset ID.
- Keep `rd_assets_core` free of SDL and OpenGL. Link `libpng` and `nlohmann_json` explicitly in both build systems.
- In Original Graphics use the indexed software surface. Apply pack images only on the Enhanced side of a wipe. The pre-game picker and launcher have no pack dependency at runtime.

---

## 2. Pack Distribution, Directory Layout & `pack.json` Manifest

### Discovery Roots & Resolution Precedence

1. Start with retail artwork. With an empty `enabled_packs` list, skip installed pack discovery.
2. Index immediate child directories of `<executable directory>/packs/` and `<profile>/packs/` by their case-sensitive manifest IDs. A valid profile copy has precedence over an application copy of the same ID. Within one root, later directory names in byte order have precedence. Report duplicates within a root.
3. Apply `enabled_packs` in the saved order, lowest to highest. This order also applies across roots. A manifest's `priority` cannot change it. Missing IDs produce a warning. An installed pack is never enabled just because it exists.
4. Apply each `--pack DIR` in argument order. Each path names a pack directory directly. These session overrides work without a profile and are never written to `enhanced.json`.
5. The last valid replacement wins **per asset**. Missing, unreadable, unsupported or malformed entries leave the previous valid image in effect. With no valid candidate, use the same indexed retail path as a launch without packs. Later phases must resolve explicit IDs before sheet or wildcard entries within a pack.

### Active menu pack format

Place this `pack.json` beside a `ui/` directory containing your PNG.

```json
{
  "schema_version": 1,
  "id": "studio_logo",
  "overrides": {
    "ui.logo": { "path": "ui/logo.png", "logical_size": [173, 57] },
    "ui.car_banner.4": { "path": "ui/car_banner.4.png" },
    "ui.track_card.0": { "path": "ui/track_card.0.png" }
  }
}
```

- Require schema version 1 and an ID of 1–64 ASCII letters, digits, dots, underscores or hyphens. Exclude `.` and `..`. Use a relative path with forward slashes. Open regular files only. Reject absolute paths, empty path components, `.` and `..` components, backslashes, colons, embedded NULs and symbolic links in a pack.
- Limit the manifest to 256 KiB and 32 levels of nesting. Limit each PNG to 32 MiB on disk, 8192 pixels per dimension and 16,777,216 pixels total. Check dimensions before allocating RGBA8 output.
- Limit the retained RGBA8 images to 128 MiB across the active stack. Process each pack in catalog order. Replacing an image releases its previous share of the budget. An over-budget image leaves the previous valid selection in effect.
- `logical_size` is optional and must match the [catalog](#41-menus--system-ui) if present. Actual pixel dimensions can differ. Use the original aspect ratio to avoid stretching.
- Use explicit IDs and a `path` object for each sprite. Unknown IDs do not trigger file reads. Pack data cannot change player settings. In-game pack changes reload live via **F2 → ASSET PACKS → RELOAD PACKS** (custom track/car session changes apply when returning to the menu). The F2 reset preserves the selected list of packs.

### Pack Directory Layout

The reader supports plain directories. This layout reserves directories for later phases. A future archive source must enforce the same input limits.

```text
<pack_root>/
├── pack.json              # Required manifest (schema_version = 1)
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

### Proposed extended `pack.json` example

```json
{
  "schema_version": 1,
  "id": "example_hd_pack",
  "name": "Example HD Remaster Pack",
  "version": "1.0.0",
  "author": "Author Name",
  "description": "High-resolution UI, HUD, textures, audio, and custom content example.",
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
    "loading.track.0": { "path": "loading/canada.png" },
    "font.menu.red_lite": {
      "path": "fonts/eurostile_bold.ttf",
      "bevel": {
        "face": [255, 241, 0],
        "shine": [255, 255, 200],
        "shade": [140, 80, 0]
      }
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
    "audio.music.track.02": "audio/music/track02.flac",
    "audio.sfx.cars.cooper.00_a": "audio/sfx/cooper_idle_hq.wav"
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

[`EnhancedConfig`](../port/enhanced/include/rd/enhanced/enhanced_config.hpp) reads and writes `enabled_packs`, `procedural_chrome`, `hd_textures`, `hd_fonts`, `track_overrides`, and `car_overrides` in schema version 1. Missing keys use the defaults below. Unrecognized font modes also select `auto`.

```json
{
  "enabled_packs": ["studio_logo", "example_hd_pack"],
  "procedural_chrome": true,
  "hd_textures": true,
  "hd_fonts": "auto"
}
```

| Field | Values | Default | Behavior |
| :--- | :--- | :--- | :--- |
| `"enabled_packs"` | `string[]` (pack IDs, lowest → highest priority) | `[]` | Controls active packs and explicit override order. |
| `"procedural_chrome"` | `bool` | `true` | Live **Enhanced Settings → GRAPHICS → HD CHROME** switch for menu and race capsules, hints, toasts, rounded corners and the iris. Works without a pack. |
| `"hd_textures"` | `bool` | `true` | Enables the `RgbaSceneRenderer` path whenever active packs supply `RGBA8` `.TEX` overrides for the current scene. |
| `"hd_fonts"` | `"auto"` \| `"lft"` \| `"beveled_ttf"` | `"auto"` | Live **GRAPHICS → HD FONTS** choice. AUTO follows HD CHROME. OFF selects `.LFT` bitmaps. ON requests beveled FreeType text regardless of chrome. |

---

## 3. Presentation assets and gameplay data

```mermaid
flowchart TD
    PACKS["Ordered directories"] --> REG["AssetRegistry in rd_assets_core"]
    REG --> MENU["Enhanced menu and HUD artwork"]
    REG --> MEDIA["Audio, intro video and 3D .TEX adapters"]
    REG --> CUSTOM["CustomSessionManager (Phase 7)"]
    RETAIL["Read-only retail files"] --> CORE["Engine"]
    CORE --> CLASSIC["Indexed software surface"]
    CORE --> MENU
    CLASSIC --> SWITCH["F1 or R3 presentation switch"]
    MENU --> SWITCH
```

The Enhanced runner reads the profile and command-line options before the first menu draw. Its registry owns decoded images until upload. Each image uses its own texture. Upload once per session with premultiplied alpha and mipmaps. If the GPU cannot accept the selected image, log a warning and keep the retail sprite. A renderer can use a replacement without modifying `ctx.menu_graphics` or `ctx.primary_surface`. Play Original never constructs a pack registry.

Reserve `LayeredVfs` for a future explicitly selected custom-content session. Allow only validated files in the chosen slot. A general `raw/` directory must never shadow retail files. Provide case-insensitive lookup, deterministic directory entries with correct file types, bounded size queries and reads, and no writes. Keep save and texture-cache paths separate. Create the session before the first affected engine load. Return to retail by discarding the session and reloading retail state.

### Module & Build-Target Map

All new libraries, executables, and tests are registered in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py) (compiling third-party headers with `-isystem` where applicable):

| Module / Directory | Target | Dependencies | Responsibility |
| :--- | :--- | :--- | :--- |
| `port/assets/` | `rd_assets_core` | `rd_core`, `nlohmann_json`, `libpng` | Folder discovery, bounded validation, ordered resolution, PNG decoding and menu export. |
| `port/enhanced/` | `rd_enhanced` | `rd_core`, `rd_ui_core` | Headless configuration and profile persistence. |
| `port/enhanced/` | `rd_enhanced_sdl` | `rd_enhanced`, `rd_assets_core`, `rd_ui_gl`, SDL3 | Load the registry and render menu artwork. Keep GPU resources on the rendering thread. |
| `port/ui/` | `rd_ui_gl` | SDL3, OpenGL, FreeType | Shared menu layers, chrome, fonts and transitions. No pack discovery. |
| `port/tests/` | `rd_assets_tests` | `rd_assets_core`, `rd_backend_headless`, libpng | Generated packs, decoding, validation, order, fallback and export round trips without a display. |
| `port/tests/` | `rd_enhanced_tests`, `rd_enhanced_gl_tests` | Enhanced libraries | Settings persistence and rendered menu checks. |

The tools executable dispatches `--export-assets` before creating ImGui, a profile or a GL context. The shared [image catalog](../port/assets/src/menu_images.hpp) supplies logical dimensions and source rectangles for the registry and exporter.

---

## 4. Semantic asset catalog

Every visual, font, texture, audio, and video asset inventoried from the retail disc receives a stable semantic Asset ID. Retail dimensions reflect the original files inspected from `IGN_WIN.EXE` assets (see [`formats/pic.md`](formats/pic.md), [`formats/menubkg_dat.md`](formats/menubkg_dat.md), [`formats/lft.md`](formats/lft.md), [`formats/cdp.md`](formats/cdp.md), and [`formats/tex_tab.md`](formats/tex_tab.md)).

### 4.1 Menus & System UI

The first eleven rows (plus `loading.track.{0..6}` in Section 4.2 and all 66 HUD & trophy entries in Section 4.3 — 128 images total) are active for override and export. `ui.corner.*` and `ui.panel_bands` are replaced analytically by procedural SDF chrome. The flag index identifies a sprite in the sheet. Use indices 0–5 for dim flags and 6–11 for selected flags. The game decides which flags are visible.

| Semantic Asset ID | Retail Source File | Original Dimensions | Where Used |
| :--- | :--- | :--- | :--- |
| `ui.logo` | `BALTAZAR/DATA/IGN_LOGO.PIC` | `173×57` | Main/in-game menu header logo |
| `ui.flag.{0..11}` | `BALTAZAR/DATA/FLAGGOR.PIC` | `61×53` ea. (`61×636` sheet) | Language selection screen (page `24`) |
| `ui.car_banner.{0..10}` | `BALTAZAR/DATA/BILAR.PIC` | `186×61` per car (`rd_menu_image(0, id)`) | Car selection banners (pages `16`/`17`) |
| `ui.track_card.{0..6}` | `BALTAZAR/DATA/TRK_SPR.PIC` | `115×99` per slot (`rd_menu_image(1, slot)`) | Track selection cards (page `15`) |
| `ui.car_select_frame` | `BALTAZAR/DATA/CAR_SEL.PIC` | `255×74` | Car selection foreground frame |
| `ui.lobby_car.{0..11}` | `N_SYSGFX.PIC` (`0x34e`, 4×3 grid) | `51×44` ea. | Multiplayer lobby and Race Results car icons |
| `ui.credit_logo.{0..1}` | `N_SYSGFX.PIC` (`0xfb4e`, `0x1354e`) | `253×58`, `126×106` | Idle credits screen logos |
| `ui.loading_emblem` | `N_SYSGFX.PIC` (`0xc1e7`) | `61×58` | Track loading screen emblem |
| `ui.rank_badge.{0..5}` | `N_SYSGFX.PIC` (`x=227, y=80+24*i`) | `29×24` ea. | Race results rank badges (`1st`–`6th`) |
| `ui.credit_icon` | `N_SYSGFX.PIC` (`x=204, y=0`) | `28×25` | Championship credit / continue icon (Retry & Pause) |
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
| `hud.sign.{0..15}` | `H_SIGNS.PIC` (4×4 grid) | `56×56` each, top-left `224×224` of the `256×256` high-tier sheet | Turn, jump, fork & wrong-way road signs |
| `hud.podium_banner.{0..2}` | `N_SYSG_2.PIC` (`999`, `0x567e`, `0x56d7`) | `89×84` ea. (`242×172` sheet) | In-race 1st / 2nd / 3rd finish banners |
| `hud.trophy.{0..3}.{0..2}` | `POKAL.PIC` (4 leagues × 3 places) | `61×93` to `69×136` ea. (`207×426` sheet) | Championship podium & award trophies |
| `hud.pursue.bar`, `hud.pursue.leader`, `hud.pursue.car.{0..11}` | `H_PAN2.PIC` (`7×300`), `N_PANGFX.PIC` (`17×12`, `12×17`) | `7×300`, `17×12`, `12×17` | Pursue mode progress bar, leader marker & racer icons |

### 4.4 Fonts

All 12 semantic font IDs (`font.menu.{red_lite,red_dark,red_grey,blue_lite,blue_dark,blue_grey}`, `font.ui.{small,mini,result}`, and `font.hud.{pos,speed,yellow}`) are active for `.TTF`/`.OTF` overrides with optional `"bevel": {"face": [r,g,b], "shine": [r,g,b], "shade": [r,g,b]}` color overrides.

| Semantic Asset ID | Retail Source File | Original Height | Override Options |
| :--- | :--- | :--- | :--- |
| `font.menu.{red_lite,red_dark,red_grey}` | `BALTAZAR/DATA/RED_*.LFT` | `15 px` | Active: `.TTF`/`.OTF` + optional metallic bevel RGB style |
| `font.menu.{blue_lite,blue_dark,blue_grey}` | `BALTAZAR/DATA/BLUE*.LFT` | `15 px` | Active: `.TTF`/`.OTF` + optional metallic bevel RGB style |
| `font.ui.{small,mini,result}` | `FONTS/{SMALL,MINI,RESULT}.LFT` | `12 / 8 / 10 px` | Active: `.TTF`/`.OTF` + optional metallic bevel RGB style |
| `font.hud.{pos,speed,yellow}` | `FONTS/{POS,SPEED,YELLOW}_H.LFT` | `66 / 29 / 24 px` | Active: `.TTF`/`.OTF` + optional metallic bevel RGB style |

### 4.5 3D Texture Banks

Both **whole-page overrides** (drop-in `1024×1024` / `2048×2048` PNG replacing a `256×256` page) and **sub-rect UV overrides** (`uv_rect: [x, y, w, h]` in original `256×256` coordinates, up to **64 patches per page**) are supported so artists can replace individual textures without manually repacking entire sheets:

| Semantic Asset ID Pattern | Retail Source File | Page Count (`256×256`) | Used By |
| :--- | :--- | :--- | :--- |
| `tex.menucar.page.{0..6}` | `BALTAZAR/DATA/MENUCAR.TEX` | 7 | 3D car previews (`MENUCAR.MSH`) |
| `tex.menu_bg.<bank>.page.{i}` | `BALTAZAR/DATA/TEXTURES/<BANK>.TEX` | 29 total (`CANADA` 16, `CARS` 7, 6 general 1 each) | HD `TEST.PFM` moving menu backdrop |
| `tex.cars.page.{0..6}` | `CARS/CARS.TEX` | 7 | In-race vehicle bodies & wheels |
| `tex.general.<bank>` | `GENERAL/<BANK>.TEX` | 6 (1 page each: `BOOM`, `DARKSMOK`, `DIVSPR`, `EXSMOKE`, `LIGHT`, `SMOKE`) | Explosions, smoke, dust, lights, flares |
| `tex.track.<name>.page.{0..N}` | `LEVELS/<TRACK>/<TRACK>.TEX` | 115 total across 7 tracks | Circuit terrain, roads, scenery, animated groups |

### 4.6 Audio & Intro Videos

| Semantic Asset ID Pattern | Retail Source File | Format | Override Mechanism |
| :--- | :--- | :--- | :--- |
| `audio.music.track.{02..08}` | `music/track02..08.flac` (from CD/GOG) | Red Book audio | Active: `TocCdAudio` single-source override (explicit `--music-dir`/TOC remains authoritative) |
| `audio.sfx.<bank>.<name>` | `CARS/*/SOUND/*`, `LEVELS/*/SOUND/*`, menu banks (131 files) | `.WAV` / `.PAT` / `.XI` PCM | Active: `libsndfile` → 8-bit mono RIFF `.WAV` via `AudioOverrideVfs` |
| `video.intro.{ign1,ign2,ign3_0,ign3_1,ign3_2,ign3_3}` | `BALTAZAR/DATA/IGN*.CDP` (522 total frames) | `320×200` 8-bit RLE | Active: `IIntroClipSource` / `PngSequenceIntroSource` (`frame_{index:04d}.png`) |

---

## 5. Renderer Integration (Bridging `GL_RG8UI` Indexed ↔ `RGBA8` True-Color)

Because [`GlIndexedPipeline`](../port/ui/include/rd/ui/gl_indexed_pipeline.hpp) stores 8-bit palette indices in `GL_RG8UI` until `resolve()`, true-color HD `RGBA8` PNGs and anti-aliased fonts cannot pass through `GL_RG8UI` without losing color fidelity and smooth alpha edges. The integration handles all three rendering tiers cleanly while preserving the 4-pass GL state contract from [`ui_framework_plan.md`](ui_framework_plan.md#strict-4-pass-gl-state-contract).

### 5.1 Mixed indexed and RGBA layers

Preserve painter order, viewport clipping and transitions across both formats. Flattening all indexed layers and then drawing only replacements on top would let a replacement dial cover the needle. Sort or composite the **whole affected stack**, including indexed fallbacks.

- Allocate one RGBA8 target on the first replacement draw at each resolution. Blend premultiplied sprites in draw order. Mark each clipped quad in the low two bits of the indexed coverage channel with value 3. Keep the backdrop index unchanged. Later indexed draws replace the marker. Only pixels that still have the marker contribute to a subsequent RGBA blend or the final resolve. Apply indexed wave lighting to those pixels with bitmap chrome. Use the procedural iris when HD CHROME is on. The no-pack path requires no extra target.
- Use the same mapped coordinates and pivot for a replacement and its original. Select banners by mapped car ID and track cards by game slot. The seven track slots correspond to zero-based sheet rows `1, 2, 3, 6, 4, 0, 5`. During a change follow `preview_slot` and the core scale, including the zero-scale midpoint. Draw the car preview above its frame and keep lobby names above car images.
- Treat replacement banners as complete artwork with stat labels and gauges included. Generate HD stat labels only on the retail banner. A partial pack may therefore mix custom and retail banners without doubling labels.
- Draw each HUD viewport independently in the order background, dial, needle and turbo, hub and digits, then foreground overlays. Keep Pause and Results above the HUD. Verify a dial-only override with moving needles, split screen and bitmap pause panels.
- In loading screens, treat the opaque background and transparent loading emblem separately. Preserve loading progress and the current fallback when only one is supplied.
- Keep overlays within the appropriate wipe target. Restore the caller's framebuffer, viewport, scissor, blend, depth, texture and VAO state at pass boundaries.

### 5.2 Procedural HD Chrome (`ProceduralChromeRenderer`)

[`ProceduralChromeRenderer`](../port/ui/src/procedural_chrome.cpp) implements three GLSL 330 Core passes in `rd_ui_gl`. The pre-game edition picker enables them even when it uses the fallback backdrop and fonts. Enhanced Edition enables them when **HD CHROME** is on and Original Graphics is off. Switching HD CHROME off restores bitmap bands, corner sprites and indexed `kWaveFrag`. The switch leaves layout and hit rectangles unchanged.

1. **Bands** use the [retail cross-section](formats/menubkg_dat.md) as a reference. Each `MenuBandRow` gives a text span starting at `x + 13` and a center at `cell * 19 + offset + 12 + 7.5`. Each label and value has its own 22-unit-high capsule with round ends, a white/black/white rim, translucent crimson or cobalt fill and an offset shadow. The 19-unit row pitch lets the three-unit rims overlap. The shader uses the nearer capsule's distance at each pixel, so the ends stay round even on equal-width rows. Each column, banner and tooltip draws separately.
2. **Corners** use a rounded box over the backdrop or race viewport. A radius of one twelfth of the box height replaces the four `20×20` sprites. The edge fades to black through a soft inner shadow. During a race the radius is capped at the scaled HUD corner size to keep the timer legible.
3. **Iris** uses the existing transition progress. The vertical radius is `4 × progress × canvas height / 200` and the horizontal radius scales by `0.75 × canvas width / canvas height`. The outer 14% feathers to black. An active iris at progress ≤ 0.01 is fully black before notices. The shader needs no gradient texture.

In Enhanced Edition, [`GlUiRenderer`](../port/enhanced/src/gl_ui_renderer.cpp) owns one [`IgnitionMenuRenderer`](../port/ui/src/ignition_menu_renderer.cpp). Its `render_layers` method draws the requested layers into the resolved target in order. Bands come first, followed by foreground content, rounded corners, the iris and active notices. This also applies to offscreen wipe targets.

- **Controller pages** include Enhanced Settings, the network dialog and retail pages `0..23`. [`HdInGameMenuRenderer`](../port/enhanced/src/hd_in_game_menu_renderer.cpp) supplies the indexed scene and uses the same controller path for all 24 retail pages. The backdrop and showcase hooks finish before resolve. Replacement artwork uses the coverage marker described above. Captions and sliders follow the capsules. For bitmap glyphs, the foreground shader removes the matching retail band fill. Settings over a paused race omits the logo and corners.
- **Language Selection and idle credits** retain their `320×200` positions on a 4:3 canvas. `HdInGameMenuRenderer` draws the flags or credits artwork into the indexed scene. It submits credit rows, foreground text, corners, iris and notices to the shared renderer.
- **Race menus** use [`GlRaceRenderer`](../port/enhanced/src/gl_race_renderer.cpp) to supply Pause, quit and restart confirmations, Results and retry choices. The shared renderer places capsules below labels, icons and scores. It respects the row reveal in Results and draws the race corners and iris. The HUD retains its retail fonts, sprites and scale.
- **Hints and toasts** use Clay layout. `ClayGlRenderer` borrows the menu's chrome renderer for `ignition_pill` commands and multiplies the capsule opacity by the toast fade.

#### Beveled menu text

[`UiFontAtlas`](../port/ui/src/ui_font_atlas.cpp) searches Linux system font directories for a bold sans-serif face. The search prefers Liberation Sans Bold and also accepts DejaVu Sans Bold, Noto Sans Bold and Fira Sans Bold. [The glyph builder](../port/ui/src/beveled_font.cpp) fits FreeType outlines to the bitmap cells at six times their size. It uses the height of H for the cap height and its fitted width as the horizontal scale limit for capitals. This keeps the strokes of I, M and V consistent even in unusually wide `MINI.LFT` cells. Narrower cells still constrain the outline. FreeType strokes each outline in black. Two offset copies of the glyph mask put a thin highlight along the upper left edge and a shadow along the lower right edge. The renderer generates the atlas on first use, uploads it with mipmaps and releases the temporary pixels. The face stays a solid color. Focused choices use bright yellow (`#FFF100`), inactive choices use a deeper yellow (`#DCB700`) and disabled choices stay gray.

The pre-game picker, menu captions, credits, Pause, Results, hints and toasts share this style. The renderer measures each line with the original `.LFT` advances and accent codes. It scales standard HD text and letter spacing together to 92% around the center of each line. The shared menu controller uses 104% for focused option descriptions and footer instructions. The renderer measures tooltips at this size before wrapping them to one or two lines, then sizes the blue band to each line. Long lines fit within 396 logical units for tooltips and 444 for footers. Columns, line spacing, button capsules, hit rectangles and reveal boundaries keep their original positions. Race menus use the zero extra spacing set by `rd_font_menu`. Editable lowercase letters and punctuation have separate cells from the retail accents. Missing shapes fall back to retail glyphs. With HD FONTS forced on and HD CHROME off, the final indexed wave pass saves the light level above the two coverage bits of the `RG8UI` texture. The menu shader uses that level to shade letters and sliders before it draws notices. Both HD settings work without a pack. Original Graphics bypasses both, including on wipe targets.

For retail artwork on both Car Select pages, each of the eleven 186×61 cards in `BILAR.PIC` already contains ACC, TURBO, SPEED and GRIP. When a beveled font is available and active, the renderer copies the selected card and fills each label area with the background color from the same row. It fits the scaled glyphs to 92% of the original area’s width and height, aligned to the right and centered vertically. The fit uses the visible glyph bounds on both axes so the scale applies once. The labels scale with the preview. The gauges and vehicle logos keep their original pixels. HD FONTS OFF and the bitmap fallback use the unmodified card. At the midpoint of a car change, the card and its labels shrink to zero together.

Phase 3 now supports rank badges, credit icons, game-over banners, championship trophies, track loading screens and the loading emblem alongside the menu sprites.

### 5.3 True-Color 3D `.TEX` Overrides (`RgbaSceneRenderer`)

Because `GlIndexedPipeline` rasterizes 3D triangles into `GL_RG8UI` and performs per-pixel `.TAB`/`.SHD`/`transparency` LUT lookups, true-color HD `.TEX` pages cannot be blended inside `GL_RG8UI`. A clean hybrid switch preserves both parity and HD capability:

- **Default (zero HD `.TEX` overrides active for the current scene)**: Uses the existing **100% bit-exact `GL_RG8UI` `GlIndexedPipeline`** with zero behavioral or performance change.
- **HD 3D mode** applies when `cfg.hd_textures` is true and an active pack supplies a `.TEX` override for the scene. `GlRaceRenderer`, `HdMenuBackdrop` and `HdInGameMenuRenderer::render_menu_cars_3d_mapped` use hybrid `RGBA8` + `RG8UI` MRT rendering via `GlIndexedPipeline` and `GlTexturePageStore` (with per-track eviction, a 256 MiB GPU cache budget, and 3Dfx `.TFX` base-page coexistence) with the following shared features.
  - Identical 64-bit Hor+ projection and frustum culling ([`lisa_projection.cpp`](../port/enhanced/src/lisa_projection.cpp)).
  - Identical `16,384`-bucket painter's order and [`TrackSeamStitcher`](../port/enhanced/include/rd/enhanced/track_seam_stitcher.hpp).
  - **Per-page hybrid binding**: overridden pages bind mipmapped, anisotropically filtered `RGBA8` textures (with optional sub-rect patch compositing at load time onto an upscaled page copy); un-overridden pages bind retail indexed pixels resolved through the live `256×1` palette texture (supporting partial HD texture packs seamlessly).
  - Use each renderer's existing material `mode` and `lut_id`. Race opcodes 18 and 22 use cutouts, 19 and 23 use `.SHD`, and 8 uses `.PAN`. Menu cars use transparency for 19 and 23. Retain a source-index texture for the LUT row and coverage when the color image is RGBA. Use [the affine blend fit](../port/enhanced/include/rd/enhanced/lut_blend.hpp) only for compatible rows. Test opaque index zero, cutouts, shaded and translucent materials under weather and lightning.
- The Original side of an F1 or R3 switch uses the software surface via `GlUiRenderer::draw_indexed_4_3`.

---

## 6. Audio & Intro Video Overrides

### Soundtrack & SFX

[`TocCdAudio`](../port/backends/headless/cd_audio.cpp) probes and streams native paths with `sf_open`. Route both operations through the same selected track source. Resolve `audio.music.track.02` through `.08` per track and fall back to the configured music directory or TOC. Keep explicit music-source options authoritative. Confirm that selection, duration and playback agree after a failed override.

[Sample groups](../port/core/src/formats/audio_formats.cpp) enumerate `.WAV`, `.PAT`, `.XI` and `.RW8` files through the game file system. A separate Enhanced adapter must decode supported replacements with bounded sample counts and convert them to a supported representation before bank loading. Preserve rates, loops, bank order and sample IDs. Do not mount arbitrary raw files. Verify actual mixed samples and fallback for corrupt inputs. F1 changes graphics only.

### HD Intro Clips (`IGN1.CDP` … `IGN3_3.CDP`)

Add an `IIntroClipSource` hook checked by `EnhancedRunner` while `ctx.intro.elapsed > 0.0` (completely bypassed when `classic_graphics` is active):

- **Zero-dependency default backend**: `PngSequenceIntroSource` — reads numbered `RGBA8` PNG frames from the pack directory (`frame_0000.png`, …) with a small ring buffer of decoded frames.
- **Optional future codec backend**: `IIntroClipSource` keeps a clean seam for adding a lightweight video decoder (e.g., `pl_mpeg`, `libtheora`, or `dav1d`) later without coupling the core asset layer to any codec library.
- Follow the [core intro clock](../port/core/src/menu/intro.cpp). `frame` counts decoded frames across all clips. At a boundary `clip` already names the next clip while the last image of the previous clip remains visible. For positive counts map `frame - 1` through the cumulative clip lengths to a zero-based image. Keep the initial blank frame and the final same-tick menu handoff. Apply the equivalent palette fade to RGBA. Test both sides of every boundary, skipped frames and player skip. Do not advance a second video clock.

---

## 7. Additive Gameplay Content (Custom Tracks & Custom Cars)

Building on [`track_architecture_and_editor.md`](track_architecture_and_editor.md) and [`EnhancedSave::custom_content()`](../port/enhanced/include/rd/enhanced/enhanced_save.hpp):

### Tier A — Isolated single-slot sessions (Phase 7 — implemented)

- **Pack manifest & validation (`port/assets/src/custom_content.cpp`, `asset_registry.cpp`)**: `pack.json` accepts `"tracks"` and `"cars"` arrays (with optional `track.json` / `car.json` sidecars). Each custom track bundle (`.PLC`/`.MSH`/`.SRF`/`.TRI`/`.POS`) is read via symlink-safe `O_NOFOLLOW` regular-file checks (`<= 16 MiB` per file, `64 MiB` total custom budget) and validated on a local `TrackData` copy against theme `.TEX` page bounds, `<= 550` PLC objects, unsupported obstacle tags (`151`, `155..199`), `[-25600, 25599]` XZ world bounds, drivable road `Y <= 1800`, `build_road_sequence()`, `.POS`, `.TRI` / `build_splines()`, and `.SRF` `10201`-cell references. Each custom car bundle (`car.plc` + `car.msh`, optional `menucar.plc` + `menucar.msh`) is validated for 5 parts (`0..4` or `slot*10 + 0..4`), the `520`-DWORD wheel buffer limit (`2 + 3*V + 11*P <= 520`), and `7`-page car texture bounds.
- **11-car bank assembly (`assemble_custom_car_banks` in `port/enhanced/src/custom_session.cpp`)**: Rebuilds the shared 55-object `CARS.PLC`/`CARS.MSH` (and optional 11-object `MENUCAR.PLC`/`MENUCAR.MSH`) in memory from read-only retail banks, substituting only overridden slots while preserving all unaffected retail cars verbatim and keeping compiled base handling.
- **Isolated sessions (`CustomSessionManager` + `TrackOverlayVfs`)**: Entering, switching, or leaving a custom session performs a clean `Engine::shutdown()` / `Engine::init()` reload so in-memory `best_trials_` and `MENUCAR` previews never bleed across Retail or different packs sharing a slot. Live progress, unlocks, best times, Time Trial `.GST` ghosts, and Reset Records/Ghosts (`callback == 4/5`) route exclusively to `<profile>/enhanced_save.json` (`"custom_content"`) and `<profile>/enhanced_ghosts/` keyed by `<pack_id>:<id>@<version>` + slot, while `<profile>/IGN_WIN.BTZ` and `<profile>/GHOSTS/*.GST` remain byte-identical. Custom sessions stay active in single-player Time Trial and `F1`/`R3` Original Graphics, and are bypassed only for LAN multiplayer and CLI `--race-ghost`.
- **Slot management UI**: `F2 → CUSTOM TRACKS` selects profile or pack tracks per slot (`0..6`), with `CUSTOM CARS` at row 9 selecting pack cars per slot (`0..10`) and saving `track_overrides` / `car_overrides` (including `@retail` to suppress pack auto-mount) in `enhanced.json`.
- [Ghost capture](../port/core/include/rd/core/formats/ghost_capture.h) currently records 16-bit poses. Defer 32-bit recording until a full-precision capture path and versioned format exist. Widening a stored value cannot recover missing precision.

### Tier B — Expanded Roster Beyond 7 Tracks / 11 Cars (Future Optional Core Extension)

Adding *simultaneous* new tracks beyond index `6` or new cars beyond `11` requires parameterizing the hardcoded 1997 boundaries documented in [`track_architecture_and_editor.md`](track_architecture_and_editor.md#hardcoded-constants-to-parameterize):

- Track roster & bounds: `track_index < 7`, `names[7]`, wall-limit `limits[7]`, per-track weather/AI tables, `kTrackBg[7]`, `g_TrackFlybyCameras[7]`.
- Spatial & geometry caps: `51,200` world box / `+25,600` shift, `Y > 1800` reset ceiling, `1,500` object/road-section cap.
- Vehicle roster: hardcoded 11-car arrays in `CARS.MSH` / `MENUCAR.MSH`, `car_map`, and `rd_menu_image(0, car_id)`.

Any future expansion must be gated behind an explicit opt-in Enhanced config struct defaulting to exact 1997 values (`world_size = 51200, world_offset = 25600, max_objects = 1500, max_height = 1800`) so **Play Original** remains bit-exact.

---

## 8. Menu exporter and planned authoring tools

Run `racing_dynamite_tools --assets build/port-assets --export-assets build/menu-pack` from the checkout. Choose a new directory outside the installation's `data/` tree. The exporter reads `MENU.COL`, `POKAL.PIC`, six menu/system sheets, five HUD sheets (`H_PAN1.PIC`, `H_PAN2.PIC`, `N_PANGFX.PIC`, `H_SIGNS.PIC`, `N_SYSG_2.PIC`), and the seven track `.COL`/`.PIC` pairs, writing 128 PNGs into `ui/`, `hud/` and `loading/` plus a schema-1 manifest with ID `retail_menu`. Palette index zero is transparent for `ui/` and `hud/` sprites and opaque (`alpha = 255`) for `loading/track.{0..6}.png`. It publishes the whole directory only after all writes succeed. An existing directory is never overwritten. Start Enhanced with `--pack build/menu-pack` to preview the result. Give edited packs their own IDs.

For standalone beveled HD fonts, run `racing_dynamite_tools --assets build/port-assets --export-font-sheet NEW_DIR` (headless contact sheets, per-glyph RGBA PNGs, and `metrics.json`) or `python3 tools/export_beveled_ttf.py --out-dir build/ignition-fonts [--all-styles] [--keep-sheets]` to build installable `IgnitionHD-Beveled.ttf` (color `CBDT`/`CBLC` with monochrome `glyf` fallback) and `IgnitionHD-Mono.ttf` (vector outlines with Ignition retail proportions). Keep generated fonts outside Git.

For Phase 5 audio and intro video templates, run `racing_dynamite_tools --assets build/port-assets --export-media build/media-pack`. It atomically publishes 131 canonical 8-bit mono RIFF `.WAV` files under `audio/sfx/` (preserving sample rate and standard inclusive RIFF `smpl` `dwEnd` loop points plus explicit `loop_start`/`loop_end` entries for sub-range loops), 522 opaque `320×200` `RGBA8` PNG frames under `video/<clip>/` decoded from `IGN1.CDP`…`IGN3_3.CDP`, and a schema-1 `pack.json` with ID `retail_media`. Existing directories and paths inside `data/` are rejected.

For Phase 6 3D texture templates, run `racing_dynamite_tools --assets build/port-assets --export-textures build/tex-pack`. It atomically publishes all 164 retail `.TEX` pages (`tex.menucar.page.{0..6}`, `tex.menu_bg.*`, `tex.cars.page.{0..6}`, `tex.general.*`, and `tex.track.*`) as opaque `256×256` `RGBA8` PNGs under `textures/` alongside a schema-1 `pack.json` with ID `retail_textures`. Existing directories and paths inside `data/` are rejected.

For Phase 7 custom car templates, run `racing_dynamite_tools --assets build/port-assets --export-cars build/car-pack`. It atomically slices all 11 retail cars (`0..10`) from `CARS.PLC`/`CARS.MSH` and `MENUCAR.PLC`/`MENUCAR.MSH` into standalone bundles (`cars/car_<00..10>_<slug>/{car.plc, car.msh, menucar.plc, menucar.msh, car.json}`) alongside a schema-1 `pack.json` with ID `retail_cars`. Existing directories and paths inside `data/` are rejected.

Implemented authoring tools:

1. **Additional export categories**
   - Read retail files through `PosixCaseInsensitiveVfs`. Export per-asset PNGs and a matching manifest. Use the active HUD source rectangles for the 16 high-tier signs. Tile 15 starts at (168, 168) and measures 56 by 56. A complete 4 by 4 grid covers 224 by 224 pixels.
   - Choose the palette and alpha rule for each use. Keep index zero opaque on loading screens and opaque texture draws. Discard it only for cutouts. Preserve the source index or a separate mask when a page has several uses. Test a round trip for each material type.
   - Artists and AI/pixel-art upscalers can drop in `2×`/`4×`/`8×` replacements without decoding `.PIC`, `.LFT`, or packed byte offsets.
   - Exported retail PNGs are generated locally by the user and **never** committed to Git.
2. **In-Game Pack Manager (`F2` Enhanced Settings → Asset Packs)** *(implemented)*:
   - Discovers valid packs across application and profile `packs/` directories (`discover_packs`), enables/disables and reorders them (`Enter` to toggle, `Left`/`Right` to reorder, later wins), and saves `"enabled_packs"` atomically to `<profile>/enhanced.json`.
   - Provides live **Reload Packs** via atomic frame-boundary staging (`reload_enhanced_packs` in `pack_reloader.cpp`), swapping `GlArtworkStore` and `UiFontAtlas` overrides only when staging succeeds and preserving the previous valid set on failure.
3. **Mod Tools Inspector (`racing_dynamite_tools` — `AssetPackInspectorTool : IModTool`)** *(implemented)*:
   - Lists every registered Asset ID (128 images + 12 fonts + 164 3D texture pages + 7 music tracks + 131 SFX samples + 6 intro clips), shows the winning pack (or `retail fallback`), decoded/logical dimensions, `uv_rect` patches, sample rate/loop points, or intro frame counts, and bevel color swatches.
   - Displays live `RGBA8` texture previews and `pack.json` validation warnings, supports `--pack DIR` on the CLI, and lets artists toggle/reorder discovered packs.
   - On **Reload Packs**, rediscovers and validates the manifest stack, decodes images and prepares GPU preview textures, swapping atomically and keeping the previous valid set on failure.

4. **PyTorch HD Remaster Pack Pipeline (`tools/build_hd_pack.py` + `port/tools/hd_pipeline/`)** *(implemented)*:
   - Uses an isolated Python 3.13 virtual environment (`../runtime/hd-upscale-venv` with PyTorch + `spandrel` CUDA, preserving the repo's frozen `uv.lock`) and cached `4×` weights under `../runtime/hd-upscale-models/` (`RealESRGAN_x4plus_anime_6B.pth` for 2D UI/HUD/loading and intro `.CDP` video, `4xNomos8kSC.pth` for 3D `.TEX` surfaces), plus a deterministic `--backend lanczos` fallback for tests and offline runs.
   - Scans `.PLC`, `.MSH`, `TEST.PFM`, and `glide_materials` blend tables (`atlas_scanner.py`) to partition all 164 `.TEX` pages into disjoint sub-tiles (`64×64` base cells, `DIVSPR` `42×42` sprites with an unsplit starting-grid arrow rect `(31, 116, 65, 38)`, and merged multi-cell UV spans) with `wrap`/`clamp` border padding and `opaque`/`cutout`/`mixed` alpha modes matched to `GlIndexedPipeline`'s `uHdHasAlpha` silhouette contract (`1024×1024` `4×` pages fit within the 256 MiB `GlTexturePageStore` budget).
   - Decodes `.SHD`-indexed sprite and track blend tiles through fitted `<TRK>.SHD` LUTs and the `DIVSPR` starting-grid arrow through `LEVELS/CANADA/CANADA.PAN`, while optionally generating `4×` 3Dfx whole-page variants (`"tfx_path"` in `"textures"` entries) when a `.TFX` patch root is present (`--tfx-dir` or auto-discovery). `AssetRegistry` validates `"tfx_path"` with symlink-safe PNG header checks, and `GlTexturePageStore` caches retail and `#tfx` GPU pages separately (with an automatic cell-level fallback if a pack omits `"tfx_path"`).
   - Dilates opaque RGB into `alpha == 0` / index-0 pixels prior to upscaling, erases the bitmap labels on `ui.car_banner.{0..10}` and composites crisp `4×` beveled `red_lite` glyphs (`ACC`/`TURBO`/`SPEED`/`GRIP`), locks tile luminance/chroma to the retail palette for accurate weather tinting, upscales all 6 intro `.CDP` clips (522 frames, `320×200` -> `1280×800`) with motion-gated 3-frame temporal stabilization, caches outputs by SHA-256 under `build/hd-pack-cache/`, validates schema-1 `pack.json` + PNG headers, and outputs automated QA metrics and contact sheets (`qa_report.json`, `qa_ui_sheet.png`, `qa_tex_sheet.png`, `qa_video_sheet.png`).
   - Provides `racing_dynamite_tools --render-pack-qa OUT_DIR` and `tools/build_hd_pack.py render-qa` for automated `1280×720` offscreen OpenGL 3.3 visual comparison sheets across all 7 tracks (retail Enhanced, `4×` HD pack, `4×` HD pack + 3Dfx), menus, and intro frames (`qa_in_engine_tracks.png`, `qa_in_engine_menus_intro.png`).
   - See [hd_upscaling_plan.md](hd_upscaling_plan.md) for the full multi-phase upscaling roadmap and measured results.

---

## 9. Phased Implementation Roadmap & Verification Gates

| Phase | Scope | Verification Gate |
| :--- | :--- | :--- |
| **1. Foundation and logo** | Implemented `rd_assets_core`, ordered profile and CLI discovery, bounded folder and PNG reads, `ui.logo` in Enhanced menus. | Test collisions, saved order, two CLI packs, corrupt overrides, traversal and symlinks, transparency, chrome modes, iris, Classic bypass and restoration. Build with CMake and standalone Ninja. |
| **2. Chrome and fonts** | Implemented SDF capsules, corners, iris, beveled text and live choices. | Keep the UI, Enhanced and GL regressions for both styles, Pause, Results and graphics switches. |
| **3. Menu artwork and tools** | Complete: 74 menu, results, trophy and loading images, 9 custom menu/UI font overrides (`font.menu.*`, `font.ui.*`), artwork & beveled font exporters, `.ttf` builder (`tools/export_beveled_ttf.py`), in-game Pack Manager (`F2` → Asset Packs), atomic frame-boundary hot reload, and Mod Tools `AssetPackInspectorTool`. | Test fallback, crop and alpha round trips, mixed layers, custom font bevels, discovery, provenance, reordering and failed reloads. |
| **4. HUD** | Complete: 54 in-race HUD sprites (`hud.dial`, `hud.dial_hub`, `hud.boost_bezel`, `hud.turbo_icon.*`, `hud.gear.*`, `hud.label.*`, `hud.start_light.*`, `hud.sign.*`, `hud.podium_banner.*`, `hud.pursue.{bar,leader,car.*}`) and 3 custom HUD fonts (`font.hud.{pos,speed,yellow}`) with live hot reload and Mod Tools inspection. | Verified per-viewport ordering, pause over HUD, moving needles over overridden dial, transparent centers, high-tier sign bounds (`hud.sign.15`), scaled podium banners, pursue bar/cars, HUD-off, Classic restore, and HUD font overrides. |
| **5. Media** | Complete: 7 soundtrack overrides (`audio.music.track.{02..08}`) via `TocCdAudio`, 131 SFX overrides (`audio.sfx.*`) via `libsndfile` → 8-bit mono RIFF `.WAV` + `AudioOverrideVfs`, 6 HD intro PNG sequences (`video.intro.*`, 522 frames) via `IIntroClipSource` / `PngSequenceIntroSource`, live hot reload, and Mod Tools inspector entries. | Verified soundtrack duration/PCM override + corrupt fallback, `.WAV`/`.PAT`/`.XI` SFX mixing, intro fade windows, boundary hold (`frame == 150, clip == 1`), `IGN2` fallback, Classic bypass, and skip handoff. |
| **6. Scene textures** | Complete: 164 3D `.TEX` page IDs (`tex.menucar.*`, `tex.menu_bg.*`, `tex.cars.*`, `tex.general.*`, `tex.track.*`) with whole-page and `uv_rect` sub-rect patch overrides (up to 64 patches/page), lazy scene-scoped `GlTexturePageStore` (mipmaps, anisotropy, per-track eviction, 256 MiB GPU cache cap), hybrid `RGBA8` + `RG8UI` MRT scene mode in `GlIndexedPipeline`, 3Dfx `.TFX` coexistence, weather/lightning palette tinting, `HD TEXTURES` toggle (`F2 → GRAPHICS`), `--export-textures`, and Mod Tools inspector previews. | Verified no-pack bit-exact `GL_RG8UI` parity, whole-page + `uv_rect` race overrides, 3Dfx `.TFX` patch composition, opaque index-0 preservation, rain darkening & lightning tinting, `hd_textures=false` exact retail restore, 3D menu backdrop + `MENUCAR` overrides, and 164-page texture export round-trip. |
| **7. Custom sessions** | Complete: `"tracks"` & `"cars"` pack bundles with strict geometry/budget/symlink validation, `--export-cars` 11-car template exporter, in-memory 11-car bank assembly (`CARS.{PLC,MSH}` + `MENUCAR.{PLC,MSH}`), `CustomSessionManager` clean Retail ↔ Custom transitions, strict `enhanced_save.json` / `enhanced_ghosts/` isolation, `F2 → CUSTOM TRACKS → CUSTOM CARS`, and Mod Tools inspector listings. | Verified 11-car export round-trip, invalid track/wheel/symlink rejections, bit-exact unaffected retail cars, byte-identical `IGN_WIN.BTZ` & `GHOSTS/*.GST` across Pack A ↔ Pack B same-slot collision + reset + Return to Retail, and Enhanced GL + Classic (`F1`) rendering. |

Run release and sanitizer tests for each change. Keep generated test packs in the guarded scratch directory. Register tests in both build systems.

---

## 10. Recorded Pitfalls & Architectural Invariants

1. **Zero-core-touch & `F1`/`R3` instant Classic bypass**: Never mutate `ctx.primary_surface`, `ctx.menu_graphics`, `ctx.world`, or `IGN_WIN.BTZ` when resolving or rendering HD overrides. Bypass all visual overrides on the Original side of a switch. During the wipe the Enhanced side can still use its own artwork.
2. **GL 3.3 Core state hygiene**. Restore the caller's target after offscreen passes. Restore the default framebuffer and clean GL state at the end of the frame.
3. **Resolution-independent logical coordinates** – Controller pages use `480×360` square-pixel units. Other callers pass their scene rectangle and logical dimensions to `render_layers`. Keep retail page geometry and race overlays aligned with their source viewport.
4. **Preserve dynamic lighting & transition effects**: Weather darkening, lightning flashes, `MENU.TAB` translucency, and circle/iris wave wipes must be passed as uniforms/masks to the appropriate composition and scene shaders so HD assets integrate naturally rather than looking pasted over the scene.
5. **Security & path-traversal validation in `pack.json`**: Reject absolute paths, `..` traversal components, and symlinks escaping a pack or profile root (matching [`profile.hpp`](../port/apps/racing_dynamite/profile.hpp) conventions). Enforce the byte, dimension and pixel limits in Section 2 before allocation.
6. **Dual build wiring & storage hygiene**: Register all new sources, libraries, and tests in **both** [`port/CMakeLists.txt`](../port/CMakeLists.txt) and [`port/configure_ninja.py`](../port/configure_ninja.py). Keep exported retail PNGs, user packs, and large binary assets out of Git to honor the workspace storage discipline.
