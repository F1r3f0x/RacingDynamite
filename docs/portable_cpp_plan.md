# Portable C++20 Core & Multi-Platform Porting Plan

This document is the master blueprint for building a portable **C++20** core for *Ignition* (1997) in `port/core/`. Reuse unchanged [Windows C sources](../decomp/) where the Linux ABI, data layouts and behavioral checks allow it. Keep those sources intact for Windows comparisons. See the [Linux inventory](linux_inventory.md).

---

## 1. Host Prerequisites & CDEmu Setup Reference

Original-game CD audio verification on Linux uses **CDEmu** (`vhba` virtual SCSI adapter + `cdemu-daemon` + `cdemu-client`) so Wine's native `winmm.dll` / `mcicda.dll` can read the authentic 8-track TOC and stream Red Book CD-DA audio tracks `02`–`08` directly without any custom `winmm.dll` proxy.

On CachyOS / Arch Linux (`linux-cachyos` kernel with matching `-headers`):

```sh
# 1. Install DKMS kernel module (not vhba-module, which pulls in stock Arch linux), daemon, CLI, KDE GUI, and build tools
yay -S vhba-module-dkms cdemu-daemon cdemu-client kde-cdemu-manager cmake ninja

# 2. Persist vhba module auto-load across reboots
echo vhba | sudo tee /etc/modules-load.d/vhba.conf

# 3. Optional: add sg so `cdemu device-mapping` also displays /dev/sgX alongside /dev/srX
#    (tools/port_cd.py resolves /dev/srX directly via sysfs even without sg loaded)
```

Verify as a normal user (no `sudo`):

```sh
lsmod | grep vhba
cdemu status
cdemu load 0 /path/to/instaladores/IGNITION.CUE
```

- When `sg` is not loaded, `cdemu device-mapping` prints empty columns, but `/dev/sr0` is still created with full user ACLs (`user:<user>:rw-`) and exposes all 8 tracks (`1` data + `7` audio). [`tools/port_cd.py`](../tools/port_cd.py) resolves `/dev/srX` from `/sys/devices/platform/vhba/host*/target*/*/block/sr*` automatically.
- KDE Plasma users can also mount/unmount images visually through **KDE CDEmu Manager** or Dolphin's right-click menu.

---

## 2. Baseline Invariants & Repository Constraints

- **Verified C89 oracle (`decomp/`)**: At `HEAD` `6b9503c`, all **803 / 803** reconstructed functions (`355` inherited pure C, `448` behaviorally accepted, `0` remaining; `802` game, `1` thunk, `0` unknown + `349` CRT = `1,152` tracked functions) compile cleanly via pinned VC4.2 `/TC` under the incremental `behavior-v2` gate ([workflow.md](workflow.md)).
- **Scope of code to port**: Only the **68 active `.c` owners** in [`decomp/modules.json`](../decomp/modules.json) plus the initialized lookup/state tables under [`decomp/metadata/`](../decomp/metadata/).
- **Explicitly excluded legacy DOS files**: Do **not** port the 5 unlinked DOS reference files in `decomp/src/` (`fx.c`, `geputget.c`, `getsurf.c`, `globals.c`, `main.c`).
- **Frozen / immutable tracking records**: Never alter `tracking/import.json`, `tracking/baseline.jsonl`, `tracking/inherited_c.jsonl`, `decomp/target.json`, or existing `tracking/behavior/*.json` entries.
- **Storage ceiling**: Local workspace budget is 300 GB decimal (`../run-build-scratch.py` stops builds at 295 GB). All build trees, Wine prefixes, extracted game assets, and FLAC/WAV music files remain untracked outside Git (`build/`, `port/build*/`).
- **Tracked-file budgets** ([`tools/port_check.py`](../tools/port_check.py)): `project_bytes` is at `19,872,499` / `25,000,000` (`79.49%`, CI warns at `85%`); `fixture_bytes` is at `5,509,550` / `20,000,000` (`27.55%`). Phase 2 adds a dedicated `MAX_PORT = 15_000_000` budget for `port/` so C++ engine sources never squeeze the C89 oracle budget.
- **Target platforms**: **Linux `x86_64`** first (host has `clang++`, `g++`, `ninja`, `gdb`, `winedbg`, `ffmpeg`, `flac`, and **SDL3 `3.4.22`**), engineered from Day 1 for **ARM (`aarch64` / ARM32)** and future backends.

### Critical Disc Image Provenance Rule

Verified by sector-by-sector inspection of the local installer archives:

| Source File | SHA-256 | Role | Notes |
| :--- | :--- | :--- | :--- |
| `../instaladores/extraido-linux/data/game.gog` | `c807b05a06b8e0ec2b4efc72e07d98e31db62b79d60c51e186b968bb8d3fc179` | **Track 01 ISO9660 game data** | Clean MODE1/2352 data track; matches `port_smoke.DISC_SHA256`. Always extract game data files from here. |
| `../instaladores/IGNITION.BIN` + `IGNITION.CUE` | `a97c7dba325824a8f6db27100dd745dad6b598af71d8068f4b0d0718dd3b44a1` | **CD-DA mount & Tracks `02`–`08` audio** | `0` corrupt sectors across all 7 Red Book audio tracks (`05:38:40` to end, 44.1 kHz 16-bit signed LE stereo). |

> **Warning:** `../instaladores/IGNITION.BIN` contains **9 bad `0xDB`-filled dump sectors in Track 01** (`9860..9863` inside `LEVELS/JAPAN/JAPAN.TEX` and `10472..10476` inside `LEVELS/USA/USA.MSH`). **Never** extract Track 01 data files from `IGNITION.BIN`; always extract data from verified `game.gog` and extract Red Book music Tracks `02`–`08` from `IGNITION.BIN`.

---

## 3. Target Architecture (`port/`)

`port/` starts empty inside this repository (`RacingDynamite-port/port/`) with the pure platform-independent engine in `port/core/`:

```text
port/
├── CMakeLists.txt                  # C++20, strict warnings, ASan/UBSan & ARM64 cross presets
├── core/                           # C++20 core with selected C sources (no OS, SDL or Win32 headers)
│   ├── include/rd/core/
│   │   ├── context.hpp             # EngineContext owning all subsystem state structs
│   │   ├── engine.hpp              # Step-driven API: init(), tick(), render_frame(), mix_audio(), shutdown()
│   │   ├── types.hpp               # <cstdint> types, alignment/endian-safe BinaryReader, 32-bit pool handles
│   │   └── hal/                    # Pure C++20 Hardware/OS Abstraction Layer injected into EngineContext
│   │       ├── vfs.hpp             #   IFileSystem (case-insensitive lookup, '\' -> '/', user save dir)
│   │       ├── video.hpp           #   IVideoOutput (8-bit indexed frame + 256-entry RGB palette)
│   │       ├── audio.hpp           #   IAudioOutput (PCM pull/push) + ICdAudio (MSF TOC + track playback)
│   │       ├── input.hpp           #   IInputSource (PC scancode events, held bitset, gamepad/joystick axes)
│   │       ├── clock.hpp           #   IClock (monotonic ticks; deterministic fixed-step clock in headless mode)
│   │       └── network.hpp         #   INetworkTransport (offline stub initially; UDP/ENet later)
│   └── src/
│       ├── foundation/             # mem pools, random, log, VFS path helpers, file wrappers, chunk_input
│       ├── math/                   # scalar_math, vector_math, math3d
│       ├── gfx/                    # color, font (LFT), RAM SurfaceBuffer (replaces DirectDraw),
│       │                           # graphics_resources, 3DS/mesh/TGA readers, sprite storage, renderer, lisa3d
│       ├── audio/                  # WAV/PAT/XI decoders, virtual voice cursor, software audio_voice_mixer
│       ├── input/                  # Keyboard repeat, cheat/hotkey polling, joystick/gamepad axis curves
│       ├── track/                  # track_placements, track_spline_load, pos_animation, weather_init
│       ├── race/                   # All 30 race_* modules: physics, AI, collisions, HUD, .GST ghosts, results
│       └── game/                   # game_state, menu (CDP video decoder, UI pages, 3D previews), inverted loop
├── backends/
│   ├── headless/                   # Deterministic clock, scripted input/.GST feeder, trace/frame/PCM dumper
│   └── sdl3/                       # Native Linux SDL3 (3.4.22) backend + debug Unix-domain inspector socket
├── apps/
│   ├── rd_headless/                # CLI deterministic oracle runner & regression harness
│   └── racing_dynamite/            # Playable native Linux executable
└── tests/                          # Unit + differential parity tests against Phase 1 traces & .GST ghosts
```

---

## 4. Six Mandatory Portability Rules (64-bit `LP64` Linux + ARM)

Every module ported into `port/core/` follows these six rules so the engine runs cleanly on 64-bit Linux (`x86_64`) now and `aarch64` / ARM32 later without a second rewrite:

1. **64-bit (`LP64`) Type & Pointer Safety**
   - Remove all `sizeof(void*) == 4` and `sizeof(long) == 4` static assertions ([`file.c`](../decomp/src/file.c), [`surface.c`](../decomp/src/surface.c)). On 64-bit Linux (`LP64`), `long` is **8 bytes** — use explicit `<cstdint>` types (`int32_t`, `uint32_t`) everywhere.
   - Eliminate the ~1,206 `uint32_t` <-> pointer casts across [`lisa3d.c`](../decomp/src/lisa3d.c), [`renderer.c`](../decomp/src/renderer.c), [`menu.c`](../decomp/src/menu.c), [`race.c`](../decomp/src/race.c), and [`graphics_resources.c`](../decomp/src/graphics_resources.c): use typed pointers (`uint8_t*`, `const int32_t*`), `nullptr`, or **32-bit arena pool indices/handles** inside command buffers and spatial grid links.
2. **Alignment-Safe Binary I/O & Natural Struct Alignment (ARM & UBSan)**
   - As catalogued in [`docs/ghidra/structs.md`](ghidra/structs.md) and [`decomp/include/race_structures.h`](../decomp/include/race_structures.h), `IGN_WIN.EXE` packs many `double` fields onto **4-byte boundaries** (e.g., `RacerState` stride `0x484C` where `0x484C % 8 == 4`, plus `+0x03A4`, `+0x0534`, `+0x060C`; `RacerAiStats` `+0x6C`, `+0x74`; physics block `+0x0AC`).
   - Dereferencing `#pragma pack(1)` pointers triggers UBSan `misaligned-pointer-use` and can fault strict-alignment ARM instructions. Keep runtime C++ structs **naturally aligned in RAM**, and use `std::memcpy`-backed `BinaryReader` / `BinaryWriter` helpers (`read_u16_le`, `read_i32_le`, `read_f32_le`, `read_f64_le`) at every binary file, `.GST` ghost, network packet, and trace boundary.
3. **`char` Signedness Normalization (x86 vs. ARM ABI)**
   - Plain `char` is signed on x86 Linux but **unsigned by default on ARM Linux**. Ignition depends on signed byte lookups (font glyphs, delta-PCM audio). Use explicit `int8_t`/`uint8_t` for numeric byte data and compile `port/core` with `-fsigned-char`.
4. **Floating-Point & Integer Wrap Determinism**
   - Compile `port/core` with `-std=c++20 -ffp-contract=off -fno-fast-math -fno-strict-aliasing -fwrapv` so ARM64 does not fuse `a * b + c` into FMA and 32-bit signed overflow wraps identically to x86.
   - Preserve explicit `double` intermediates and parenthesization matching the three documented VC4.2 `/O2` ordering pins in [`symbol_renames.md`](symbol_renames.md): `Race_UpdateCameraSmoothing`, `Race_CaptureImpactParticles`, and `Menu_DrawTransitionWave`.
5. **Sanitize Win32 CRT, Hardware & Stack-Alias Quirks**
   - Guard null `FILE*` handles (e.g., original `File_GetSize` passing `NULL` to `ftell`/`fclose`, which crashes Linux `glibc`).
   - Guard integer divide-by-zero edge cases (`SIGFPE` on `x86_64` vs. silent `0` on `ARM64`).
   - Replace `Menu_ProcessControls`'s VC4.2 stack-frame alias (`scratch[numeric_cache]` at `EBP - 0x100` in [`menu.c`](../decomp/src/menu.c)) with an explicit persistent `int32_t numeric_cache = 0;` member inside `EngineContext::MenuState`.
6. **Inverted Main Loop & Pure-RAM Media Pipelines**
   - Invert `WinMain` ([`platform.c`](../decomp/src/platform.c)) and nested modal waits (CD prompt, loading loops) into an explicit frame-stepped `Engine::tick()`.
   - Replace `IDirectDrawSurface` ([`surface.c`](../decomp/src/surface.c)) with core-owned 8-bit RAM `SurfaceBuffer` + 256-entry RGB palette handed to `IVideoOutput::present()`.
   - Replace `IDirectSoundBuffer` ring locks ([`audio.c`](../decomp/src/audio.c)) with pull-based `AudioEngine::mix_frames(std::span<int16_t>)`, Win32 MCI calls with `ICdAudio`, and `timeSetEvent` callbacks ([`input.c`](../decomp/src/input.c)) with deterministic `IClock`-driven input ticks.

---

## 5. Phased Execution Roadmap

### Phase 1 — Preliminary: CDEmu Mount, Asset/Music Extraction, Symbolic GDB, Memory Scanner & Flight Recorder *(active)*
- **`tools/port_cd.py` + `tools/port_play.py`**:
  - Parse `IGNITION.CUE`, verify live Linux CD-ROM TOC ioctls (`CDROMREADTOCHDR` / `CDROMREADTOCENTRY`) on `/dev/srX`, resolve `/dev/srX` via sysfs when `sg` is unloaded, configure isolated gameplay Wine prefixes (`build/play-wine`, never `runtime/wine-msvc420`) with `dosdevices/d:` + `d::` and `HKLM\Software\Wine\Drives` `"d:"="cdrom"`.
  - Provide `probe-mci` (VC4.2 Win32 probe confirming Wine 11.23 `mcicda.dll` reports media present, 8 tracks, MSF positions, and optional playback test).
  - Provide `extract` writing untracked `build/port-assets/`: Track 01 assets from clean `game.gog`, lossless `.flac` Red Book audio Tracks `02`–`08` from `IGNITION.BIN`, and exact 75-fps MSF `toc.json`.
  - Wire `--cd-cue` (defaulting to `../instaladores/IGNITION.CUE` when present) and `--no-cd` into `tools/port_play.py`.
- **`tools/port_state_schema.py`**:
  - Load all 1,152 functions from `tracking/records/functions/*.jsonl` and 2,865 globals from `decomp/matching.json` (plus `link.map` resolution for `--target build`).
  - Define typed struct field views matching [`structs.md`](ghidra/structs.md) and [`race_structures.h`](../decomp/include/race_structures.h) (`RacerState` stride `0x484C`, `RacerPhysics` stride `0x1D0`, `ChaseCameraConfig` stride `0xC8`, `RacerAiStats` stride `0x7C`, `GfxSurfaceRecord` size `48`), plus `resolve_address(va)` mapping raw addresses back to `symbol + offset` / field names.
