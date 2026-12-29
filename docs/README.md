# Ignition (1997) Technical Documentation

This guide covers the engine and asset formats of *Ignition* (1997). The port targets the authenticated Windows executable `IGN_WIN.EXE`. The engine and format notes include earlier DOS research. Each verified Windows port identifies the behavior tested against the Windows original and the limits of that evidence.

[Windows spline selection and filtered track mean](ports/menu-spline-helpers.md) documents the two helper contracts and their caller/asset limits.

**Native Linux Port & Portability Docs**:
- [Project status, roadmap & behavioral coverage](project_status.md) — pure C oracle status (`803/803`), roadmap, and per-subsystem behavioral coverage index.
- [Native Linux port & headless runner](native_port.md) — build architecture, Python C-selector adapters, and `rd_headless` subsystem replays.
- [Checking & maintaining a qualified checkout](qualified_checkout.md) — public checks, `behavior-v2` staged gate, retention pruning, and optional oracle tools.
- [Linux behavior inventory & 68-module breakdown](linux_inventory.md) — **803 functions (`498` verified, `254` partial, `51` missing, zero live-reachable missing)** and Phase 7/8 closure evidence.
- [Portable C++20 core & multi-platform plan](portable_cpp_plan.md) — `port/` architecture, LP64/ARM portability rules, and Phase 9 ARM64 roadmap.
- [Portable software 80-bit extended precision (`SoftExt80`)](soft_ext80.md) — zero-dependency IEEE-754 binary80 math for `x86_64` and `ARM64`.
- [Testing & verification guide](testing.md) — 25-target CTest suite, 200 differential/live replay scripts, pre-commit hook tests, and static x87 audits.
- [Enhanced Edition architecture & implementation](enhanced_edition_plan.md) — integrated CD/GOG launcher, 3-option main menu, zero-core-touch bit-exact `GL_RG8UI` OpenGL 3.3 Core renderer, Hor+ arbitrary resolutions, physics-preserving frame interpolation, and unified profile extension.
- [Track architecture, world bounds & real-time editor feasibility](track_architecture_and_editor.md) — 6-layer track pipeline, 7-track dimensions, bounds-extension analysis, numeric ceilings, and real-time editor tiers.
- [UI framework migration, HD moving backdrop & mod tools](ui_framework_plan.md) — Clay + Ignition-styled OpenGL 3.3 Core UI, native-resolution `TEST.PFM` moving backdrop, HD in-game menus, unified `F1`/`R3` toggle with GPU horizontal cross-wipe, retail race HUD and shared HD menu chrome, and Dear ImGui mod tools (`racing_dynamite_tools`).
- [Asset pack, HD override & mod content architecture](asset_pack_architecture.md) — procedural SDF menu chrome, beveled FreeType text and plans for layered `pack.json` packs (`LayeredVfs` + semantic `AssetRegistry`), `RGBA8` UI/HUD/3D `.TEX` override pipeline, audio/intro overrides, additive custom tracks/cars, and exporter/inspector tooling.
- [Enhanced Ignition-native menu system & extended widgets](enhanced_menu_system_plan.md) — unified `IgnitionMenu` engine (`rd_ui_core` + `rd_ui_gl`), individual HD capsules and retail `MENUBKG.DAT` bands, 10 extended widgets (sliders, inline text/number edits, key binder, reorderable pack toggles), multi-page Enhanced Settings hierarchy, Network Dialog, Main Menu, Pause, Results, menu SFX and wave transitions.

---

## 1. Game Overview & Specifications

| Property | Value |
| :--- | :--- |
| **Title** | Ignition (also known as *Bleifuss Fun* in Germany / *Fun Tracks* in France) |
| **Developer** | Unique Development Studios (UDS) |
| **Publisher** | Virgin Interactive Entertainment |
| **Release Date** | Late 1997 (Win95 release: August 28, 1997) |
| **Original Target** | MS-DOS (DOS/4GW) & Windows 95 (DirectX 3/5) |
| **Rendering Engine** | UDS "Lisa3D" (Software polygon rasterizer + 2D sprite blitter) |
| **Resolution** | 640x480 (Menus / Hi-Res) & 320x200 (Gameplay / Lo-Res options) @ 8-bit paletted color |
| **Audio** | DirectSound 8-bit/16-bit PCM SFX (`.WAV`, `.PAT`, `.XI`, `.RW8`) + MCI Red Book CD-DA audio tracks |

---

## 2. Verified Windows behavior