- **`tools/port_gdb.py`**:
  - Assemble a genuine 32-bit `elf32-i386` symbol-only overlay (`build/gdb/ign_win_symbols.elf`) using `clang --target=i386-pc-linux-gnu` + `ld.lld`, plus `build/gdb/ign_win.gdb` with Python commands (`rd-state`, `rd-racer`, `rd-cd`, `rd-surface`) for attaching `/usr/bin/gdb` to `winedbg --gdb --no-start IGN_WIN.EXE`.
- **`tools/port_memscan.py`**:
  - Unified live memory scanner & symbol watcher supporting `IGN_WIN.EXE` / C89 `Ign_win.exe` (via `build/diag-bin/memhelper.exe` using `ReadProcessMemory`/`VirtualQueryEx`) and future `port/core` debug builds (Unix-domain socket protocol + `prctl(PR_SET_PTRACER, PR_SET_PTRACER_ANY)`).
  - Modes: `lookup`, `snapshot`, `watch`, and interactive/scripted `scan` (`exact`, `changed`, `unchanged`, `increased`, `decreased`) with automatic symbol/field annotation.
- **`tools/port_trace.py`**:
  - Breakpoint-synchronized flight recorder (`build/diag-bin/tracer.exe`) spawning `IGN_WIN.EXE` under `DEBUG_ONLY_THIS_PROCESS` using x86 hardware execution breakpoints (`DR0..DR3` + Resume Flag `RF = 0x10000` so code bytes are never patched) to dump per-tick NDJSON snapshots (scalars, racer/physics/AI/camera/surface structs, CD state).
  - `diff` subcommand reporting the exact first diverging tick index, breakpoint site, field path, expected value, and actual value (with optional `--float-eps`).
- **Exit Gate**: Verified `build/port-assets/` (`toc.json`, 7 valid FLAC tracks, clean `JAPAN.TEX`), `probe-mci` confirming 8 tracks via Wine `mcicda.dll`, symbolic GDB resolving canonical symbols, live `port_memscan.py` lookups/scans, and recorded + diff-verified `.ndjson` baseline trace from `IGN_WIN.EXE`.

### Phase 2 — Repository Guardrails for `port/`
- [`tools/port_check.py`](../tools/port_check.py): add `'port'` to `ROOT_DIRS`, `'.hpp'`/`'.cmake'` to `SUFFIXES`, and a separate `MAX_PORT = 15_000_000` tracked-source budget.
- [`tools/port_private.py`](../tools/port_private.py): add `port/` to `fast_non_decomp_paths` so `port/`-only commits reuse `HEAD`'s verified C89 proof.
- [`.gitignore`](../.gitignore): ignore `port/build*/` and `build/port-assets/` (and `build/diag-bin/`, `build/gdb/` if not already covered by `build/`).

### Phase 3 — C++20 `port/core` Scaffolding & Debug Socket
- Create `port/CMakeLists.txt` (CMake + Ninja, `clang++`/`g++`, ASan+UBSan and ARM64 cross-compile presets).
- Implement `rd::EngineContext`, `rd::Engine`, `rd::BinaryReader`, all six `rd::hal::*` interfaces, `port/backends/headless`, `port/apps/rd_headless`, and `port/tests`.
- Wire the headless/debug Unix-domain socket directly into `tools/port_memscan.py` and `tools/port_trace.py` from Day 1.
- **Exit Gate**: Clean C++20 build and unit tests passing under ASan+UBSan.