| Windows function | What the tests establish |
| --- | --- |
| [Textured polygon batch, RVA `0x4BB90`](lisa_batch_port.md) | The callback emits the expected packets, publishes bucket links in order and advances the command cursor across visible and culled polygons. |
| [Depth bucket flattening, RVA `0x4B570`](ports/lisa_depth_buckets.md) | The function emits packets from bucket 5999 down to zero, clears the buckets it visits and follows a link changed by a write to overlapping output. |
| [Menu intro playback](formats/cdp.md) | Header fields, all frame commands, wrap behavior and clip changes from the menu tick. |
| [Windows keyboard and race input](ports/keyboard.md) | Keyboard setup, repeat timing, callbacks, device loss and paused controls. |
| [Final race loading phase](ghidra/windows_race_load_stage3.md#final-loading-phase-in-c) | Progress, [state reset](ghidra/windows_race_setup_native_matching.md#race-reset-in-c), controller selection, notification storage and CD requests. |
| [Stage-three scenery](ghidra/windows_race_scenery_init.md#c-port-evidence) | Particle reset, [weather selection](ghidra/windows_race_setup_native_matching.md#weather-in-the-c-port) and [racer timing reset](ghidra/windows_race_racer_reset.md#timing-reset-in-the-c-port). |
| [Race allocation](ghidra/windows_race_load_stage1.md#reviewed-pool-setup) | Player storage, [track segments](ghidra/windows_race_init_track_segments.md#3-live-plc-and-table-accesses) and [transparency](ghidra/windows_race_init_transparency_table.md#3-publication-order-in-the-c-port). |
| [LISA composited triangle parent](ports/lisa-composited-triangle.md) | Complete C child closure, shared read/write order, sorting/clipping and native threaded dispatcher lists. |
| [Scene polygon handler selection](ports/lisa-scene-handler-selection.md) | Signed quarter-depth arithmetic, live mode reads, transient dispatch writes and original batch packets through the native scene caller. |
| [Scene point and line producers](ports/lisa-point-line-producers.md) | Packet schedules, asymmetric depth clamps, alias-driven rereads and original bucket chains through native indirect dispatch. |
| [Indexed triangle producers](ports/lisa-indexed-triangles.md) | Signed bounds, raw-mask winding, wrapped depths, live cursor reloads and original packets through native indirect dispatch. |
| [Lookup-triangle depth blending](ports/lisa-depth-blend.md) | Original material/camera gates, extended products, second-depth rereads, lower clamps and four native wrappers. |
| [Shadow-triangle producer](ports/lisa-shadow-triangle.md) | Live vertex/payload reads, opcode-19 packet ordering and conditional depth bias 76 through the real scene caller. |
| [Billboard producers](ports/lisa-billboards.md) | Original rectangle words, extended extents, native FP outcomes, guarded negative buckets and distinct publication order. |
| [LISA compositing span rows](ports/lisa-composited-spans.md) | Ordered destination/texture/lookup pipeline, fractional carry, packed counter outputs and exact patterned native buffers. |
| [Rasterizer startup](ghidra/windows_rasterizer_initialization.md#dimensions-and-perspective-tables-in-the-c-port) | Dimensions, precision tables, shared allocation failures and opaque span dispatch. |
| [Scene viewports](ghidra/windows_race_graphics_scene.md#4-reviewed-windows-behavior) and [camera projection](ghidra/windows_lisa_camera_viewport.md#reviewed-windows-behavior) | Split-screen rectangles, scale truncation and the two rasterizer calls. |
| [Race viewport effects and menu preview reset](ports/race-viewport-effects.md) | Notice timing and live font selection, pixel swap order and direction-sensitive preview cleanup. |
| [Track palette restoration](ghidra/windows_race_restore_palette.md#reviewed-windows-behavior) and [fading](ghidra/windows_race_fade_palette.md#reviewed-windows-behavior) | Pointer publication, forward copies, live masks and rain tint in three resolutions. |
| [Renderer cleanup](ghidra/windows_lisa_engine_cleanup_matching.md#reviewed-windows-behavior) | Live allocation list, signed count and renderer resets during menu shutdown. |
| [Windows resource startup](ghidra/windows_platform_init_resources.md#reviewed-c-behavior) | Lookup publication, the two graphics rebuilds, sprite table read order and the graphics error exit. |
| [Windows audio startup](ports/audio-startup.md) | Cooperative and format selection, latency limits, mixer publication and failure paths. |
| [Windows CD status and transport](ports/cd-transport.md) | Command success, live track metadata, partial publication and seek return behavior. |
| [Windows CD prompt](ghidra/windows_game_process_cd_prompt.md#reviewed-windows-behavior) | Live locale and font selection, Return and Escape ordering, and the loading clear. |
| [Windows frame timer](ghidra/windows_timer_get_delta_time.md#reviewed-c-behavior) | Independent tick reads, x87 threshold and cap, frame-rate publication and paused race time. |
| [Windows multiplayer race notifications](ghidra/windows_game_network_events.md#reviewed-c-behavior) | Host departure and restart, localized messages, and the ordered writes for a departing racer. |
| [Final game cleanup](ghidra/windows_game_cleanup_resources.md#reviewed-windows-behavior) | Handle releases, frame statistics and pool destruction. |
| [Race standings](ghidra/windows_race_recalculate_standings.md#reviewed-results-order) | Stable progress scores, whole-field finish-time sorting and final rank overrides. |
| [HUD layout selection, RVA `0x1F3A0`](ghidra/windows_race_hud_layout.md#reviewed-c-behavior) | Resolution and split settings, selector table and publication order. |
| [Direct HUD text, RVA `0x133D0`](formats/lft.md#2-windows-ignitionfnt-layout) | Signed glyph lookup, color offsets and the debug coordinate caller. |
| [LFT parser, RVA `0x56270`](formats/lft.md#windows-lft-version-100) | Slot selection, header layout, sprite dimensions and glyph publication. |
| [Font measurement and drawing, RVAs `0x564D0` and `0x56660`](ports/font-scan.md) | Signed glyph indices, spaces, centering and callback changes. |
| [Race HUD font loader, RVA `0x1AC40`](ports/hud-font-loader.md) | The loader reads font data, publishes handles to HUD slots and takes the observed error paths. The native fixture exercises file loading and parsing with absent glyphs. |
| [Memory pools, RVAs `0x5AFB0` and `0x5B080`](ports/memory-pools.md) | Track segment allocation, zero-fill order, size-gated release and pool reuse. |
| [Binary mesh reader, RVA `0x62110`](ghidra/windows_legacy_binary_mesh.md#reviewed-format-3-reader) | Vertex and material data, two UV scales, partial returns and list order. |
| [3DS reader, RVA `0x62440`](ghidra/windows_graphics_3ds_parser.md#reviewed-windows-wrapper) | Format 4 entry, object and material cleanup, result copy and repeated loads. |
| [Secondary records](ghidra/windows_secondary_resource_records.md#reviewed-c-operation) and [mesh placement](ghidra/windows_mesh_secondary_resources.md#reviewed-c-placement) | Resource ID allocation and release, placement from defaults and in-place updates. |
| [Mesh image loaders, RVAs `0x63250` and `0x633A0`](ports/mesh-images.md) | Signed legacy dimensions, indexed TGA offsets and texture registration through mesh readers. |
| [Resource ID arrays, RVA `0x636B0`](ports/gfx-id-list.md) | Growth in 50-word steps, forward copy, old-pointer free before publication, raw-ID appends, live count changes and tested alias/wrap/fault effects. The native caller uses real allocation and free. |
| [Occupied pointer-table traversal, RVA `0x5F770`](ports/gfx-table-walk.md) | Signed cached bound, conditional table reads, next nonzero slot and signed return. Native tests call all four production wrappers. |
| [Tracked pointer release, RVA `0x5F5F0`](ports/gfx-table-walk.md) | First duplicate cleared before CRT free, live signed cursor update and tested faults/aliases. Native test is a representative caller; no direct game call was found. |
| [Palette bands, RVAs `0x24E0` and `0x26C0`](ports/color-bands.md) | Overlapping brightness lists, red and green publication, threshold search and fallback. |
| [Triangle draw lists, RVAs `0x57250` and `0x572C0`](ports/draw-list.md) | Installed dispatch, group traversal, request pointer reloads and texture packet writes. |
| [Sprite and triangle viewports, RVAs `0x56F60` and `0x57020`](ports/sprite-viewport.md) | Ordered surface setup, fixed-point bounds, clip rejection and state restoration. |
| [Windows resource names and secondary slots](ports/resource-names.md) | Stem lookup, name-list formatting and the secondary table growth leak. |
| [Windows resource lightmap baking](ports/resource-lightmap-bake.md) | Lighting grid precision, texture creation and resource replacement. |
| [Windows legacy named records](ports/legacy-named.md) | First-live selection, real cloning and the removal root clear. |
| [Windows primitive name lists](ports/primitive-name-list.md) | Prefix selection, temporary separators and ID list publication. |
| [LISA raw left-edge rows](ports/lisa-raw-left-edges.md) | Header ordering, split carries, signed loop overflow and all three native parents. |
| [LISA clipped left-edge rows](ports/lisa-clipped-left-edges.md) | Viewport arithmetic, continuation ordering, wrapped-sign clamp and native parent pixels. |
| [LISA ordinary raster packets](ports/lisa-raster-packets.md) | U/V/X step rounding, live correction reads, ordered stores and native packet/parent evidence. |
| [LISA shared raster gradients](ports/lisa-raster-gradients.md) | Preserved zero slots, signed thresholds, cached gradients and native parent state. |
| [LISA clipped textured packets](ports/lisa-clipped-raster-packets.md) | Viewport/gradient compensation, ordered continuation, true UV clamp and full native payloads. |
| [LISA left-edge step](ports/lisa-left-edge-step.md) | Reciprocal saturation, signed division, aliased rereads and native pixel closure. |
| [LISA left-edge right-bound clamp](ports/lisa-left-right-clamp.md) | Repeated shared reads, signed clamping and the native continuation caller. |
| [Windows triangle parents](ports/renderer-triangle-parents.md) | Geometry, clipping, live row state and original pixel/caller closure. |
| [Windows native sprite draw](ports/graphics-sprite-draw.md) | Ordered conversion/coefficient publication and the real installed dispatch. |
| [Windows sprite packet rasterization](ports/renderer-sprite-raster.md) | Grouped pixel prefetches, clipping, aliases and wrapping row counts. |
| [Windows sprite requests and preparation](ports/renderer-sprite-preparation.md) | Live descriptor publications, wrapped transforms and two triangle packets. |
| [Windows triangle edge records and builders](ports/renderer-edge-builders.md) | Raw/corrected counters, private emission ABI and clipped continuation. |
| [Windows triangle right endpoint](ports/renderer-right-endpoint.md) | Ordered fixed-point correction and bound reload. |
| [Windows triangle clipping and split](ports/renderer-clip-split.md) | Top/bottom interpolation and original right-bound split behavior. |
| [Windows triangle edge increments](ports/renderer-edge-steps.md) | Height thresholds, partial quotient publication and initial row state. |
| [Windows triangle texture gradients](ports/renderer-texture-gradients.md) | Paired-word divisions, correction tables and partial faults. |
| [Windows texture spans](ports/renderer-texture-spans.md) | Both span workspaces, pixel publication and the internal cdecl boundary. |
| [Windows triangle edge slopes](ports/renderer-edge-slopes.md) | Signed fixed-point slopes and the hardware divide exception. |
| [Windows resource rotation and triangle submission](ports/resource-triangle-queue.md) | Combined rotation, culling, queue links and UV publication. |
| [Windows resource instance drawing](ports/resource-instance.md) | By-value draw calls, camera-relative translation and vertex projection writes. |
| [Resource scene drawing and pixel conversion](ports/resource-scene.md) | Scene traversal and its reset alias, queue publication, tracked allocation and RGB565 writes. |
| [Windows color builders and palette stepping](ports/color-builders.md) | Table traversal, live caller slots, signed scanline arithmetic and forward palette writes. |
| [RGB midpoint and interpolation, RVAs `0x2810` and `0x2850`](ports/color-rgb.md) | Ordered RGB byte reads and component writes, midpoint truncation, interpolation wrap and live alpha, and the native shading and blend callers. |
| [Square-table and sprite-packing initializers, RVAs `0x2260` and `0x614D0`](ports/table-initializers.md) | Live square mirror reloads, ordered packing-state reset, and the native shading and primitive initialization callers. |
| [Windows window procedure, RVA `0x122D0`](ports/window-procedure.md) | Rectangle updates, activation, cursor handling, message forwarding and modeled display-mode sequencing. Native Win32 dispatch uses a hidden window. |
| [Graphics backend selector, RVA `0x56AF0`](ports/startup-backend.md) | Surface-before-sprite installation, unsupported selector behavior and workspace reuse through native memory startup. |
| [Windows surface clear and restore, RVAs `0x5C3D0` and `0x5C730`](ports/surface-clear-restore.md) | DWORD-scaled byte pitch, live dimensions, bank order, and installed dispatch with deterministic DirectDraw methods. |
| [Windows surface blit and shutdown, RVAs `0x5C160` and `0x5C060`](ports/surface-blit-shutdown.md) | Wrapped rectangle and wait-flag forwarding, live fullscreen checks, release order, and dispatcher coverage. |
| [Windows surface lock, RVA `0x5C530`](ports/surface-lock.md) | Lock modes, descriptor publication before HRESULT handling, and the production clear caller. |
| [Windows surface pixel copy, RVA `0x5C1D0`](ports/surface-pixel-copy.md) | Byte geometry, x86 copy direction, lock restoration, and the production race presenter. |
| [Windows surface opening, RVA `0x5B740`](ports/surface-open.md) | Cooperative-level setup, flip chains, windowed offscreen sizes and clipper failure behavior. |
| [Windows surface rebuilding, RVA `0x5BD70`](ports/surface-rebuild.md) | Release order, live attachment counts, palette flags and direction-sensitive descriptor clearing. |
| [Chunk-tail predicate, RVA `0x68C00`](ports/chunk-remaining.md) | Live tail-link reload, wrapped unsigned end comparison, and native nested texture parsing. |
| [Resource cube, RVAs `0x63B70` and `0x63BC0`](ports/resource-cube.md) | Live square readback, first palette ties, repeated no-winner results and complete cube writes. |
| [Sprite copies and name lookup, RVAs `0x612E0` and `0x637E0`](ports/resource-lookup.md) | Forward descriptor copies, late ownership clears, wrapped scans and aliased ID results. |
| [Track placement groups, RVAs `0x1850`, `0x1A50` and `0x1F00`](ports/track-groups.md) | Two-pass model selection, duplicate cells, cleanup order, retained allocations and timed triangle movement. |
| [Object-grid allocation, RVA `0x46CA0`](ports/lisa-object-grid.md) | Three allocations, late state reloads, attach-before-failure publication, 42-byte slot stride and unchecked wrapped sentinel. |
| [Object radius](ghidra/windows_lisa_dynamic_object.md#radius-rounding) and [skid marks](ghidra/windows_race_skid_object_init.md#behavioral-review) | Slot exhaustion, automatic radius, shared geometry and allocation failures. |
| [Point particles](ghidra/windows_particle_integrator_2e860.md#two-frames-of-a-point-particle) | Placement, drag, growth and removal from a renderer cell. |
| [Vehicle state flags and steering smoothing](ports/race-camera-state.md) | Unordered predicates, live roots, binary64 boundaries and native FP/caller controls. |
| [Four-point transform, RVA `0x0FEE0`](ports/race-point-transform.md) | Cached translation, rotation/scaling order, native trig and extended-precision lifetimes. |
| [Landing and camera tracking, RVAs `0x23EA0` and `0x23F00`](ports/race-dynamics-leaves.md) | Ordered landing test, live-root event publication, camera stepping and extended-precision/exception effects. |
| [Moving objects between cells](ghidra/windows_lisa_spatial_update.md#behavioral-review) | Pose updates, list order and broken-link faults during a checkpoint move. |
| [Finding a surface](ghidra/windows_menu_spatial_raycast_state.md#surface-selection) | Inclusive edges, priorities for overlapping triangles and stale fields on a miss. |
| [Spatial index construction](ghidra/windows_menu_spatial_grid.md#reviewed-triangle-and-cell-writes) | Sorted half-triangles, signed edge tests, pointer lists and partial records on faults. |
| [Spatial slopes](ghidra/windows_menu_div16.md#behavioral-review) and [triangle height](ghidra/windows_menu_spatial_height_state.md#behavioral-review) | Signed 16.16 edge slopes, divide errors, wrapped sums and selection between overlapping triangles. |
| [Texture modulation](ghidra/windows_math3d_modulate.md#behavioral-review) | Inclusive texture periods, unequal pitch units, division faults and transient saturation writes. |
| [Lightmap clear](ghidra/windows_math3d_clear.md#behavioral-review), [expansion](ghidra/windows_math3d_palette.md#behavioral-review) and [quantization](ghidra/windows_math3d_quantize.md#behavioral-review) | Byte order, overlapping rows, all 32,768 RGB555 indices and one unlit triangle. |
| [Model descriptors](ghidra/windows_menu_model_parser_schedule.md#reviewed-descriptor-parser) | Sequence lengths, live pointers and stale fields before the first sequence. |
| [Menu model chunks](ghidra/windows_menu_model_parser_schedule.md#reviewed-record-expansion) | Raw li02 and li03 allocations, coordinate expansion, live output tables and index handling. |
| [Cheat-code polling](ghidra/windows_menu_cheats_and_preview_tick.md#reviewed-menu-polling) | Input order, sound requests and persistent option limits. |
| [Page widgets and cursor timing](ghidra/windows_menu_page_drawing.md#behavioral-review) | Numeric overlays, editor selection, key labels and signed frame remainder. |
| [Widget sprites and text](ghidra/windows_menu_widget_sprites.md#reviewed-refresh-and-drawing) | Handle replacement, coordinate scaling and the lookup table used for text. |
| [Menu history and page transitions](ghidra/windows_menu_page_transitions.md#reviewed-preview-and-route-behavior) | Paired history writes, route callbacks, selection restore and editor overflow. |
| [Restore Settings, RVA `0x4740`](ghidra/windows_menu_restore_settings.md#behavioral-acceptance-in-c) | Low-byte activation, packed setting preservation, and final change publication through the Windows menu route. |
| [Menu background tiles, RVAs `0x1190`, `0x11C0` and `0x1730`](ports/menu-background.md) | Border joins, list order, transparency and split color remapping. |
| [Menu triangles, RVAs `0x1E90`, `0x2050`, `0x20E0` and `0x2170`](ports/menu-triangles.md) | Group initialization, tag cutoffs, bounds checks and triangle pointer lists. |
| [Sprite image storage, RVAs `0x61360`, `0x61530`, `0x616C0` and `0x618B0`](ports/sprite-storage.md) | Image registration, packed pages, gap reuse and cleanup order. |
| [Sprite creation, RVAs `0x60480`, `0x61210` and `0x612A0`](ports/sprite-creation.md) | Live descriptor selection, name publication, forward pixel transfer and owned allocations. |
| [Primitive publication and cloning](ghidra/windows_primitive_descriptor_lifecycle.md#reviewed-publication-and-cloning) | Template selection, table replacement, ownership pointers and kind 3 source changes. |
| [Kind 1 primitive parameters, RVA `0x604D0`](ports/primitive-kind1.md) | Vertex and packed record copies, live pair count, ID defaults and ownership. |
| [Primitive parameter chains, RVA `0x606D0`](ports/parameter-chains.md) | Live links, eight-byte slot stride, partial copies and the caller allocation boundary. |
| [Named graphics resources, RVAs `0x60CB0`, `0x60CF0`, `0x60D70`, `0x60DE0` and `0x63860`](ports/named-resources.md) | Packet lengths, descriptor ownership, registration, expiry and stranded name collisions. |
| [Graphics table growth, RVAs `0x5F560`, `0x63950` and `0x639A0`](ports/graphics-growth.md) | Pointer growth, unrecorded allocation on exhaustion, probing and recursive name reinsertion. |
| [Sprite-page aligned allocation, RVA `0x61840`](ports/gfx-aligned-allocation.md) | Wrapped size and alignment arithmetic, back-pointer placement, allocation fault prefixes, and native page allocation and release. |
| [DirectSound buffers, RVAs `0x67510` and `0x677F0`](ports/audio-buffer.md) | Protected intervals, split lock spans, buffer loss and write cursor updates. |
| [Race shade blit and presentation, RVAs `0x46240` and `0x46410`](ports/race-shade.md) | Source and background lookup, overlapping rows, loading bar calls and surface selection. |
| [Sound directories, RVAs `0x58E00` and `0x59140`](ports/audio-directories.md) | Numeric prefixes, suffix dispatch, handle lifetime and child failures. |
| [WAV samples, RVA `0x587D0`](ports/audio-wave.md) | RIFF chunk order, padding, sampler loops and cleanup. |
| [PAT and XI samples, RVAs `0x582B0` and `0x584D0`](ports/audio-instruments.md) | Loop spans, signed conversion and delta decoding. |
| [Raw samples and envelopes, RVAs `0x586A0` and `0x59580`](ports/audio-sample.md) | Descriptor-zero rejection, read and cleanup order, signed PCM differences and normalization. |
| [Playing voices](ports/audio-mixer.md#playing-voices) | Fractional steps, loop boundaries, volume lookup and carries between packed samples. |
| [Mixer tick, RVAs `0x660A0`, `0x66150`, `0x67180` and `0x67240`](ports/audio-mixer.md) | Scratch clearing, priority swaps, live and virtual voices, split output spans and repeated PCM passes. |
| [Virtual voice cursor, RVA `0x65D90`](ports/audio-voice-cursor.md) | Fraction-first stores, wrapping integer carry, overlap and divide fault, and native virtual scheduling. |
| [Race transparency table, RVA `0x2940`](ghidra/windows_color_generate_transparency.md) | Palette index zero preserves the destination, nonzero indices overwrite it, and race setup publishes the filled table. The contract checks the intermediate stores. |
| [Audio sample envelope reciprocal, RVA `0x58240`](ports/audio-reciprocal.md) | Unsigned reciprocal, the original short-sample divide fault, publication order and the native envelope builder. |
| [Audio unsigned high product, RVA `0x65DC0`](ports/audio-high-product.md) | High32 result, preserved cdecl state, unchanged locked shift support and a native real priority-sort caller using synthetic voices. |

The port tracks inherited pure C implementations and reviewed behavioral acceptances. Run `python tools/port_status.py` from the repository root for the qualified commit's counts. [All reviewed verdicts](../tracking/behavior/) · [Current workflow](workflow.md)

### Historical Windows reconstruction notes

The [roadmap](roadmap.md) and [tooling audit](tooling_audit.md) describe earlier milestones. The [C/C++ matching campaign](archive/legacy_c_first_matching.md) and [validation measurements](archive/validation_optimization.md) document the retired byte-matching workflow.

## 3. Documentation Directory

### 📂 File Formats ([`docs/formats/`](formats))
Detailed binary structure tables, byte offsets, and parser specifications for all game assets:

* **[`.COL` (Color Palettes)](formats/col.md)**: 776-byte 256-color RGB palette tables (`SYS.COL`, `MENU.COL`, and 7 track palettes).
* **[`.PIC` (Images & Sprite Sheets)](formats/pic.md)**: Autodesk Animator Pro `0x9500` 846-byte header + embedded 256-color palette + uncompressed 8bpp pixels.
* **[`.SRF` (Surface & Collision Grid)](formats/srf.md)**: 2D projected half-triangle spatial collision grid (`101×101` cells + `.MSH`-backed elevation resolution).
* **[`.PLC` (Placed Objects & Archetypes)](formats/plc.md)**: 20-byte submesh placement records, 12-bit archetype IDs, and packed high-bit segment flags.
* **[`.MSH` & `.TRI` (3D Meshes & Road Chunks)](formats/msh_tri.md)**: Track/car submeshes, 44-byte polygon opcodes, and road chunk summary.
* **[`.TRI` (Track Splines & Road Ribbons)](formats/tri.md)**: 500-byte road-chunk records, boundary vertex indices, and fork split directives.
* **[`.POS` (Scenery Object Keyframe Animations)](formats/pos.md)**: Cyclic position differences, angle wrapping and the seven track inventories.
* **[`.TEX`, `.TAB` & `.SHD` (Textures & Lookup Tables)](formats/tex_tab.md)**: Sequential 64 KB `256×256` texture pages plus 64 KB shading and shadow/blend tables.
* **[`.LFT` & `IGNITION.FNT` (Bitmap Fonts)](formats/lft.md)**: Windows v100 sprite fonts (`.LFT`) and the 5,400-byte direct HUD font (`IGNITION.FNT`).
* **[`.PAN` (Sky Panoramas)](formats/pan.md)**: 64 KB raw `256×256` cylindrical horizon background textures.
* **[`ENGINE.INF` (Engine Acoustic Curves)](formats/inf.md)**: 800-byte low/high-RPM pitch and volume lookup tables (`0x000`/`0x190` pitch, `0x0C8`/`0x258` volume).
* **[`.CDP` (Cinematics & FMVs)](formats/cdp.md)**: RLE delta-frame animation format for intro sequences.
* **[`.GST` (Ghost Car Recordings)](formats/gst.md)**: 302,412-byte Time Attack pose trajectory recordings (`GHOSTS\*.GST`).
* **[`.BTZ` (`ign_win.btz` Persistent Settings & Records)](formats/btz.md)**: 1,431-byte version-30 settings, key bindings, championship state, and track records.
* **[`.PFM` & `.PSQ` (Menu 3D Animations & Sequences)](formats/pfm_psq.md)**: Tagged `li00`–`li03`/`lixx` chunk streams and 12-byte sequence tables for the 3D menu preview.
* **[`MENUBKG.DAT` (Menu Frame & Border Tile Atlas)](formats/menubkg_dat.md)**: 37,720-byte 19-row rounded border glyphs and 24 interior span colors.
* **[`.WAV`, `.PAT`, `.XI` & `.RW8` (Audio Samples & Sound Banks)](formats/audio_samples.md)**: Numbered bank/group directory layout, four sample decoders, and 64-point volume envelopes.
* **[`.TGA` (Screenshots, Logos & Material Textures)](formats/tga.md)**: `IGN%d.TGA` screenshots, indexed `.3DS` material textures, and `VIELOGO.TGA`.
* **[Legacy 3D Meshes (Text, Binary Format 3 & `.3DS`)](formats/legacy_meshes.md)**: Built-in graphics-library mesh importers separate from runtime `.MSH` files.
* **[`.AIS`, Logs & Multiplayer Packets](formats/misc_formats.md)**: `CARS/TEST.AIS` tuning table, diagnostic logs (`ailists.txt`, `Default.fil`), and DirectPlay wire packets.

### ⚙️ Engine Subsystems ([`docs/engine/`](engine))
Architectural breakdowns of the core engine modules:

* **[Engine Architecture](engine/architecture.md)**: 69-module Windows pure C architecture, 256-pool `MemPool` arena model, coordinate grid, and timing.
* **[Game Loop & State Machine](engine/game_loop.md)**: `WinMain` → `App_FrameTick` → `Game_StateDispatcher`, race loading stages, and data-driven menu config.
* **[Surface & Physics Engine](engine/surface_physics.md)**: `.SRF` spatial raycasting (`Menu_RaycastSpatialGrid`), 4-wheel suspension, collisions, and verified Windows helper rules.
* **[Track Splines & AI Waypoints](engine/ai_waypoints.md)**: Segment flag unpacking, road sequencing, `.TRI` spline loading, and AI steering/recovery.
* **[Lisa3D Rendering Pipeline](engine/renderer.md)**: 6,000-bucket painter's depth-sorting rasterizer, DirectDraw presentation, and verified Windows packet/span contracts.
* **[Dynamic Chase Camera](engine/camera.md)**: Windows camera updaters, `LisaCamera`/`VehicleConfig`, flyby viewpoints, Mirror mode, and `.rdata` lag constants.
* **[Audio Subsystem](engine/audio.md)**: 256-slot `SoundVoicePool` software mixer, DirectSound buffers, `ENGINE.INF` voice updates, and MCI Red Book CD-DA.
* **[Logging & Telemetry Subsystem](engine/logging.md)**: `Default.fil` / `stdout` logger (`log.c`), debug coordinate HUD overlay, and `ailists.txt` spline dump.

### 🔍 Ghidra Reverse Engineering Maps ([`docs/ghidra/`](ghidra))
Tracking reverse engineered symbols and memory addresses:

* The versioned [function records](../tracking/records/functions/) list RVAs, signatures and owners. A qualified local checkout also generates `docs/ghidra/functions.md`.
* **[Global Variables](ghidra/globals.md)**: Global state variables, pointers, and game flags.
* **[Data Structures](ghidra/structs.md)**: Reconstructed C structs with exact member byte offsets.

### 📋 Fidelity & Change Tracking ([`docs/tracking/`](tracking))
Historical methodology, provenance standards and divergence tracking:

* **[FCTS Master Plan](tracking/fidelity_system_plan.md)**: Master technical specification for Phase 4, covering tooling hygiene, Lisa3D software authenticity vs multi-backend, granular per-category game fixes, and automated parity audits.
* **[Symbol Rename Remediation](symbol_renames.md)**: Summary of the four-commit rename series, [`tracking/renames.json`](../tracking/renames.json), `baseline_symbol` rules, and VC4.2 ordering pins.

---

## 4. Original Binary Signatures

| Binary | Platform | Size | SHA-256 Checksum | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `MAINDOS.EXE` | DOS/4GW 32-bit LE | 1,156,502 bytes | `179C654BA65281F08BBCDA2B5943AB9F35C309EC718600F81104644D22DB948C` | Secondary DOS reference; retained evidence |
| `IGN_WIN.EXE` | Windows x86 PE32 | 915,968 bytes | `7665E4E736BFD6C90790CEDBB27E2DE7E98A167374EB77933533C54EF0DC8782` | Authenticated Windows reference for function comparisons |

- [Windows wrong-way sector, timer and discarded-load effects](ports/race-wrong-way.md) — complete C recovery, native controls and limits.