### Phase 4 — Foundation, Case-Insensitive VFS, Math & 20 Documented Format Loaders
- Port `mem`, `random`, `log`, `chunk_input`, `file`, case-insensitive POSIX VFS (`\` -> `/`), `scalar_math`, `vector_math`, `math3d`, and all asset loaders verified against all 20 specs in [`docs/formats/`](formats/), specifically preserving documented Windows behaviors:
  - `.PIC` `0x9500` header & signed dimension sign-extension ([pic.md](formats/pic.md))
  - `ENGINE.INF` swapped pitch/volume order + `pitch * 600 + 20000` Hz & `-1` amplitude offset ([inf.md](formats/inf.md))
  - `.TRI` 4-byte header skipped by `Race_LoadTrackSplines` ([tri.md](formats/tri.md))
  - `ign_win.btz` preserving the 9 provably write-only default slots ([btz.md](formats/btz.md))
- **Exit Gate**: Decoded assets from `build/port-assets/data/` match `IGN_WIN.EXE` memory dumps and C89 reference digests under ASan+UBSan.

### Phase 5 — Software Graphics Pipeline (`SurfaceBuffer`, `renderer`, `lisa3d`)
- Implement pure-RAM 8-bit `SurfaceBuffer` (`320x200` / `640x480`) + 256-entry RGB palette.
- Port `color`, `font` (`.LFT`), `graphics_dispatch`, `graphics_resources`, sprite packing/tables, `renderer`, and `lisa3d` (converting all ~1,206 32-bit pointer casts to typed pointers / 32-bit arena handles).
- **Exit Gate**: Headless 2D/3D rendered indexed framebuffers and palettes match Phase 1 traces pixel-for-pixel.

The [sprite packing comparison](../port/tests/replay_packing.py) checks
the original Windows page layout, copied pixels, handle reuse and release
order against the live Linux atlas. The [descriptor comparison](../port/tests/replay_descriptors.py)
checks the lifetime of borrowed and owned sprite data. After building
`rd_phase5_tests`, run

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_packing.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_descriptors.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sprites.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_surface_ops.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_surface_banks.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_surface_modes.py
```

The [Lisa3D grid and camera tests](../port/tests/test_phase5b_lisa3d.cpp) cover object
reuse, region filtering and the two projection tests in
[the Windows reference](../decomp/src/lisa3d.c). With local retail assets,
`port/build-san/rd_phase5b_tests` also checks radius totals and the order of
orthographic candidates for all seven tracks. The fixture enables every placement
at once and uses a fixed camera. The same suite checks the RGB666 table, four
filtered levels and four expanded strips for the first Austria texture page.
The expected values come from a nearest-color search and the C filters with
host allocations.

[Vertex projection](../port/core/src/gfx/lisa/lisa_transform.cpp) and
[scene command generation](../port/core/src/gfx/lisa/lisa_scene.cpp) now feed a
depth-ordered list of packet indices. The tests compare four projection cases
against the C transform routines and exercise mixed procedural records, including
the adaptive opcode 21 handler that keeps its depth bias for following opcode 17
records. As in [Lisa_SelectScenePolygonHandlers](../decomp/src/lisa3d.c#L8094),
the scene selects adaptive batches across all sheets after generating expanded
mipmaps. The C++ flag `textures.expansion_enabled` corresponds to zero in
the original expansion mode. A plain sheet in that scene still uses its own
base pixels. Tests exercise both modes with perspective on and off and check
the resulting depth order, including a culled opcode 21. Separate procedural
records check the lookup tables used by both billboards and the shadow triangle
at the pixel level.

The retail command check bypasses automatic orientation and culling,
submits all placements in file order and checks projected vertices and selected
packet fields against an independent integer calculation. The [primitive rasterizer](../port/core/src/gfx/lisa/lisa_raster_prim.cpp)
accepts either that list or a sequence of manual packets. It supports clears,
points, lines and untextured triangles (0–2, 11–13, 15–16 and 19). The
[framebuffer tests](../port/tests/test_phase5b_raster.cpp) use 1,024 deterministic
48×32 frames per opcode with expected checksums from the C handlers except
for opcode 21, which uses the original Windows rasterizer. These
include the shaded triangle's single rightmost pixel on an inverted final span.
A narrow clear fills just the clipped width to avoid the original block counter
underflow. Invalid dimensions fail initialization.

[Affine sampling](../port/core/src/gfx/lisa/lisa_raster_tex.cpp) handles transformed
quads, opaque, composited and wrapped triangles (7, 17, 18 and 22).
[Perspective sampling](../port/core/src/gfx/lisa/lisa_raster_perspective.cpp)
handles 20 and 21 in 16-pixel blocks with separate opaque and blended tails.
The renderer rejects missing pages and zero perspective depths, skips samples
outside short texture pages and clamps flat tops to the viewport. Equal-Y
perspective triangles draw nothing.

#### Fixed-camera Windows replay

With the authenticated Windows executable and extracted retail data under
`build/port-assets/data`, run these commands from the active checkout.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_phase5b_tests rd_raster_tests && port/build-san/rd_raster_tests'
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_lisa.py
```

The [replay](../port/tests/replay_lisa.py) runs the C++ retail fixture and
passes each ordered packet list to the original `Lisa_ExecuteRasterCommands`
under Unicorn. It initializes the Windows tables and binds the track textures
and lookup tables in emulated memory. For each 320×200 scene it compares every
pixel after [presentation](../port/core/src/gfx/surface_system.cpp#L265)
and all 256 RGB triples against the palette prepared by
`Gfx_SurfaceSetPaletteNative` just before the DirectDraw call. The seven tracks
run with perspective enabled and disabled. The packet export lives in launcher
scratch for the duration of the test.

The Windows blended row loop restores the saved x87 control word at
`0x454467`. The opaque loop reloads the 24-bit setting at `0x4540F8`.
The portable renderer uses binary64 intermediates after the first sampled
blended row of each phase, preserving the binary32 spills. This resolves two
pixel differences on Japan and one on USA. Binary64 approximates x87 extended
precision. The replay verifies these fixtures only. It shares the C++ scene
packets and does not cover Windows scene generation, live gameplay or the
DirectDraw display.

### Phase 6 — Software Audio Mixer, `ICdAudio` & Input
- Port `audio_voice_mixer` and portable `audio` core (`mix_frames()`), wire CD state (`Audio_InitCDTracks`, `Audio_CheckCDMediaPresent`, `Audio_SeekCDTrack`) to `ICdAudio` backed by `toc.json` + lossless Tracks `02`–`08`, and port `input` + `joystick` onto `IInputSource` + `IClock`.
- **Exit Gate**: Mixer PCM output, active voice tables, and CD track/MSF transitions match Phase 1 traces.

#### Software mixer replay

[Engine::mix_audio](../port/core/src/engine.cpp) pulls signed 16-bit stereo
from the [voice pool](../port/core/src/audio/mixer.cpp). Startup uses the two
audible voices from [menu initialization](../decomp/src/menu.c#L1019) and the
output device rate, falling back to 22,050 Hz without a device. Each tick has
`sample_rate / 100` frames rounded down. Partial pulls share a pending tick.
The original [voice kernel](../decomp/src/audio_voice_mixer.c) indexes source
bytes, advances a 32.32 cursor and adds pairs of samples with carry. Both
output channels receive the common mix. Voices outside the audible set
advance on the independent tick divisor in [Audio_ProcessVoiceList](../decomp/src/audio.c#L1222).

Run the sanitizer tests and the [Windows comparison](../port/tests/replay_audio.py)
from the active checkout.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_audio_tests && port/build-san/rd_audio_tests'
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_audio.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_mixer.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sound_system.py
```

The comparison calls the authenticated executable's volume table builder and
pool mixer in Unicorn for 16 ticks each at 22,050, 44,100 and 48,000 Hz. It
checks every stereo sample, active slot order, integer and fractional cursors,
frequencies and loop counts. Four extra ticks compare a full 256-voice
pool, including release and reuse of 86 slots. See the [pool review](linux_inventory.md#voice-allocation-and-priority)
for limits on priority overflow and native links. The separate retail check plays decoded samples
at unity pitch and checks gain and channel duplication. The portable mixer
rejects invalid loops and steps of 16 or more source bytes per frame. It
keeps generation bits separate from the slot and bounds priority lookups
to the sample descriptor. The [mixer comparison](linux_inventory.md#software-mixing-and-output)
covers all eight PCM formats, separate channel flags and the original
kernel with odd and even loop lengths. Device timing and physical
playback need independent checks.

#### CD playback and verification

The [headless CD backend](../port/backends/headless/cd_audio.cpp) uses
libsndfile and nlohmann/json. Both build paths use `pkg-config` to locate
`sndfile` and `nlohmann_json`. The core uses only the
[CD audio interface](../port/core/include/rd/core/hal/audio.hpp).

The backend reads `build/port-assets/toc.json` and streams stereo 44,100 Hz
16-bit FLAC from `music/track02.flac` through `music/track08.flac` alongside
that manifest. Without a kernel TOC, it derives positions from the recorded
CUE entries, the 150-sector lead-in and the explicit data-to-audio pregap.
Each CD sector holds 588 stereo sample frames. The extractor skips six silent
150-sector gaps before tracks 03–08. Playback restores them to maintain the
absolute disc clock. Track 01 is seekable data and cannot be played as audio.

From the active checkout, build and compare the decoded output with the local
disc image. The optional disc check reads the retail image starting at file
sector 25390 and compares all 85,903,272 stereo frames through track 08.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_audio_tests && port/build-san/rd_audio_tests'
python ../run-build-scratch.py -- port/build-san/rd_audio_tests --disc-image ../instaladores/IGNITION.BIN
```

For a ten-second playback trace, choose a new WAV path. Each tick records
the position before pulling the next 16 ms of audio.

```sh
python ../run-build-scratch.py -- port/build-san/rd_headless --cd-track 2 --ticks 625 --wav-out build/track02-preview.wav --trace-out build/traces/track02.ndjson
```

The [engine](../port/core/src/engine.cpp) supports track seeks, inclusive
ranges, stop and resume. It reports transport failures and bounds both
range endpoints. A stop preserves the fractional cursor. Playback at other
device rates uses linear interpolation and mixes with effects using signed
saturation. The disc comparison covers native-rate output. Live Windows MCI
timing and physical device playback remain unverified.

#### Keyboard replay and joystick controls

Each engine tick supplies the low 32 bits of the frame clock to
[InputState](../port/core/src/input/input.cpp). Held keys accumulate time
before the next 32 buffered events. The Windows startup calls omit both
timing arguments, so the portable defaults are a 400 ms delay and a 50 ms
interval. The first repeat occurs at 450 ms. Use `set_repeat` to override
both values after engine initialization.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_input_tests && port/build-san/rd_input_tests && uv run --frozen python -B port/tests/replay_input.py'
```

The [replay](../port/tests/replay_input.py) supplies a simulated DirectInput
device to the original Windows poll routine. Each of four timing profiles
covers 23 frames. It compares all 256 held flags, press edges, repeat events
and counters plus the 64 bytes of mirrored character history. Cases include
clock wrap, same-frame release, duplicate presses and overflowing a batch.
This exercises successful device reads only.

The headless source accepts queued scan codes and two normalized devices.
The portable adapter combines brake minus throttle into one signed Y axis
and uses the HAL button mask. Unit tests cover split-screen routing,
cosine steering, automatic acceleration and the manual gear latch. The [race replay](#joystick-driving) covers driving.
Menu navigation now runs the joystick loop from `Menu_Tick` for enabled devices.
Buttons 0 and 1 confirm and cancel. Each axis must return within 25 units of
center before another movement. Each player controls their own car selection.
The [menu joystick replay](../port/tests/replay_menu_joystick.py) compares all
256 press bytes and eight retained latch values across 2,352 Windows polls.
The SDL test exercises a virtual joystick through the engine. Physical device
calibration and unplugging real controllers during play remain unverified.

### Phase 7 — Menus, Track Loading & Full Race Simulation (Milestone 1A: Headless Core)

**Reopened.** Track missing behavior and comparisons in the [Linux inventory](linux_inventory.md).

- Port `game_state`, `menu` (including `.CDP` video decoder and explicit `MenuState::numeric_cache`), `track_placements`, `track_spline_load`, `pos_animation`, `weather_init`, all 30 `race_*` modules, `.GST` ghost load/save, and the inverted main loop (`NullNetworkTransport` for offline play).
- **Exit Gate**: `rd_headless` boots `build/port-assets/`, navigates menus, runs full races, replays original `.GST` ghosts, and passes `port_trace.py diff` + [`tools/port_ghost_diff.py`](../tools/port_ghost_diff.py) with zero ASan/UBSan findings.

#### Axle motion and shared math

The [Windows collision coordinator](../decomp/src/race_collision_coordinator.c)
computes rear slip relative to the body heading and front slip relative to
the heading plus steering at offset `0xac`. Both differences use
`Math_WrapRange`. The native [driving code](../port/core/src/race/driving.cpp)
calls the same C routine. The [math comparison](../port/tests/replay_math.py)
checks numeric results with x87 control word `0x027f`. The steering and skid
comparisons cover the inputs and effects separately. A continuous comparison
of both axle trajectories is still needed.

#### Skid marks and tire smoke

[The skid comparison](../port/tests/replay_skids.py) drives both axles
through the original vehicle effects code at `0x42bc80` with the live RNG.
It checks activation, cached corners, the 700-slot cursor wrap, mesh words
and smoke parameters. It supplies slip angles and surface IDs directly.
The live race derives these inputs from axle motion and ground samples.
Their timing and the skid sound still need an in-race comparison.

#### Environmental particles

The race clock advances environmental sources before the volcano sources.
[The comparison](../port/tests/replay_environment.py) checks timer gates,
random state, fixed-point position and velocity, drag, gravity, sprite,
frame rate, size, growth and lifetime against Windows at `0x42acb0`.
It covers smoke and scenery switches, including the championship override,
and the time trial animation filter. It uses one stationary source at a time.
Final visibility and overlapping effects need a live frame comparison.

#### Full headless races

The [full race replay](../port/tests/replay_full_races.py) starts
`rd_headless` at the menu for the Canada championship opener and each
of the seven single races. `--auto-drive` assigns player one the normal
AI controller after the roster loads. The split-screen Canada run uses
`--auto-drive-both` to drive both local cars through three laps and check
the transition from two viewports to one. These options leave lap gates, collisions,
physics, standings and finish timing active. `--until-results` includes
the first results frame in the trace, then stops. It returns an error if
the run ends earlier. Its default limit is 25,000 ticks. Use `--ticks`
to choose another limit. These options reject ghost playback inputs.

The replay checks the selected mode, track, countdown, three lap changes,
finish delay, rank, changing viewport hashes and a results screenshot.
It also checks the championship WAV duration and audio activity mid-race.
The trace reports mode under `race_setup`, the finish timer under
`race_clock` and recoveries per car. These are portable integration
checks. Only the startup trace and individual Windows replays below
compare with the original executable.

Run the three headless checks together from the repository root.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san -j6 rd_headless
  export UBSAN_OPTIONS=halt_on_error=1
  uv run --frozen python -B port/tests/replay_startup.py
  uv run --frozen python -B port/tests/replay_full_races.py
  uv run --frozen python -B port/tests/replay_ghost.py --render
'
```

For just the championship opener, run

```sh
python ../run-build-scratch.py -- sh -ec '
  port/build-san/rd_headless --auto-drive --until-results \
    --tap 28 --tap 28 --tap 28 --tap 28 \
    --trace-out "$RACING_BUILD_SCRATCH/race.ndjson"
  tail -1 "$RACING_BUILD_SCRATCH/race.ndjson"
'
```

#### Startup trace comparison

The [startup comparison](../port/tests/replay_startup.py) reads the frame
clock from `build/traces/baseline_original.ndjson`. It feeds that clock
and the event limit to `rd_headless --startup-trace build/port-assets`
on standard input as JSON, for example
`{"clock_ms":[78,238],"limit":7}`. The engine emits NDJSON at entry to
Game_ProcessFrame, Audio_CheckCDMediaPresent, Audio_InitCDTracks and
Menu_Tick. The normal `--trace-out` stream still includes detailed portable
menu and race state at the end of each tick.

The [platform adapter](../port/game_time.py) compiles Game_InitState and
the graphics and input startup and shutdown routines. The
[subsystem comparison](../port/tests/replay_subsystems.py) exercises
dispatch order and failure handling separately from the startup trace.
The media probe always runs. Only a present disc triggers track discovery.
Both paths enter the menu, including when the file backend finds no readable
music table. The replay compares eight Windows state transitions and tests
insertion, repeated probes during playback, a changed track layout, invalid
JSON, removal and engine reuse. The comparison of startup state supplies the
device replies separately from the recorded hardware trace.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_startup.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_subsystems.py
python ../run-build-scratch.py -- sh -ec '
  uv run --frozen python -B tools/port_cd.py probe-mci --prefix "$RACING_BUILD_SCRATCH/cd-wine"
'
```

With the original eight-track TOC, the independent Wine/CDEmu probe
reports idle position `127:00:00` and track zero. The backend exposes this
status until the first seek, separately from the playback cursor. Track
one starts at frame 150. The comparison uses `tools/port_trace.py diff`
on all 20 events, including CD state and surface dimensions. It verifies
that changing the clock or substituting a two-track disc causes divergence.
This capture ends in the menu. Race, input and framebuffer parity require
separate evidence.

#### Headless menu navigation

[MenuState](../port/core/src/menu/controls.cpp) starts on the language page
and consumes press edges in scan-code order. The Windows configuration
[binds the menu controls to these edges](../decomp/src/menu.c#L13109).
Selections persist when returning from submenus. The trace uses zero-based
indices from [the first page array](../decomp/src/menu.c#L7118), with 24
for language, 23 for the main menu and 18 for race mode. The callback field
reports a forward route callback number for one tick.

Each `--tap` takes a decimal PC scan code and supplies one pressed tick and
one released tick. With taps, the default run ends after the final release.
An explicit `--ticks` overrides this duration. The example enters the main
menu, chooses single player and moves down one race mode.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_core_tests && port/build-san/rd_core_tests'
python ../run-build-scratch.py -- sh -ec 'port/build-san/rd_headless --tap 28 --tap 28 --tap 208 --trace-out "$RACING_BUILD_SCRATCH/menu.jsonl" && cat "$RACING_BUILD_SCRATCH/menu.jsonl"'
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_menu.py
```

The [Windows replay](../port/tests/replay_menu.py) builds paths from the
25 retail route rows and exercises ten additional sequences. It compares
page, selection, depth, selected numeric value, input delay and forward route callback
over 932 ticks, including a repeat without a disc. The Windows test runs
the CD limit branch of `Menu_DrawPageFrame` before the controls. The
selector wraps to eight with the disc and seven without it. The offline lobby blocks progression. The comparison uses
the original control loop, page transitions and non-root page key handler
with fresh settings. It bypasses the intro, drawing, cheat detection, audio,
fades and callback effects. Complete rendering, editors and network
sessions remain open. The separate startup replay covers race and quit confirmations.

#### Menu settings

The [headless menu](../port/core/src/menu/settings.cpp) uses the existing
[BTZ codec](../port/core/src/formats/persistence_formats.cpp) to import
and export 1,431-byte version 30 `ign_win.btz` files. Without input it starts
with Windows defaults, including both record tables for each track.
The selector offers four languages. The loader also accepts saved German
and French profiles, as verified against Windows startup.
`--settings-in FILE` loads before the first tick. Invalid sizes, versions,
page selections or out-of-range menu values fail the import. This is
stricter than the original partial file reads. `--settings-out FILE` writes
a new file after the ticks. The headless app never saves automatically.

As in [Menu_InitConfiguration](../decomp/src/menu.c#L13069), loading derives
laps from the inverse count, limits the difficulty tier and resets the live
main cursor. Export keeps the saved main choice until entering the main menu.
After a completed race or quit confirmation, export includes the applied
settings. Local race teardown is implemented. The native application saves profiles automatically as described under Phase 8.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless && uv run --frozen python -B port/tests/replay_settings.py'
```

The [settings replay](../port/tests/replay_settings.py) compares all bytes
against Windows initialization with simulated file reads and preview startup
disabled. It also tests a scripted volume change, record and unknown byte
preservation, invalid files and refusal to overwrite an existing file.

The [navigation replay](../port/tests/replay_navigation.py) checks route
destinations and the C control branches independently of drawing. Run it
with the sanitizer build of rd_input_tests. The [menu replay](../port/tests/replay_menu.py)
checks complete paths with rd_headless, including name editing and Back.

#### Offline race startup

The [engine](../port/core/src/engine.cpp) processes the race and quit callbacks
using a 28.8-unit delay at 36 units per second. With the fixed 16 ms clock
the transition completes 50 ticks after confirmation. Use an explicit tick
count to include that interval. Four Enter taps select a fresh championship.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_input_tests && uv run --frozen python -B port/tests/replay_race_start.py'
python ../run-build-scratch.py -- sh -ec 'port/build-san/rd_headless --tap 28 --tap 28 --tap 28 --tap 28 --ticks 60 --trace-out "$RACING_BUILD_SCRATCH/run.jsonl" && tail -1 "$RACING_BUILD_SCRATCH/run.jsonl"'
```

The [startup replay](../port/tests/replay_race_start.py) compares all 1,431
bytes after [Menu_ApplySettings](../decomp/src/menu.c#L1526) in 2,112 direct
comparisons and 12 menu routes. The [C adapter](../port/menu_reset.py)
uses the original driver tags, page selections and car mappings. Direct
comparisons vary the lobby value while live routes use offline state 2. Separate portable checks cover the delay, split-screen
and solo rosters, reversed steering bindings, championship track selection,
all seven retail tracks and missing assets. The timing check uses the fixed
clock and does not compare complete Windows frames.

[Race startup](../port/core/src/race/startup.cpp) reads the applied settings
in memory, builds the player list, and loads PLC, MSH and POS files.
The trace reports the next stage. Stage one publishes 2 with the menu
roster. Stage two constructs the road, vehicles, sound banks and scene,
then publishes 3. Stage three prepares animation and TRI spline data,
binds textures and the ghost, loads the SRF grid and switches display
mode before starting the local countdown or waiting for network peers.
It clears the stage number and marks the race as running.

#### Track loading screen

The [loading compositor](../port/core/src/race/loading.cpp) uses the track
PIC, COL and PAN files with the corner sprites and emblem from N_SYSGFX.PIC.
It builds two versions of the loading label with MENUBKG.DAT and the system
fonts. Each update restores the picture behind the label and shifts the
boundary between its blue and red versions. The renderer presents the
initial frame twice and then the original 18 progress values through 100.
The three stages end at 30, 70 and 100 percent.
They consume no extra simulation ticks. Standalone GST playback skips
the loading screen.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_loading.py
```

The replay builds the initial screen in Windows from the retail assets
and continues through all 18 progress updates. It compares the complete
label layer, both initial presentations and all subsequent pixels and
palettes for every track and language combination, totaling 840 frames.
Linux compiles the original C title and strip composition, restoration
loop, split calculation and shade calls. The host supplies native surfaces,
font callbacks, corner and cursor drawing and presentation. Stage durations
still need a separate comparison.

#### Road construction

The [portable road builder](../port/core/src/race/road.cpp) runs on a fresh
track before the engine publishes the roster. It recenters each road mesh in
placement order, weights vertical distance twice when choosing neighbors and
stores both rails at each fork. Negative lookup indices select the alternate
rail. The trace reports candidate and sequence counts as `road_candidates`
and `road_steps`.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_road_tests && port/build-san/rd_road_tests && uv run --frozen python -B port/tests/replay_road.py'
```

The [retail replay](../port/tests/replay_road.py) executes the Windows
[segment initializer](../decomp/src/race.c#L2661) and
[road builder](../decomp/src/race_road_sequence.c#L98) on the seven original
PLC/MSH pairs with a simulated allocator. It checks the segment attributes,
placement records and full mesh streams byte for byte. It checks forward,
alternate and lookup indices exactly and headings within 1e-12 radians.
The [startup replay](../port/tests/replay_race_start.py) also checks each
selected track's sequence length. These tests cover static road construction.
Vehicle motion, fork selection during driving and lap timing remain open.

#### Vehicle setup and starting grid

The [vehicle loader](../port/core/src/race/vehicles.cpp) reads `CARS/CARS.PLC`
and `CARS/CARS.MSH` before publishing the grid. It reserves human cars
before assigning opponents, normalizes body heights and offsets wheels
relative to each body. The [Windows setup](../decomp/src/race_vehicle_setup.c#L196)
uses the racer slot to position the initial axle points and the selected model
to calculate physics lengths. Torque tables follow the controller type in
each model's corresponding player slot.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_vehicle_tests && port/build-san/rd_vehicle_tests && uv run --frozen python -B port/tests/replay_vehicles.py'
```

The [vehicle replay](../port/tests/replay_vehicles.py) runs Windows vehicle
setup and [camera initialization](../decomp/src/race.c#L2746) with simulated
allocation and driver name formatting. It uses seven retail road origins and
four additional grids plus eight solo runs with different saved grid slots. Each x87 precision setting (53-bit and extended)
covers 65 racers and 125,400 torque samples. The comparison checks body
vertices, translated wheels, torque samples, opponent choices and rank
adjustments, grid positions, selected physics values and initial camera
coordinates. Integer values must match exactly. The absolute floating-point
tolerance is 1e-9. The fixtures use standard body heights and reversed grid
order. The headless trace uses the order from the applied settings.

The [vehicle adapter](../port/vehicle_pose.py) extracts the original C grid
placement from [race_vehicle_setup.c](../decomp/src/race_vehicle_setup.c).
The [grid replay](../port/tests/replay_vehicles.py) checks all eight saved
slots with one driver. The slot affects the initial rank, but only multi-car
grids use it for longitudinal and lateral offsets.

The [opponent replay](../port/tests/replay_opponents.py) compares 1,112
consecutive grids with Windows. The Linux adapter runs the C model selection
and rank logic, including repeated searches for an unreserved replacement.
The style override changes the sixth tuning parameter by model before the
spline loader copies its table. That change survives later races in the
same engine even if a local or network driver selects the model.

#### Offline scene construction

The [scene loader](../port/core/src/race/scene.cpp) loads the track palette
and texture sheets, builds the Lisa spatial grid and registers road objects
before applying scenery filters. It keeps placement indices stable for
checkpoints, animation and sound sources. The grid borrows mesh data from
the track and scene, so the engine clears it before releasing the world.
The trace reports `scene_objects` and `checkpoints` under `race_setup`.

Run from the repository root with the retail assets available.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_scene_tests && port/build-san/rd_scene_tests && uv run --frozen python -B port/tests/replay_scene.py'
```

The [replay](../port/tests/replay_scene.py) runs the Windows initializer
and scenery setup at 0x41B470 and 0x41CD70 using the Windows road tables, two fixed car poses and both
scenery settings on every track. It compares creation order, texture slots,
tags, road sections, attributes, grid insertion, positions, angles and five
source counts. The split-screen fixture includes model 7 and two detached
arrows. The C++ test also checks mipmap selection and preservation of the
previous scene when palette loading fails.

The scene comparison stops at stage 2 with `g_gameInRace` clear. It stubs
Lisa and audio services. It does not verify rendered pixels, special mesh
contents, the tall-car modifier, live camera motion, dynamics or sound.
Weather and sound sources still need per-tick updates and voice playback.

#### Track splines and ghost playback

The [spline builder](../port/core/src/race/road.cpp) reads TRI edge indices
from the recentered meshes. It preserves split order, skips markers and
merge sections, and applies the Canada section exception. The [Windows
replay](../port/tests/replay_splines.py) runs 0x414E40 with the original
rail lookup and centroid routine. The replay intercepts file access,
allocation, formatting, seeding and release. [The C adapter](../port/spline_c.py)
uses the original centroid filter, section search, heading calculations,
inset offsets and model tuning table. Linux supplies bounds checks, native
row access and aligned output arrays. At the 53-bit startup precision, both
rails of 1,365 sections, 1,532 centers and 5,516 searches match Windows. With
extended precision, 20 inset coordinates differ by one unit. All other
node fields match at both precisions. A separate check compares eight
tuning values on the second racer for all eleven models and four difficulty
levels, before the opponent style override.

The [scene replay](../port/tests/replay_scene.py) includes 700 detached
skid slots, 200 detached particle slots and nine weather objects per view
on Canada and Austria. It compares the POS cursors, angles and positions
after 36 Windows playback calls against one second of portable playback.
The [weather update](#race-weather) animates the meshes and controls ambient
sound. The [smoke update](#smoke-particles) uses the detached particle slots.

[Ghost playback](../port/core/src/race/replay.cpp) uses one record per
headless tick. With `--ghost-in FILE`, the default is all 21,600 records,
including finish padding. `--ghost-out FILE` writes the decoded recording
to a new file. This checks serialization independently of live driving.
`--render-ghost` renders a single standard car with a fixed trailing camera
and adds an indexed pixel hash to each trace row. The camera, timing and
car shading are viewer choices. The test checks the actual Lisa grid pose
against the recording and checks frame variation. Windows frame parity
remains open. See [time-trial recording](#time-trial-recording) for live capture.

Run from the repository root with the original recording and retail assets.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_road_tests rd_scene_tests && uv run --frozen python -B port/tests/replay_splines.py && uv run --frozen python -B port/tests/replay_scene.py && uv run --frozen python -B port/tests/replay_ghost.py --render'
```

#### Ground contacts

The [ground query](../port/core/src/race/ground.cpp) reads Lisa's current
visible objects. It tests projected triangles with wrapped integer arithmetic,
keeps the closest eligible plane and preserves the previous material gate
for special surfaces. Ghost playback probes the ground at the car origin
with a 50-unit margin and reports `ground_material` without correcting the
recorded pose. The wheel lists use handles and face indices.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_ground_tests && port/build-san/rd_ground_tests && uv run --frozen python -B port/tests/replay_ground.py'
```

The [comparison](../port/tests/replay_ground.py) uses the original executable
and the [Windows fixtures](../tests/ground_query/run.py). It covers 110
queries, including overlapping surfaces, margins, tilt and wheel lists.
The portable code rejects invalid mesh references and uses bounded reads.
The comparison excludes the null-object fault and writes beyond the native
candidate buffer. The C++ test checks consecutive hits and misses.

#### Countdown and starting grid

One tick after stage 2, offline menu starts enter the countdown with
`g_gameInRace` set. The [clock](../port/core/src/race/timing.cpp) samples
elapsed milliseconds at 36 units per second. Deltas below one unit carry
forward. A long sample advances the wall clock but supplies at most 10.8
units to the update. The normal start resets the race origin at 200 units.
The trace exposes `race_clock` and separate indexed `view_hashes` in player
order. Run the following from the repository root.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_input_tests rd_timing_tests rd_camera_tests && uv run --frozen python -B port/tests/replay_timing.py && uv run --frozen python -B port/tests/replay_camera.py && uv run --frozen python -B port/tests/replay_race_start.py'
```

The [clock comparison](../port/tests/replay_timing.py) executes Windows
timer, countdown, timing reset and lap updates at 53-bit precision for 1,327
samples. It counts and stubs the resolution change at split finish.
Linux restores the track palette and schedules a raster refresh on the
same update. The [camera
comparison](../port/tests/replay_camera.py) covers six extended-precision
fixtures, including negative road indices and frozen pitch. The final
distance update uses an extended intermediate and a binary64 rate.

[Grid rendering](../port/core/src/race/camera.cpp) uses the selected Lisa
raster size with player one on the right in split screen. The [startup
test](../port/tests/replay_race_start.py) checks 360 ticks after loading
for each of 11 starts, including countdown completion and changing
framebuffers. These checks do not establish complete Windows frame parity.
Local keyboard drivers and computer opponents can leave the grid.
The remaining HUD elements and results screen are in progress. Standalone ghost playback retains
its independent one-record-per-tick timing.

#### Rear view

Hold the eighth saved keyboard binding to look back. The defaults are
apostrophe (scan 40) and S (scan 31). Each driver switches to the reverse
position and yaw while keeping the current camera height and pitch.
Release the key to restore the forward view on the next simulation update.

The [viewport test](../port/tests/replay_views.py) checks both camera
poses against Windows in single and split screen. It then accelerates
one or two local cars, presses the keys separately and together and
compares each view’s pixel hash with a forward-only run. The test checks
that racer state stays identical and each view returns to its baseline.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_views.py
```

#### Wheel surfaces and lap crossings

[Wheel sampling](../port/core/src/race/ground.cpp) reads the SRF cells in
positive then negative Z order. It scores competing triangles by height,
gives materials 40 through 79 lower priority and retains the last packet
on a miss except for the material tag. The [ray comparison](../port/tests/replay_surface.py)
runs the Windows loader at 0x412670 and the query at 0x412FC0 using the
retail SRF files and recentered road meshes. All 29,139 sampled packets
matched on seven tracks, including 17,392 queries with multiple candidates.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_ground_tests rd_scene_tests && port/build-san/rd_ground_tests && uv run --frozen python -B port/tests/replay_surface.py && uv run --frozen python -B port/tests/replay_ghost.py'
```

Each racer trace includes four wheel materials, the current road section
and the quarter-track gate. The [ghost test](../port/tests/replay_ghost.py)
checks the three transitions independently against the recording's progress
word. For MOOSEJAW.GST they occur at zero-based records 3775, 7828 and
11448. Wheel rays use the previous pose because Windows samples surfaces
before integration and capture. GST omits speed, so the replay estimates
it from successive horizontal positions using 72 captures per simulated
second. This does not establish exact wheel heights, suspension forces or
full physics parity. It leaves recorded poses and exported bytes unchanged.

#### Vehicle dynamics

`RacerPhysics::integrate` advances horizontal position, velocity and yaw
by one 72 Hz step. The caller supplies engine force, steering, slope, grip
and airborne state. Windows samples forward speed before updating yaw.
The rounded quarter turn in the lateral projection is intentional.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_dynamics_tests && port/build-san/rd_dynamics_tests && uv run --frozen python -B port/tests/replay_dynamics.py'
```

The [replay](../port/tests/replay_dynamics.py) runs each of the nine Windows
integration fixtures for 72 consecutive steps. It compares ten doubles and
the traction flag at every step against `IGN_WIN.EXE` at `0x40e6b0`.
This covers airborne motion, grip, traction saturation, both yaw limits,
lateral resistance and drift. It exercises the integrator independently
of live controls, suspension and collision handling.

#### Vehicle powertrain

`RaceWorldState::update_powertrain` reads the current gear, speed and model
torque curve. It updates engine force, RPM, traction and low torque timers,
and the position bonus. The race loop supplies keyboard controls.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_dynamics_tests && port/build-san/rd_dynamics_tests && uv run --frozen python -B port/tests/replay_powertrain.py'
```

The [Windows comparison](../port/tests/replay_powertrain.py) matches eight
outputs bit for bit in 3,187 cases using constant and varying torque
curves at live x87 precision. The cases cover coasting, reverse, AI,
throttle remapping, skid RPM, sideways slip, boost timing and the finish
cutoff. The fixture supplies actual airborne state at offset `0x270`
independently of the skid flag at `0x298`. The
[engine-force and steering replays](linux_inventory.md#engine-force-and-steering)
also compare the inputs consumed by the integrator during a live race.

#### Keyboard driving

The [driving loop](../port/core/src/race/driving.cpp) accumulates half-unit
steps at 72 Hz. It samples the wheels before each step, derives grip and
tilt, advances local keyboard cars after the countdown, and updates their
body, wheels and shadow in the spatial grid. The control loop from
Game_StateDispatcher runs after physics, once for each whole tick with
a strict greater-than test. An update can sample controls more than once.
Local input, remote turbo and pending resets run in roster order before
scenery particles. Each local player
uses their own bindings. The trace includes the physics step count, signed
forward speed, grip and filtered steering angle.

The following run starts Canada, holds the accelerator through the start,
turns right and then brakes into reverse. Tick ranges start at zero and
exclude the end tick. Overlapping holds on the same key keep it pressed
until the last release. The temporary trace stays in launcher scratch.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless
  port/build-san/rd_headless --tap 28 --tap 28 --tap 28 --tap 28 --ticks 550 \
    --hold 200 380 470 --hold 205 447 457 --hold 208 470 540 \
    --trace-out "$RACING_BUILD_SCRATCH/drive.jsonl"
  uv run --frozen python -B port/tests/replay_driving.py
'
```

The [driving replay](../port/tests/replay_driving.py) checks both steering
directions, acceleration, braking, reverse, split-screen player two and
the rate of physics steps. It compares 128 steering updates with Windows
at `0x444c20`, supplying the portable trace's speed and grip. The full
trajectory has no Windows comparison yet.

#### Joystick driving

The [joystick replay](../port/tests/replay_joystick.py) compares 672 input
samples with the original Windows control sink at `0x442030`. It checks
steering, throttle, brake, turbo, rear view and manual gear changes for
both player slots, including shared buttons and the exact ±50 axis bounds.
The replay also starts Canada from the menu, selects the device on the
loaded roster and checks acceleration, steering, rear view and a held
downshift through the live race loop. Automatic selection runs before the
control sink for joystick drivers. The comparison stops at the sink and
does not verify the automatic gear curves or sound output.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_input_tests
  uv run --frozen python -B port/tests/replay_joystick.py
'
```

#### Road-edge suspension

The first four wheel rays determine lap progress and wall checks.
If any material exceeds 19, the solver repeats all four queries halfway
between the vehicle center and the original contacts. The inner rays then
supply grip, suspension and wheel effects. The trace keeps the first
materials in `wheel_materials` and the final ones in `suspension_materials`.
During the Canada wall test the third outer contact reports material 80
while the four inner contacts remain on material 1. Each change between the two
footprints resets the previous ground height for vertical integration.
When one to three wheels exceed suspension travel or meet wall materials,
the solver substitutes the previous ground height adjusted by vertical
velocity for those wheels. When all four fail that check, it uses the
four measured heights. The integer height delta must strictly exceed
the limit to trigger substitution. A missed local ray preserves its
previous packet material for this check while the raw result remains
available for grip and off-road detection.

The [suspension replay](../port/tests/replay_suspension.py) checks local
and remote contact responses with the same controlled surface inputs.
Remote drivers use the outer footprint, bypass the Japan height correction
and update grip even when no local controls are applied.

The [contact comparison](../port/tests/replay_contact.py) runs the Windows
physics tick at `0x424570` with ray results from the original Canada grid.
It checks both sets of materials, the wall and elevation flags, ground
height and both tilt angles at 117 poses near sections 83 and 84. There
are 89 inner passes, including 31 that change the material list. In these
cases the Windows lateral tilt uses a fixed track width while longitudinal
tilt uses the speed-scaled wheelbase. This differs from the C transcription
that scales both spans. The test covers valid surface hits. See [wreck recovery](#wreck-recovery)
for the outer wheel checks.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_scene_tests
  uv run --frozen python -B port/tests/replay_contact.py
'
```

#### Vertical motion

The [vertical solver](../port/remote_motion.py) from race.c runs during
countdown and driving. Positive vertical velocity points down. Each step
adds gravity, checks the ride height five units above ground, and applies
slope limits or landing rebound. The coordinator marks a car airborne
when it exceeds the ground height by more than 30 units. The trace reports
`ground_y`, `airborne` and the landing counter. On the default Canada grid,
the [driving test](../port/tests/replay_driving.py) follows the initial
drop through landing, counter expiry and settling. It checks the rendered
body and shadow descriptors against car and ground height respectively.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_dynamics_tests && port/build-san/rd_dynamics_tests && uv run --frozen python -B port/tests/replay_vertical.py && uv run --frozen python -B port/tests/replay_driving.py'
```

The [vertical replay](../port/tests/replay_vertical.py) compares 1,152
ordinary surface cases with Windows at `0x423aa0` using 53-bit precision.
It checks height, signed velocity, airborne state and the landing counter.
Twelve 180-step sequences cover descent, impact and rebound. Another 5,184
cases compare damage, speed, network signal, the three racer heights and
landing volume at surface, speed and slope boundaries. The Windows fixture
runs the particle publisher and checks admitted wreck packets with zero,
one and two free slots. It covers the post-finish height reset and intercepts
sound requests before mixing.

#### Water landings

On landing, the first wheel's material selects an explosion (100) or
water splash (101). On raised terrain, materials 20–29 and 110–130 also
trigger an explosion, while 30–39 and 130–150 trigger water. Both tests
run at 130. A filtered slope below −35 can trigger an explosion even on
water. Landing sound volume uses the vertical velocity after rebound.

A water wreck removes the car from the grid and emits six double-sided
panels. Each side is a separate animated mesh with two triangles. The
[water replay](../port/tests/replay_water.py) passes the twelve packets
from the Windows wreck routine at `0x4307b0` to the original quad updater
at `0x431d00`. It checks all 372 meshes over 31 updates, including texture
coordinates, anchor positions and expiry. The 80-step recovery comparison
uses a synthetic road triangle and checks car pose, reset flag and random
state. Windows rendering is stubbed, so these checks do not establish
pixel parity.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_scene_tests rd_dynamics_tests
  uv run --frozen python -B port/tests/replay_vertical.py
  uv run --frozen python -B port/tests/replay_water.py
'
```

#### Front wheels and body lean

Each live car rotates the front wheels around their hubs from the original
model vertices. The renderer keeps its existing mesh bindings. Returning
to center restores the original bytes, including after repeated turns.
Each physics step also projects changes in velocity onto the car axes.
The renderer uses the previous smoothed body angles for the body and the
model 7 attachment. The wheels retain the road angles. The next body angles
are computed after placement, with roll following the shorter arc.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_scene_tests rd_dynamics_tests && port/build-san/rd_scene_tests && uv run --frozen python -B port/tests/replay_lean.py'
```

The [comparison](../port/tests/replay_lean.py) checks 432 damping and
smoothing cases against Windows at `0x423f70` and `0x435350`, stopping at
the splash call. It checks 144 transformed vertex positions for both
front wheels of model 7 at `0x43d540` with spatial updates stubbed.
Wheel geometry records have a 12-byte stride.

Model 7 keeps the base of its attachment fixed. The three remaining
vertices follow 15%, 40% and 100% of the current longitudinal and lateral
lean. The tip sprite uses the full display dimensions even in split screen.
The same comparison checks all 140 bytes of the bound mesh after each
of the 432 updates. It cycles through all three resolutions using the
projection from Windows scene setup and compares the result of the
Windows acceleration routine.

#### Vehicle collisions

The [collision code](../port/core/src/race/collisions.cpp) tests pairs
after integration and before publishing horizontal positions. It rotates
each car's unscaled footprint, intersects edges, and uses the longest
contact span for the impact direction. Separating cars can register a
contact without a new impulse. The trace reports cumulative
`pair_contacts` and the most recent nonzero `last_impact` per racer.
Computer opponents continue driving after contact.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_dynamics_tests && port/build-san/rd_dynamics_tests && uv run --frozen python -B port/tests/replay_pairs.py && uv run --frozen python -B port/tests/replay_driving.py'
```

The [pair comparison](../port/tests/replay_pairs.py) runs the Windows
corner transform and contact routines at `0x40fee0` and `0x40f050`.
It checks both cars' positions, velocities, yaw rates, contact coordinates
and impact magnitudes in 540 cases. The [driving replay](../port/tests/replay_driving.py)
reverses into the approaching Canada field and checks the first two
impacts in the same lane while the opposite lane remains clear. The live check covers
ordinary impacts. Other wreck triggers, impact particles and general
impact sounds remain open.

When two eligible racers are less than 25 units apart on each horizontal
axis and less than 70 vertically, the car with the smaller vertical
velocity flattens. A tie selects the second car. The triggering pair
still exchanges momentum. The flattened car skips subsequent pair
contacts until recovery. At physics step 200 it checks for other racers
within 30 units on both horizontal axes and waits if blocked. Restoring
a grounded car gives it an upward impulse. The two transitions play
collision samples 6 and 7. Flattened cars can emit dark smoke through the recovery step.

The [mesh comparison](../port/tests/replay_lean.py) runs the original
`Race_ResetVehicleMesh` and `Race_UpdateVehicleObjects` with mesh publication,
audio and spatial relinking stubbed. It checks the flattened model 7 body
and four wheels. The executable swaps local Y and Z for the wheel vertices
before adding the wider hub offset. The test also checks the portable
trigger thresholds, tie handling, blocked recovery and restoration of all
five packed meshes. It does not compare the entire collision coordinator
or the two audio events with Windows.

#### Scenery hazards

When obstacle detail is enabled, the race checks the car center against
the horizontal triangles of the moving scenery. The USA has a launch
hazard that changes vertical velocity and yaw rate and plays sample 8
from its course bank. Two objects each in the USA and Brazil flatten
the car. Iceland has five staggered emitters. An active one can launch
a grounded car into a spin when it is within 80 units on both horizontal
axes and inside the footprint.

Fourteen type 300 placements can wreck a car across Canada, USA, CARIB,
Iceland and Japan. The placement type occupies the low twelve bits. Two
USA objects and one Japan object also carry visibility attributes. Iceland
checks for a car within 30 units of the object on all three axes before
the triangle test. A wreck starts at the car's rear point and current height.

During a spin, the chase camera holds its pitch target. The car follows
the spin angle directly. After step 80 the roll resets and normal body
smoothing resumes. The emitter clock runs separately from the physics
steps. USA emitters throw fragments with a random material from 4 to 10.
Iceland spins throw a fragment from the car with a shorter lifetime and
a different smoke texture. Both use a double-sided triangle. The smoke
rises by one fixed-point unit per step, while wreck trails scale their
rise by 1024. Lightning strikes and other wreck triggers remain open.

The [fragment replay](../port/tests/replay_fragments.py) feeds packets
from the original scenery and physics routines into the Windows flying
part updater at `0x42fc80`. It compares 60 USA and 30 Iceland updates,
including both triangle faces, position, rotation, random state and
25 smoke emissions. Another 96 updates cover trail acceptance, rejection
and sound requests, including seeds on either side of the sound cutoff.
The renderer calls are stubbed in Windows.

[Shape replay](../port/tests/replay_shapes.py) checks 1,872 particle
updates at three resolutions. The comparison follows smoke, sparks,
flares, dirt and orbiting sprites through removal. It exercises both ends
of the pool and velocities large enough to distinguish the integer and
floating-point drag calculations.

The [hazard comparison](../port/tests/replay_hazards.py) checks 212
emitter timers, phases and random states against Windows and compares
134 spin, bounce, flattening and recovery updates. The Windows physics
fixture supplies the ground code and a fixed random value. Twelve additional
cases check explosive and rolling wreck requests at integer and fractional heights. Separate
scene tests place a car at each of 24 hazard positions across six courses
and check the vertical cutoff. Another 1,520 probes
compare the loaded tracks with the Windows triangle routine at
`0x428730`, supplying one visible object to Windows per query. The tests
force the active phase for Iceland's spin triggers and apply the 80-unit
spin and 30-unit contact checks separately from the Windows triangles. They do not establish full race
timing, visibility, audio or frame parity.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_scene_tests rd_dynamics_tests
  uv run --frozen python -B port/tests/replay_hazards.py
  uv run --frozen python -B port/tests/replay_fragments.py
  uv run --frozen python -B port/tests/replay_shapes.py
'
```

#### Rolling wrecks

Austria has fourteen type 304 hazards. Contact starts a rolling wreck.
For the first 31 updates the car moves diagonally, slowing over the last
ten. It rises for ten updates and then falls, with pitch and roll increasing
each step. The horizontal return origin follows this drift while the saved
height stays fixed. At age 30 the car leaves the rendering grid. It uses
the same road return and clearance check as an explosive wreck.

The [hazard comparison](../port/tests/replay_hazards.py) supplies all
fourteen meshes to the Windows triangle routine in placement order.
It checks 686 positions including 378 hits. The test uses the initial
placements and does not compare camera visibility lists.
The [recovery comparison](../port/tests/replay_recovery.py) runs all
80 updates against Windows `0x432040` on a one-triangle road. It checks
pose, saved horizontal position, timer, random state, orbit emissions,
reset flag and removal and return of model 7 and its attachments. Windows
renderer and sound calls are intercepted. The portable grid is live.
The [full race replay](../port/tests/replay_full_races.py) also checks that
each rolling driver returns. Three opponents rolled and recovered on Austria.

#### Wreck recovery

The [recovery routine](../port/core/src/race/recovery.cpp) starts a wreck
when all four wheels miss the ground on either the outer or inner pass,
or when all four outer wheels report materials above 40 for six consecutive
grounded physics steps. The return takes 80
particle updates and waits at the last step if another car occupies the
landing area. A separate height check above 1800 resets the car directly.
The target uses the mean of road triangle corners two nodes ahead. Missing
alternate entries use the corresponding forward node to avoid a negative
index. That fallback has not been compared with Windows.

The [Windows comparison](../port/tests/replay_recovery.py) checks 82
isolated updates including a nearby car, a finished driver and the
finish override. It compares age, reset
flag, random state, particle count, car pose and camera offset. A separate
USA scene test runs the entire particle pool, checks 15 fragments, a flare
and ten orbiting sprites, then verifies vehicle restoration and expiry.
The full races below use AI for the local driver. All seven single races
reached results after three laps, with two resets in USA and one each in CARIB and Austria.
The forced USA test above exercises recovery independently.
The Canada championship opener finished sixth at tick 11668. These runs
check completion independently of Windows race timing.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san -j6 rd_scene_tests rd_camera_tests
  export UBSAN_OPTIONS=halt_on_error=1
  uv run --frozen python -B port/tests/replay_recovery.py
  for track in 0 1 2 3 4 5 6; do
    port/build-san/rd_camera_tests --finish-race "$track"
  done
  port/build-san/rd_camera_tests --finish-race
'
```

#### Smoke particles

The [particle update](../port/core/src/race/particles.cpp) draws smoke from
USA and Iceland emitters, rear tires on materials 4, 14 and 24, and
flattened cars. Each puff uses one of 200 reusable scene objects. The
renderer selects a rectangle from `SMOKE.TEX` or `DARKSMOK.TEX` and
publishes the current position before applying velocity and growth.

The [smoke comparison](../port/tests/replay_smoke.py) runs one example
from each source through the Windows sprite routine at `0x42e2e0`.
It compares 600 updates across three resolutions and four lifetimes, including the particle
state, object position and all 56 mesh bytes. The physics fixture restores
the original random generator for the flattened car. Separate checks
cover split-screen distance filtering, pool exhaustion, expiry and reuse.
At each resolution, two portable runs on the Canada grid check that adding
one puff changes pixels near the car. This does not compare a full frame with Windows.

A landing on surfaces 1, 3 or 4 in any of the first three material
banks produces four puffs before the tire smoke check. Each starts at
an axle center offset by the model’s wheel spacing and lasts 40 updates.
The [landing comparison](../port/tests/replay_landing.py) checks 120
puffs and 96 random generator states against Windows at `0x4338d0`.
It covers all eleven models, all 40 primary and fallback surface codes,
invalid contacts and the first landing update.

[Particle selection and dispatch](../port/particle_c.py) reuse the original
priority table, distance tests, wheel effects dispatcher and three emitters.
[Publisher replay](../port/tests/replay_publisher.py) compares slot choices,
smoke probability and the combined emission order against Windows. The
skid callback runs before the emitters and the ghost advances after the
last car.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_camera_tests rd_scene_tests rd_dynamics_tests
  uv run --frozen python -B port/tests/replay_publisher.py
  uv run --frozen python -B port/tests/replay_smoke.py
  uv run --frozen python -B port/tests/replay_landing.py
'
```

#### Loose dirt

On surfaces 6, 16 and 26, each grounded wheel above speed 5 throws two
particles. Each has four points that rotate together for 60 updates.
Wheel contacts select offsets in reverse model order. A full pool rejects
new dirt, but a smoke puff can replace the first dirt particle. The new
binding resets the rotation while the scene object remains linked.

The [dirt comparison](../port/tests/replay_dirt.py) passes the Windows
wheel routine’s output at `0x4333e0` to the original type 8 update at
`0x42ea60`. It compares 2,760 updates of 46 particles, including each
104-byte mesh, position, rotation, velocity and expiry. It uses the same
wheel offsets on both sides and checks the random state after each
emission attempt. The speed-15 case tests the binary64 intermediate used
at Windows startup precision. Separate scene checks fill
all 200 slots, replace a rotating object with smoke, verify unlinking and
check four projected pixels against the Canada shade table.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_scene_tests
  uv run --frozen python -B port/tests/replay_dirt.py
'
```

#### Track boundaries

When a wheel reports a wall material, the race loop gathers nearby
visible road triangles, cancels opposite edges within 16 units and tests
the remaining segments against the speed-scaled vehicle footprint.
The previous edge list is reused while both horizontal coordinates
stay within 150 units of the query. A contact needs at least two crossings.
The trace records `wall_contacts` and the last applied `wall_impact`.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_headless rd_dynamics_tests rd_ground_tests && uv run --frozen python -B port/tests/replay_walls.py && uv run --frozen python -B port/tests/replay_pairs.py && uv run --frozen python -B port/tests/replay_driving.py'
```

The [wall replay](../port/tests/replay_walls.py) compares nine edge lists
with Windows at `0x428b90` and 480 segment tests at `0x40f960`, including
angular velocity, impulse and separation. The live Canada run steers
into the boundary and checks all four wheels return to material 1.
These comparisons do not cover every track trajectory. The portable
edge search stays within the current triangle list, while Windows also
probes one extra scratch slot. Destructible scenery remains separate.

#### Race standings

The race loop [recalculates ranks](../port/core/src/race/timing.cpp) after
wheel and lap updates on each physics step. The starting order holds for
the first 250 elapsed units while the first driver remains active. After
that, lap count, absolute road section, quarter gate and a section timer
determine the score. Equal scores keep the original driver order. Ranks
start at one. The powertrain uses these ranks for its position bonus.

Crossing the finish line saves the current rank in `finish_position`.
Two drivers finishing in the same position trigger a time sort of the
entire field. New finish positions affect scoring on the following step.

```sh
python ../run-build-scratch.py -- sh -ec 'python port/configure_ninja.py --cxx clang++ && ninja -C port/build-san rd_timing_tests rd_ground_tests rd_headless && port/build-san/rd_timing_tests && port/build-san/rd_ground_tests && uv run --frozen python -B port/tests/replay_standings.py && uv run --frozen python -B port/tests/replay_driving.py'
```

The [standings replay](../port/tests/replay_standings.py) checks 480 fields
of one to eight cars against Windows at `0x440c90`. It includes the 250-unit
boundary, signed road sections, elimination scoring and a supplied ghost
progress threshold. The live [ghost trial](#live-ghost-opponent) uses this same comparison.
The trace reports `rank` and `finish_position`. Results screens and
elimination events are separate work.

#### Time-trial recording

Without `--ghost-in`, the headless option `--ghost-out FILE` exports the
first driver's live time trial to a new path. Mode 2 records a pose and
progress word after each physics step following the start signal. The trace
reports the number of samples as `race_clock.captured`. The following
command records a short Canada drive, replays the recorded portion and
checks the original capture routine.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless rd_timing_tests
  file="$RACING_BUILD_SCRATCH/trial.GST"
  port/build-san/rd_headless --tap 28 --tap 28 --tap 208 --tap 208 \
    --tap 28 --tap 205 --hold 28 28 29 --hold 28 30 31 --ticks 546 --hold 200 396 486 \
    --hold 205 463 473 --hold 208 486 541 --ghost-out "$file"
  port/build-san/rd_headless --ghost-in "$file" --ticks 134 --render-ghost
  uv run --frozen python -B port/tests/replay_capture.py
'
```

The [capture replay](../port/tests/replay_capture.py) checks all seven
16-bit words against Windows at `0x445c10` for 512 poses. It also checks
134 live poses, the header, padding, playback, byte-for-byte re-export
and refusal to overwrite an existing recording.

Explicit export accepts partial trials for debugging. It uses elapsed
race time in centiseconds, repeats the final pose with zero progress
through record 21,600 and retains the two zero padding bytes. Capture
stops at capacity. Empty runs produce an error.

At the end of the results fade, a solo trial with ghosts enabled retains
a run that beats the rival and any earlier session best for that track.
Reaching 21,600 samples disables automatic saving. A rematch loads the
winning ghost. After quitting to the menu, `--ghost-out FILE` exports the
retained run for the last completed trial. While a new run has samples,
the same option exports the live capture. Session records stay in memory
unless explicitly exported. No input file is overwritten.

The [save comparison](../port/tests/replay_save_trial.py) runs the Windows
save routine with a fresh capture buffer and the 53-bit precision setting.
It checks eight decisions including equality, a signed time and capacity,
and compares every byte of each file written. The camera test injects
three finishes to check a faster rematch, slower run, tie and menu exit.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_save_trial.py
python ../run-build-scratch.py -- port/build-san/rd_camera_tests
```

#### Computer drivers

The [controller](../port/core/src/race/ai.cpp) looks through up to six
spline gates, selects fork rails and adjusts steering for nearby cars.
It uses the signed road section for speed limits. Every second physics
step, the race loop applies cached inputs and gives one roster slot a
turn to recompute them. The fork generator uses the Windows CRT sequence
seeded from the first car's starting X coordinate.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless rd_ai_tests rd_timing_tests
  port/build-san/rd_ai_tests
  uv run --frozen python -B port/tests/replay_coordinator.py
  uv run --frozen python -B port/tests/replay_ai.py
  uv run --frozen python -B port/tests/replay_ai_courses.py
  uv run --frozen python -B port/tests/replay_ai_field.py
'
```

The [coordinator replay](../port/tests/replay_coordinator.py) checks the
C branch from Race_StepPhysicsFrame that selects automatic shifting,
new decisions or cached controls. The 1,944 cases vary the rotating
cursor, physics step, countdown, network role, gearbox, finish and
follow flags. A finished local driver retains physics and contacts.
The qualifying results transition gives the computer control of the
local car, including manual transmissions. Until its cursor turn, the
car uses the last inputs cached by the control sink.

The [AI replay](../port/tests/replay_ai.py) compares 191 decisions at the
Windows startup precision and repeats the original 105 at extended
precision. It runs `0x4134e0` using synthetic gates, the loader's track order
and controlled random draws. The C adapter shares the fork selection,
lookahead offsets and speed limits with race_ai_control.c. Checks at and
just above each tested braking threshold use startup precision. It checks eight state fields and four
control outputs. At high speed, the original x87 calculation scales
the pedal request by slope and curvature while keeping the target speed
fixed. The portable code follows the executable here.

The [course replay](../port/tests/replay_ai_courses.py) loads each retail
spline graph independently in Windows emulation and Linux. It compares six
controlled placements per drivable section and rail, including two passing
cases and a recovery case. The 9,390 comparisons require identical integer
controls, lookahead, state flags and random state. Floating state uses
absolute tolerance 1e-10 and relative tolerance 1e-12. Model and difficulty
vary while the eight tuning inputs stay fixed to isolate the controller.

The adapter also compiles heading blending, model steering and passing
from the C controller. Where the reconstruction disagrees, the executable
determines the passing sign and edge comparisons, blocked-ray target and
turn correction. Windows samples a height even at a one-byte spline
marker. Linux computes the equivalent bytes from the marker order in the
zeroed buffer. Retail surface tags outside the grip table contribute
effectively zero grip at the subtraction step. Linux handles these cases
without indexing outside the table.

The [field replay](../port/tests/replay_ai_field.py) uses actual grid and
spline tuning with six cars. Each of five computer drivers keeps its own
state and shares one random stream as they progress through every main
section. All 6,825 decisions and the seed after each one match Windows
on scripted positions. This isolates the controller from physics and
other random draws.

Live checks cover the five opponents through the opening turns on all
seven tracks. They measure the largest angular deviation from the grid
heading across ticks 400 through 899, including cars that turn back
toward their initial heading. A 14,400-tick Canada run with an idle local driver checks
that all five opponents complete three laps with distinct finish positions.
Full Windows trajectories, shared random draw order and recovery from
every off-road situation remain unverified.

#### Turbo

The [vehicle code](../port/core/src/race/vehicles.cpp) applies the current
burst before accepting another activation. A fresh press in the first
quarter second selects the launch burst. Standard turbo requires a full
charge and a running race. The default bindings are right Shift (54) and
Z (44). The trace includes `turbo_charge` and `turbo_active` for each car.
Modes 0, 1 and 2 indicate inactive, standard and launch respectively.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless rd_dynamics_tests rd_scene_tests
  uv run --frozen python -B port/tests/replay_turbo.py
  uv run --frozen python -B port/tests/replay_exhaust.py
  port/build-san/rd_headless --tap 28 --tap 28 --tap 28 --tap 28 --ticks 540 \
    --hold 200 380 540 --hold 54 410 420 --trace-out "$RACING_BUILD_SCRATCH/burst.jsonl"
'
```

The [turbo replay](../port/tests/replay_turbo.py) compares energy, mode,
engine force and both velocity components in 220 cases at Windows
`0x442ec0`. Live runs check launch and standard activation, exhaustion,
an attempted restart during recharge, full recovery and opponent use.
The [C adapter](../port/turbo.py) advances existing turbo before braking
and steering and dispatches new actions afterward. The mixer plays a
model-specific burst and a separate activation cue. Model 3 requests a
siren if its previous handle no longer resolves. The warning cooldown
decrements only on action 1. A charge above 100 on an idle update plays
the ready sound for player one or the second split-screen player before
clamping to 100.

The [exhaust comparison](../port/tests/replay_exhaust.py) captures Windows
packets from periodic exhaust, initial bursts and active trails at
0x444450, 0x443320 and 0x443640. It compares the random seed, counter,
texture, pose and mesh over 9,786 sprite updates in 59 cases. Model 8 checks
both pipes on eligible clock ticks before activation and separately checks
four chances during active turbo. Model 3 alternates two sets of four light
frames. The launch burst adds ten sprites when both counter bits in mask
0x0a are set. See the [inventory](linux_inventory.md#turbo-exhaust-and-burst-audio)
for the limits of these comparisons.

#### Road signs

The live 320×200 [race renderer](../port/core/src/race/camera.cpp)
loads `S_SIGNS.PIC` and draws a 14×14 tile at the top of each local
viewport. The signed road section selects the heading and placement.
The warning overrides a turn sign when the direction timer exceeds 25
and the previous signed section exceeds the current one. The trace
reports `wrong_way_timer` and `sign_tile` (−1 when hidden).

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless rd_camera_tests
  port/build-san/rd_camera_tests
  uv run --frozen python -B port/tests/replay_signs.py
'
```

The [sign replay](../port/tests/replay_signs.py) compares 360 Windows
timer updates and HUD draw choices, including both rails, mirrored turns,
flashing and suppression while counting down or after finishing. Live
checks cover one and two players. The camera tests check tile offsets
and transparent pixels. Full HUD pixel parity remains open.

#### Race panels

Compact, standard and wide gear and turbo sprites come from
`S_PANGFX.PIC`, `N_PANGFX.PIC` and the two `H_PAN` sheets respectively. The four countdown and start panels come from `N_PANGFX.PIC`
even at 320×200. The trace reports `gear_frame`, `turbo_icon` and
`start_panel` (−1 when hidden). The gear animation moves half a frame
per timing unit. The charge indicator flashes at different rates for
full charge and active or low turbo.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless rd_camera_tests
  port/build-san/rd_camera_tests
  uv run --frozen python -B port/tests/replay_panels.py
'
```

The [panel replay](../port/tests/replay_panels.py) compares 480 gear,
indicator and countdown updates with Windows and checks live starts
in solo and split screen. The camera tests check selected pixels on
both sides. Full pixel comparison and shake offsets remain open.

#### Race display modes

The [Windows mode setup](../decomp/src/race.c#L1863) rebuilds a 320×200,
640×480 or 800×600 race image. [Viewport scaling](../decomp/src/race.c#L1730)
sets horizontal coverage to 100%, 80%, 60% or 50%. The smallest size also
reduces height to 83%. Loading and menus remain at 320×200. The
[portable camera](../port/core/src/race/camera.cpp) changes raster dimensions
at countdown entry. Pause and results use centered artwork.

During a race, keypad plus and minus raise and lower resolution. On the main
keyboard, the equals key widens the view and minus shrinks it. The controls
also work while paused. Size changes stop when the finish timer starts.
Results use a full viewport while keeping the preferred size for the next
race. Leaving the race publishes both settings to the menu and profile.

The [display shortcut replay](../port/tests/replay_display_keys.py) checks
6,912 combinations of F12 and the four display keys, prior key, finish timer and initial mode
against Windows. [The adapter](../port/race_display.py) runs the original
C branches in order. Linux applies the final layout once before rendering.
The replay checks four complete Linux frames against runs initialized at
the target dimensions and drives all modes in solo and split races.
[The weather adapter](../port/weather_c.py) extracts the resolution palette
branch from race.c. A mode change restores the track colors and applies
the rain fade using half the first mesh's face count in active solo rain.
Changing viewport size alone preserves the current colors. The replay
compares 146 final palettes with the Windows resolution routine and tests
both shortcuts in paused solo and split races. Device upload timing during
mode switches still needs comparison.

The [Windows scene setup](../decomp/src/race_scene_init.c#L149) and
[HUD selector](../decomp/src/race.c#L149) choose instruments based on
resolution, size and split screen. At full size a solo 320×200 race uses
standard instruments while higher resolutions use wide ones.
The [video mode replay](../port/tests/replay_video_modes.py) selects all
24 combinations from the menu, compares layout selection with Windows,
reads screenshot dimensions and checks that reducing size decreases the
occupied area. [The viewport adapter](../port/viewport_c.py) takes the
projection branches, Snake Island sky strip, orbit fills and final split
divider from `Race_RenderViewportFrame`. The replay compares 48 backgrounds
against Windows with scene and HUD drawing stubbed. It also checks both
center columns after live Linux rendering in all 12 split layouts. Full
composed scenes, including camera shake and merging, still need comparison.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_video_modes.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_display_keys.py
```

#### Race instruments

The [compact HUD](../port/core/src/race/hud.cpp) loads the original
`YELLOW_S.LFT`, `POS_S.LFT` and `SPEED_S.LFT` fonts. The clock shows
total time and up to three lap times outside elimination mode. Position
uses the current rank until the driver finishes. The dial needle follows
RPM while the digits show absolute longitudinal speed in km/h. The needle
and charge bar use the Lisa triangle rasterizer.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_camera_tests
  port/build-san/rd_camera_tests
  uv run --frozen python -B port/tests/replay_dial.py
  port/build-san/rd_camera_tests --frame > "$RACING_BUILD_SCRATCH/canada.ppm"
'
```

The [dial replay](../port/tests/replay_dial.py) matches 300 compact dial
angles, needle triangles, speed labels and clock conversions to Windows
at `0x440840` and `0x4407c0`. The test binary can emit a 320×200 Canada
frame after 466 ticks. This checks the live asset and rendering path.
Elimination uses the initial field size until knockouts are implemented.
The complete framebuffer still needs a Windows comparison.

#### Live ghost opponent

`--race-ghost FILE` starts a solo time trial on the recording's track.
It uses the local car and controls from settings, with defaults if no
settings file is supplied. Use `--hold` for input and `--ghost-out` for
a separate recording of the new run. Menu taps and standalone playback
are incompatible with this mode.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san rd_headless
  port/build-san/rd_headless --race-ghost build/ghosts/original/MOOSEJAW.GST \
    --ticks 1050 --hold 200 326 440 --trace-out "$RACING_BUILD_SCRATCH/live.jsonl" \
    --ghost-out "$RACING_BUILD_SCRATCH/player.GST"
  uv run --frozen python -B port/tests/replay_rival.py
'
```

The [live replay](../port/core/src/race/replay.cpp) creates five
non-colliding Lisa objects. The body and wheels pulse at different phases.
Standings read the current record before capture. Rendering reads the next
record after the last physics step. The trace reports `trial_ghost`
while the opponent is visible. At 21,600 captured records the opponent
leaves the grid and the player capture stops growing.

The [rival test](../port/tests/replay_rival.py) checks 350 poses and
shade values against Windows at `0x445940`. Moving the opponent far away
changes the rendered frames while leaving the player's GST byte-identical.
A separate 19,300-tick run checked the capacity boundary. See
[time-trial recording](#time-trial-recording) for rematches and result saves.

#### Menu sound effects

The [original key handler](../decomp/src/menu.c#L5870) selects samples
0, 1 and 2 for confirmation, movement and rejection. The
[portable controls](../port/core/src/menu/controls.cpp) enqueue those events
in scan order. The [engine](../port/core/src/engine.cpp) plays the disc's
selection, flip and rejection WAV files at 22,000 Hz through the effects mixer.
Language selection remains silent. The sound replay checks distinct output
and mute. The intro replay compares skipping alone with skipping followed
by a later menu confirmation. Full Windows PCM comparison remains open.

#### Live race sounds

With an audio sink, the engine loads two engine samples and the RPM curves
for each car, plus the shared road, start, boost and ghost sounds. The mixer
keeps four loops per car and selects six audible voices. Changing pitch
and gain leaves the loop position intact. The local listeners share the
same stereo mix. Set the saved effects volume to zero to silence these sounds.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sound.py
```

The [test](../port/tests/replay_sound.py) compares 300 engine voice pairs
with Windows at `0x4452c0`, including the integer conversion before the
distance square root, mute and split screen. Seven 700-tick runs check
repeatable WAV output, boost, mute, split screen and a live GST opponent.
The test compares PCM between portable runs. The [listener comparison](../port/tests/replay_listeners.py)
checks 4,032 Windows cases for engine, road, ghost and spatial sound,
including cinematic listeners. Run it with the same launcher and
`port/tests/replay_listeners.py`. Full Windows waveform parity and the
remaining one-shot effects are still open.

#### Automatic CD music

With the extracted TOC and FLAC files, the headless player starts track 07
on the first eligible music check after language selection. The menu
checks music before processing input. Polling resumes at intro time 1278
and mode changes resume above that point. Race defaults follow the Windows table
at `0x497eb8`. Canada through Japan use tracks 02, 03, 04, 05, 06, 06 and 07.
The saved music controls select default (0), random (-1) or a physical
track (1–8). Random selection uses the 15-bit CRT result in menus and
the 14-bit game value in races. The race polls for completion every six
whole seconds outside pause and restarts the selected track.

Use `--wav-out FILE` to capture the mix. Use `--no-music` to isolate effects
or `--cd-track N` to play a specific track independently of the game.
The [playback test](../port/tests/replay_music.py) compares menu polling,
mode changes and track selector limits against Windows. It compares all seven
course choices to the executable, checks track 08 ending and restarting,
and compares the paused mix byte for byte with disc-only playback.
It does not compare the complete Windows mixer or random seed history.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_music.py
```

#### Local pause menu

P (25) or Escape (1) toggles pause. Up and Down select Continue, Restart,
Quit or CD Track. Enter or keypad Enter activates the selection. Use the
displayed language's confirmation key (Y in English) for Restart or Quit,
or cancel with N or Escape. The keyboard arrows change music on the last row.
With player one set to a controller, the vertical axis navigates, button zero
activates the highlighted row and horizontal movement changes music on any row.
Restart and quit prompts still use the localized keyboard confirmation.
On the championship retry page the vertical axis selects Retry or Quit and
button zero confirms. A retry spends one credit before the fade begins.
The selector uses physical disc numbers. Track 01 contains data and stays
silent. Pausing silences race effects and leaves CD playback running.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_pause.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_race_joystick.py
```

The [test](../port/tests/replay_pause.py) compares 133 ticks with the
Windows dispatcher at `0x420eb0`. It checks held keys, navigation, music
mode and prompts. Additional runs spend all three championship credits,
quit, reenter the race, and restart a live time trial six times. Each
restart preserves the opponent and discards the interrupted recording.
The [controller replay](../port/tests/replay_race_joystick.py) compares individual
polls to `Input_PollJoystickControls` and drives a headless championship with
injected finishes. This checks navigation, CD mode, cancel, resume, retry,
the credit balance before and after the fade, and return to the menu.
The [overlay](../port/core/src/race/pause.cpp) sizes shaded panels and credit
icons using [Windows label widths and offsets](../decomp/src/race.c#L1451).
Confirmation layout and full pixel comparisons remain open. Network pause and results-screen
restrictions remain open.

#### Menu intro playback

`--intro` plays the six CDP files when the language page closes. With no
taps it supplies Enter and runs 2,350 ticks by default. Other headless
commands retain their existing input timing. During playback, any menu
action skips the clips and consumes the key. The engine loads one clip at
a time and keeps the same 320×200 indexed buffer across clip boundaries.

```sh
python ../run-build-scratch.py -- sh -ec 'port/build-san/rd_headless --intro --trace-out "$RACING_BUILD_SCRATCH/intro.jsonl" --wav-out "$RACING_BUILD_SCRATCH/intro.wav"'
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_menu_io.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_menu_audio.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_intro.py
```

The [intro replay](../port/tests/replay_intro.py) compares all 522 frame
hashes with Windows `Menu_CdpOpenFile` and `Menu_CdpDecodeFrame`, checks
palette changes outside fades and tests audio playback and interruption.
At 16 ms per update the final frame arrives at tick 2,218. The player
splits longer updates into whole 36 Hz steps and a fractional remainder
as in `Menu_Tick`. Only steps strictly between 28.8 and 1,278 contribute
to decoding. At 17, 33, 100 and 300 ms the fade starts after frame 521.
The test checks the frame counter at every update for all five intervals.
The transition uses the menu clock
and palette blends. The [palette replay](../port/tests/replay_intro_palettes.py)
checks all 768 palette bytes on every update at those five intervals and
compares the intro voice startup tick. The [menu loading replay](../port/tests/replay_menu_loading.py)
checks the localized loading frames on entry and confirmation. Physical
output latency still needs comparison. Truncated frame data stops
decoding with an error.

#### Indexed menu pages

The menu returns to a 320×200 indexed surface after races. It uses
the menu palette, proportional LFT fonts, language flags, car banners and
track previews. The [label tables](../port/core/src/menu/labels.hpp) preserve
the font encoding and centered coordinates from `MenuConfigurationData`.
The four selectable languages follow the existing navigation rules.
Best Times reads the saved five entries for the selected course and mode.

`--frame-out FILE.tga` writes the last surface and its palette using the
existing screenshot encoder. The destination must be new. This works in
menus, the intro, live races, pause and rendered GST playback.

```sh
python ../run-build-scratch.py -- sh -ec 'port/build-san/rd_headless --tap 28 --frame-out "$RACING_BUILD_SCRATCH/main.tga"'
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_pages.py
```

The [page test](../port/tests/replay_pages.py) checks palette bytes,
nontransparent sprite pixels, selection changes and overwrite protection.
The [keyboard editor](../port/core/src/menu/controls.cpp) uses
[reserved keys](../decomp/src/menu.c#L6421) and checks [both players](../decomp/src/menu.c#L6061)
for conflicts. The menu replay compares ten assignments and six name edits
including Backspace and Escape. Key labels, capture cursors, calibration
messages and confirmation headings use [Windows strings](../port/core/src/menu/labels.hpp).
The original calibration instructions refer to the Windows control panel.
The [page defaults](../decomp/src/menu.c#L14470) put the cursor on No
before entering a confirmation. The page replay checks a 160-tick wait
at language selection and compares the subsequent animation with immediate
confirmation. Page slides and cross-machine network validation remain incomplete.
Page navigation comparisons do not establish Windows framebuffer parity.

#### Animated menu backdrop

The [menu player](../port/core/src/menu/backdrop.cpp) follows the 24
sequences in DEFAULT.PSQ. TEST.PFM supplies projected coordinates and
drawing commands. The player loads the eight texture banks in Windows
order and uses CANADA.SHD and a transparent lookup page for compositing.
It keeps the indexed background separate from the logo, labels and car
models. At 17 frames per second it retains the fractional time and advances
at most one frame per update. The [Windows table](../decomp/src/menu.c#L13034) maps slot 21 to the flags.
Only that page [clears to black](../decomp/src/menu.c#L14598) without advancing
the backdrop. Best Times uses the moving scene. The [course mask](../decomp/src/menu.c#L14528)
allows five, six and seven courses at unlocked tiers zero, one and two or higher.
The page replay checks both directions. Later races use seeded unlocks.
The [name comparison](../port/tests/replay_menu.py) checks Enter and Escape
against the original editor for both players.

The [backdrop replay](../port/tests/replay_backdrop.py) reconstructs the
source descriptors and feeds them to the original Windows packet builder
and rasterizer. It compares all 64,000 indices on every frame of the
1,124-frame loop and on the first frame after restart. It also checks
the exposed bottom strip of the main menu against the playback clock.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san -j6 rd_camera_tests rd_headless racing_dynamite
  uv run --frozen python -B port/tests/replay_backdrop.py
  uv run --frozen python -B port/tests/replay_models.py
'
```

#### Menu panel backgrounds

The [panel renderer](../port/core/src/gfx/menu_panel.cpp) reads MENUBKG.DAT
and joins neighboring rows according to their left and right edges. Each
border tile has 19 bottom-up rows. When adjacent labels use different
colors, the upper ten rows inherit the preceding color and the lower
nine use the current one. The menu draws labels into this layer and
combines it with the screen through MENU.TAB. The course selector uses
the full Moosejaw Falls name and overlays the preview after the labels.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_menu_panels.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_pages.py
```

The first comparison checks 163 full panel layers against the Windows
renderer, including both draw orders at the join thresholds and the
15 panels behind Best Times. The second checks a live main menu border
against the tile and lookup files alongside the sprite checks.

#### Menu and race transitions

The [wave renderer](../port/core/src/gfx/transition.cpp) closes the menu,
reveals the starting grid and closes the results screen. Both wave routines
read the shared 405-row gradient built by the original C initializer.
The menu uses fractional progress and MENU.TAB. Race frames use integer
steps and the track PAN lookup. The 2D race fonts also use PAN, while
the 3D scene keeps its separate SHD table.

```sh
python ../run-build-scratch.py --private-wine -- uv run --frozen python -B port/tests/replay_wave.py
```

The [comparison](../port/tests/replay_wave.py) checks all 324,000 gradient
bytes and the indexed pixels of 141 menu frames against the Windows
executable in emulation. For the race wave, it compares 306 full-frame
checksums against the reviewed C body built with VC4.2 and run with x87
extended precision. Both comparisons cover 320×200, 640×480 and 800×600.
The replay also samples four live 320×200 menu and Canada grid frames.

#### Car selection models

The [preview renderer](../port/core/src/menu/models.cpp) reads the eleven
MENUCAR placements, meshes and textures once. The [C drawing pass](../port/menu_preview.py)
from Menu_DrawPageFrame produces three models at rest and four during a slide.
Each model keeps its own angle. The trace reports `menu_cars` in draw order
with model, angle, rotation increment, distance and screen coordinates.
`preview_camera` follows the final pass. `preview` reports timer, image
index (track images start at 11) and scale. The [motion replay](linux_inventory.md#menu-preview-timing-and-input)
uses rd_input_tests and rd_headless to check timer thresholds, player-two
bindings and rapid changes with and without the course code.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_models.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_menu_motion.py
```

The [comparison](../port/tests/replay_models.py) checks 684 model calls and
208 final camera positions against Windows Menu_DrawPageFrame and
Menu_DrawCarModel. The sprite rasterizer comparison covers 16 complete
car banners and the exposed right edge of 16 course previews during the
transitions. Left and right slides, wrapping, a blocked reversal and both
track directions are exercised. Full composed model and label pixels remain open.

The original C menu clocks scale each absolute timestamp before subtraction.
The input clock advances at 40 units per second and the animation clock at 36.
The animation clock is shared across the menu frame. Both timestamps reset
on menu entry so elapsed race time never advances a slide or input delay.
Menu_UpdateVehiclePreview processes the fractional step as well. A horizontal
car change blocks 16 input steps. A conflicting binding blocks 44. Each step
subtracts 25 from the delay. Once the delay reaches zero the next step polls
the remaining key edges. At 16 ms per frame leave 16 idle frames between
a car-selection tap and the next tap. The [clock replay](../port/tests/replay_preview_clock.py)
checks 2,920 animation clock results and 819 combinations of elapsed time,
prior clock and control delay with the Windows routines. The [menu replay](../port/tests/replay_menu.py)
uses that routine to exercise both blocked and spaced inputs.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_preview_clock.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_bindings.py
```

#### Pursue eliminations

After each standings update the game counts active racers behind the
leading lap. If exactly one remains behind, that driver keeps their
current rank as a finish position and leaves the collision and rendering
grids. The last remaining driver wins. The HUD reports the reduced field,
displays the elimination notice and plays the explosion sample with audio
enabled. After the countdown, the driver whose rank equals the number of
remaining cars emits two shrinking sprites and sometimes a third growing
puff. This trail follows last place as the standings change. On elimination, the wreck routine
creates the explosion and moves the hidden driver toward the road. The
finish flag prevents re-entry, so the last update repeats. A 100-step
scene test checks the flare, both sound requests and continued removal.

The [Pursue test](../port/tests/replay_elimination.py) compares 432
decisions, finish positions and timer changes against Windows
`Race_UpdateElimination` at `0x423620`. A 19,000-tick race on Canada
with the local player idle checks all five eliminations and six places.
The scene fixture alternates between two drivers, checks the countdown
and inactive driver exclusions, and compares 145 trail packets from 64
seeds with Windows `Race_SpawnEliminationParticles` at `0x444890`. The
publisher is stubbed in that comparison. It checks the requested sprites
and random state independently of visibility and rasterization.

```sh
python ../run-build-scratch.py -- sh -ec '
  ninja -C port/build-san rd_timing_tests rd_scene_tests rd_headless
  uv run --frozen python -B port/tests/replay_elimination.py
'
```

#### Local race results

The results page opens when both local racers (one in solo play) finish
and the viewport timer reaches 120. The Windows executable advances that
timer from exactly zero, even though the recovered viewport source uses
a strict positive test. The [finish test](../port/tests/replay_results.py)
checks the Windows timer and results call at 64 boundaries, plus four
split-screen combinations. An idle Pursue run locates the first results frame.
Two more runs verify the same opening tick and exercise replay and quit
86 ticks after that frame.

In a championship, Return advances from times to track points. Finishing
in the top three qualifies a local player for the next track. The next
grid reverses the previous finish order, keeps unused retry credits and
adds 10, 7, 5, 3, 2 or 1 point per driver. On failure, choose Retry
or Quit. Retrying spends a credit and keeps the previous total.

```sh
python ../run-build-scratch.py -- sh -ec '
  port/build-san/rd_camera_tests
  port/build-san/rd_camera_tests --finish-race
  uv run --frozen python -B port/tests/replay_results.py
'
```

The first test injects finishing positions after a real menu launch to
exercise score pages, grid reversal, retry and exit. The second assigns
the computer controller to the local car before grid setup. It completed
three laps of Canada in sixth place and reached results at tick 11,668
with weather, wheel effects and the AI drawing from the same random
sequence. The test also checks that landing dust, loose dirt and turbo bursts enter
the scene during the race.
The 320×200 display combines alternating car portraits, rank badges and
localized panels from a 320×480 layer over the race. Rows reveal ten
pixels per simulation update, starting with sixth place in Pursue and
first place otherwise. Advancing to total points shows all rows at once.
Press the grave accent key to hide or show the standings. In a time
trial the ghost appears in the results when its time is reached.

The [results artwork test](../port/tests/replay_boards.py) injects
six finish positions after loading Canada. It checks the visibility
toggle, row reveal and immediate switch to totals. Across six runs it
compares the exposed parts of 36 badges and 36 portraits against the
source artwork at Windows draw positions. It also applies Windows
rectangle coordinates to the portable layer and checks the resulting
opaque pixels against the display. These checks exclude background-
dependent shading and do not establish full Windows frame parity.

The [resize comparison](../port/tests/replay_results_resize.py) checks
the one-frame clear when a reduced viewport expands to show results.
The [layer comparison](../port/tests/replay_results_art.py) checks every
byte in 96 localized result layers and two time trial layers, including
the hidden ghost row. The resize test shades the Windows layer, then
checks the restored race view against a full-size Linux run. The player's
screen-size preference survives both updates.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_results_art.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_results_resize.py
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_boards.py
```

#### Championship retries

When neither local driver qualifies, the results show the top-three
requirement and one tire per remaining credit. Use Up or Down to
select Retry or Quit, then Return to confirm. With no credits left,
the Game Over panel slides into view. Return takes you to the menu.

The [retry test](../port/tests/replay_retry.py) injects fourth place
after a menu launch and exercises both selections in six languages.
It verifies the change in credit count after restarting, checks the
exposed pixels and relative spacing of 12 tire icons, and compares
opaque Game Over pixels at 15 Windows positions. The Windows test
harness uses a fixed-width font, so this comparison leaves the first
icon's absolute horizontal position unchecked.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_retry.py
```

#### Solo championship awards

A top-three finish qualifies the driver for the next round. At the end
of the championship, the total points determine the podium. Ties keep
the original driver order. A solo championship win selects the next
difficulty and increases the unlocked car count. Winning Mirror Mode
sets the last car flag. A split-screen win leaves these unlocks unchanged.
Use `--settings-out FILE` to retain progress and `--settings-in FILE` on
a later run.

The award screen draws the trophy for the completed league from
`POKAL.PIC` and starts CD track 08 when music is enabled. It uses the
six original translations and switches to the mini font when a translated
line would otherwise clip at 320 pixels. The trophy is static. Particle
effects and full Windows framebuffer comparison remain open.

The [award test](../port/tests/replay_awards.py) compares 60 two-driver
podium and promotion decisions with Windows. Twelve six-driver runs load
a profile, inject finishing positions in every round and exercise the
results controls through the final trophy, music change and menu return.
They reload exported settings and check the tier and car count. These
runs cover all four leagues, each podium position and all six languages.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_awards.py
```

#### Split-screen championship awards

The final screen lists both local drivers in championship order. Each
row shows the driver's rank among all six racers, name and points.
The top three places receive half-size trophies from `POKAL.PIC`.
Rank badges come from `N_SYSGFX.PIC`. Returning to the menu preserves
the existing league and car unlocks.

The [split-screen test](../port/tests/replay_split_awards.py) injects
finishes throughout six championships covering all six languages and
four leagues. It compares all 12 badges on the 320×200 indexed layer
with the source pixels at the positions requested by Windows page 8.
It checks for visible pixels at eight trophy positions. The full trophy
images and composited frames still need comparison.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_split_awards.py
```

#### Finish cameras

After local drivers finish, press Tab to cycle through three track views
and a rear-facing camera on an active driver. Normal races follow the
highest-ranked remaining car. Pursue follows the lowest-ranked car still
in contention. The first selection is immediate. Later changes take 21
updates when starting from a settled view. When no eligible driver remains,
the viewport returns to the first track view. Advancing to track points
and total points also cycles the camera.

The [camera replay](../port/tests/replay_flyby.py) compares 42 poses
with Windows at elapsed time 12, covering all courses and both viewport
layouts. It checks 1,504 leader decisions, including fallback and timing.
The live test injects finishes, cycles the cameras, then advances the
championship. These tests cover positions and angles independently of
results artwork and listener placement.

```sh
python ../run-build-scratch.py -- sh -ec '
  uv run --frozen python -B port/tests/replay_flyby.py
  port/build-san/rd_camera_tests
'
```

#### Best Times after a race

When results open, each eligible local driver contributes one race time
and three lap times to the current track. Each table keeps five entries.
Ties preserve the earlier entry. The original routine also considers zero
splits and skips both tables when the first driver is computer-controlled.
Records remain available on return to the menu. Use `--settings-out FILE`
to write the updated settings and `--settings-in FILE` to reload them.

The [record comparison](../port/tests/replay_records.py) checks all 120
bytes of both tables against Windows in 192 cases across three tracks.
It covers ties, mixed finishing states, split screen, controller type and
repeat publication. The camera test also reads back settings at results
and after a championship retry and exit.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_records.py
```

#### Race weather

[Weather](../port/core/src/race/weather.cpp) moves nine objects around
each local driver. They share one mesh per view. Rain darkens the palette
in single player and can trigger thunder. Snow drifts with the car’s speed
and heading. The mixer caps ambient volume at 65,536 while the simulation
keeps the original value.

The [Windows comparison](../port/tests/replay_weather.py) checks 252
single-view updates, including the first 74 mesh words, all nine positions,
the random seed, timing, offsets and voice volume. It covers small meshes
and finish conditions. It excludes lightning strikes on detailed scenery.

After building the sanitized tests, run the following from the checkout.
The live trials use a computer driver and a blank ghost. Each writes a
frame at peak intensity and checks that the weather clears. Canada and
the USA also check the mixer voice. These runs do not establish full
framebuffer or audio parity with Windows.

```sh
python ../run-build-scratch.py -- sh -ec '
  uv run --frozen python -B port/tests/replay_weather.py
  for track in 0 1 4; do
    port/build-san/rd_camera_tests --weather-live "$track" >"$RACING_BUILD_SCRATCH/$track.ppm"
  done
'
```

### Phase 8 — Native Linux SDL3 Backend (Milestone 1B: Playable 1:1 Linux Port)

**Reopened.** Track missing behavior and comparisons in the [Linux inventory](linux_inventory.md).

- Implement `port/backends/sdl3` and `port/apps/racing_dynamite` targeting host SDL3 (`3.4.22`):
  - Streaming texture converting 8-bit indexed framebuffer + 256-entry RGB palette to `RGBA32` with aspect-correct `4:3` scaling (`320x200` and `640x480`).
  - `SDL_AudioStream` pulling mixed SFX PCM + lossless CD music Tracks `02`–`08`.
  - Physical `SDL_Scancode` mapping + `SDL_Gamepad` / `SDL_Joystick` input.
  - Debug Unix-domain socket for live side-by-side `port_memscan.py` comparison.
- **Exit Gate**: End-to-end playable Linux game (intro `.CDP`, menus, SFX + Red Book CD music, Championship race, `.GST` ghosts, clean exit) compared side-by-side with `IGN_WIN.EXE` running via `cdemu`.

#### Native profile

The [native application](../port/apps/racing_dynamite/main.cpp) uses SDL's
per-user preference directory for RacingDynamite. Use `--profile DIR` to
choose a separate save directory. Bounded runs and explicit ghost playback
only use a profile when given that option. The [profile](../port/apps/racing_dynamite/profile.hpp)
loads IGN_WIN.BTZ and seven optional GHOSTS files at startup. It saves settings
atomically on return from a race or clean exit. A new best time triggers a
separate atomic write at the end of the fade, including on immediate retry.
Ordinary settings saves leave all existing ghost files untouched. Invalid inputs
stop startup before writing. Keep separate profiles for simultaneous sessions.

[Windows reset callbacks](../decomp/src/menu.c#L1180) clear the seven ghost
files or restore settings while preserving the unlock words and language.
The native implementation confines deletion to the selected profile.
Run `python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_profile.py`
to check two native launches with an edited name, seeded progress, a retail ghost
and damaged files. This also checks a seeded trial finish with 97 poses,
compares the complete file with Windows, and checks timestamps across a tie,
a slower time and an improvement. Run the same command with [replay_profile_reset.py](../port/tests/replay_profile_reset.py)
to exercise both choices on each prompt through SDL under private Xwayland.
The test compares restored settings with Windows and checks seven seeded
ghost files, an unrelated file, repeated clearing and restart. Linux uses the
original callback order with unlinkat in the selected ghost directory.
The profile replay also drives a three-lap Canada trial using an SDL test
window, a fixed clock and the existing computer driver. It exits through
results, compares all 302,412 GST bytes with the Windows save routine given
the same recorded poses, and starts a fresh SDL session that loads the new
opponent through the menu. The optional `--windows-trial` argument takes
the directory of a completed original Windows capture. It seeds the native
run from the Windows starting profile and checks the original ghost in a
fresh SDL session. A reciprocal opening imports a native ghost into
Windows. See the [Time Trial comparisons](linux_inventory.md#time-trial-ghost-save)
for the verified save and restart scope. A synchronized full-race
trajectory comparison remains open.

#### F12 race screenshots

F12 captures the indexed race or pause frame with the track's COL palette,
including during weather fades. A simultaneous resolution change takes effect
after capture. Screenshots use the chosen profile directory or the default
SDL preference directory if no profile was specified, including bounded runs.
The original sequence begins at IGN0.TGA. Linux skips existing names to keep
earlier captures. Screenshot write errors go to stderr and play continues.

[The screenshot test](../port/tests/replay_screenshot.py) supplies Linux pixel
buffers and the original Canada COL to the Windows TGA writer. It compares
all bytes at each resolution. The native replay with `--display-keys` also
checks a held F12 key and an existing file between two available names.

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_screenshot.py
```

#### Running the SDL3 game

The native executable needs `build/port-assets/data` from the Phase 1
extraction. Use `--assets DIR` to change the root. The game still opens
when `toc.json` is missing or unreadable. To enable music, supply the
extracted `music/` directory and its matching `toc.json`. With music enabled
the menu checks again during playback and after a failed start.
[The SDL media replay](../port/tests/replay_sdl_media.py) inserts and
removes a link to the table under scratch storage, checks track 7, then
closes and relaunches the game. It uses a nested X server and dummy audio.

Build with SDL3 available through pkg-config (tested on 3.4.22).
CMake exposes the same target with `-DRD_BUILD_SDL3=ON`.

```sh
python ../run-build-scratch.py -- sh -ec '
  python port/configure_ninja.py --cxx clang++
  ninja -C port/build-san -j6 racing_dynamite rd_sdl_tests
  SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy port/build-san/rd_sdl_tests
  uv run --frozen python -B port/tests/replay_sdl_media.py
  port/build-san/racing_dynamite
'
```

The [backend](../port/backends/sdl3/sdl_backend.cpp) expands palette entries
into a streaming RGBA texture. All three race modes fill the same 4:3 rectangle with
letterboxing on wider displays. The main thread keeps up to 2,048 stereo
frames queued at 44.1 kHz so the audio device can consume music and effects
without concurrent access to the engine. Keyboard input uses physical scan
codes. The first two controllers supply X/Y and two buttons. Choose the
control device in the player settings. The left stick uses a 4,096-unit
dead zone. Menu navigation uses the keyboard.

[Presentation replay](../port/tests/replay_presentation.py) runs the native
game on a private Xwayland display with the SDL software renderer. Run
`python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_presentation.py`
with xdotool and ImageMagick's import installed. The test pauses a trial,
takes F12 captures at all three resolutions and checks the RGB window
contents at 960×720, 960×600, 800×720, 939×637, 701×707 and 640×480,
including black bars.
It checks the path from the indexed game frame to the window. Independent
Windows comparisons are still needed for the original frame composition.

The [language window replay](../port/tests/replay_sdl_flags.py) compares
the four Windows selection images with the actual SDL software and OpenGL
windows. Run
`python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sdl_flags.py`.
The renderer centers the largest exact 4:3 rectangle with integer edges
inside the available output pixels. This avoids fractional viewport offsets
when a window is resized. The network dialog retains its 640×480 logical
coordinates while it is on screen.

[Spanish pause replay](../port/tests/replay_sdl_pause.py) uses the same
display setup and a fresh profile. Run
`python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sdl_pause.py`.
It selects Spanish, enters a six-car championship and compares the paused
window with the F12 image at the same eighteen size combinations. At each
resolution it captures three selections and both confirmation prompts.
For every pixel it checks whether one frozen background index can produce
all five captures through the Windows overlay layers and Canada shade table.
This fixes the expected value for opaque pixels. Translucent pixels can admit
multiple source indices. The test also checks that cancelling both prompts
and returning to Continue restores the original capture byte for byte.

In Network Game, use Left or Right to select Host or Join, Tab to switch
between the address and port, and Enter to connect. Typing replaces the
selected field. Backspace deletes one character and Escape cancels.
The defaults use loopback for two local processes. For a trusted LAN,
enter the host machine's local IPv4 address and the same port on both
machines. The host enters setup first, chooses the course and starts
from the lobby with Enter. The native dialog is a Linux replacement
for DirectPlay. It connects directly without session browsing. Use
trusted peers only. Sessions lack authentication and encryption.

To bypass the dialog, launch one instance with `--host 127.0.0.1:31990`
and the other with `--join 127.0.0.1:31990`. In each instance, select
Network Game to open the session. See the [inventory](linux_inventory.md#linux-sessions)
for limitations. Run the two-process SDL test with
`python ../run-build-scratch.py -- uv run --frozen python -Bu port/tests/replay_network_sdl.py`.

Use `--no-intro` to omit the six CDP clips, `--race-ghost FILE` to start a
live GST trial or `--ticks N` to stop after a bounded run. For live inspection
pass `--debug-socket PATH` with an unused path in a private directory, then
run `uv run --frozen python tools/port_memscan.py --socket PATH snapshot --racers 0`.
The address-based reads can span frames. For an atomic view of the native
menu, intro, race and surface state, use
`uv run --frozen python tools/port_memscan.py --socket PATH native-snapshot`.
It returns the native trace schema. Use `elapsed_ms` for the frame clock.
The native racer fields use the portable layout.

The [native replay](../port/tests/replay_sdl.py) needs Wayland, Xwayland,
xrandr, xdotool, audio output and the original MOOSEJAW.GST. It sends keys
only to a separate X server. Run it from the checkout with

```sh
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sdl.py --full-intro
python ../run-build-scratch.py -- uv run --frozen python -B port/tests/replay_sdl.py --display-keys
```

Use `--high-resolution` on the native replay to edit both player names
through SDL, select 800×600 via the video menu, check that the race uses
that surface and return to the 320×200 menu. A fresh SDL process opens the
same profile and starts another 800×600 race. Both starts check the edited
names and video mode in the settings written at race entry. Startup samples
the language page before confirming and checks that the intro is active
after confirmation. The restart uses `--no-intro`. The original ghost runs
separately at default resolution.

The native run played through the intro, accelerated in the six-car
Championship, paused and returned to the menu, then drove against the
original ghost in a second session. Both sessions closed with Alt+F4.
A concurrent original run with the CDEmu disc on Wine drive D reached the
same six-car race state with advancing time after 9,428 ms and returned
to the menu after 18,977 ms. This checks
milestones only. Per-frame and speaker output parity remain unverified.
On this host the Wayland driver reported 503 leaked bytes at exit even
with software rendering. The default prefers X11 with software rendering
and falls back to Wayland. SDL driver environment variables take priority.

### Phases 7 & 8 Closure Status (x86-64 Linux)

Phases 7 and 8 are **complete on Linux x86-64**. All 803 reconstructed Windows
functions are reviewed in `tools/linux_inventory.py` (**498 verified, 254
partial, 51 missing**, with zero live-reachable `missing` functions). Retail
formats, all 131 audio sample decoders (`.WAV`/`.PAT`/`.XI`), paired 52,880-byte
mixed PCM output, all 7 CD-DA FLAC tracks, solo and two-keyboard split-screen
Pursue parity, Single Race retry/relaunch, multi-course Time Trial at 640×480
and 800×600, reciprocal Mirror & All-Unlocks profiles with original Windows
`IGN_WIN.EXE`, sustained TCP multiplayer (host/join/sync/disconnect/relaunch),
Xwayland presentation (`software` and `opengl`, 6 window sizes, fullscreen,
focus pause/resume), media hotplug, and SDL virtual joystick suites all pass.
Clang Release (`1.71s`), Clang ASan/UBSan (`5.49s`), and GCC Release (`1.97s`)
CTest suites all pass **17/17**. See [linux_inventory.md](linux_inventory.md)
for complete evidence links and documented hardware/passive-AI limits.

### Phase 9 — ARM64 (`aarch64-linux-gnu`) Cross-Build & Parity Certification *(deferred)*
- Cross-compile `port/` for `aarch64-linux-gnu` and replay the full Phase 1 flight-recorder trace and `.GST` ghost regression suite under `qemu-aarch64` (or ARM64 hardware).
- **Portable binary80 readiness (`SoftExt80`, completed on `x86_64`)**: `port/core/include/rd/core/math/ext80.hpp` and `port/core/src/math/ext80.cpp` provide zero-dependency IEEE-754 binary80 math (auto-enabled on ARM/non-x86 via `RD_USE_SOFT_EXT80`, selectable on `x86_64` via `-DRD_SOFT_EXT80=ON` / `--soft-ext80`, compiling the 19 `RD_EXT80_UNITS` generated files as C++20). Verified across 4 compiler/sanitizer configs (**18/18** CTest each, 0 ULP arithmetic/conversions, max `1` ULP on `sin`/`cos`/`tan`/`atan`/`atan2`/`asin`), **0** generated leaks, **0** x87 instructions in `librd_core.a`, **9/9** regression replays (including all 306 `replay_wave` frames), and `1,378/1,378` exact AI decisions on 45s Canada Pursue (`2,534/2,878` exact indexed frames on full Canada Pursue results capture due to remaining 1-ULP transcendental residual vs hardware x87; `aarch64` cross-build itself was not run because no `aarch64` toolchain is installed on this host). See [linux_inventory.md](linux_inventory.md#portable-software-80-bit-extended-precision-softext80-phase-7).
- **Exit Gate**: 100% `x86_64` <-> `ARM64` parity across all headless asset, rasterizer, mixer, CD TOC, race trace, and `.GST` ghost tests.

---

## 6. Open Diagnostics Leveraged by Phase 1

- **Display-mode mismatch (`320x200` vs. `1024x768`)** documented in [`docs/game_smoke.md`](game_smoke.md): `port_memscan.py` / `port_gdb.py`'s `rd-surface` command reads `g_nativePrimarySurface` (`GfxSurfaceRecord`, VA `0x0050E778`) directly during gameplay.
- **CD audio verification**: `port_cd.py probe-mci` and `port_trace.py` verify real `cdaudio` MSF behavior on `IGN_WIN.EXE` using `cdemu` before `port/core`'s `ICdAudio` is written.
