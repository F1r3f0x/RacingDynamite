# Third-Party Libraries (`port/third_party/`)

This directory contains minimal pinned snapshots of third-party libraries used by the native port (`port/ui/` and `port/mod_tools/`). Headers are included with `-isystem` / `SYSTEM` so strict project warnings (`-Wall -Wextra -Wpedantic`) remain clean.

---

## 1. Clay (`port/third_party/clay/`)

- **Upstream**: https://github.com/nicbarker/clay
- **Pinned tag**: `v0.14`
- **Commit SHA**: `b25a31c1a152915cd7dd6796e6592273e5a10aac`
- **License**: zlib/libpng License ([`clay/LICENSE.md`](clay/LICENSE.md))
- **Purpose**: Single-header flexbox layout, clipping, scrolling, and pointer hit-testing engine for custom game/shell UI (`rd_ui_core`).
- **Vendored files**:
  - `port/third_party/clay/clay.h`
  - `port/third_party/clay/LICENSE.md`

---

## 2. Dear ImGui (`port/third_party/imgui/`)

- **Upstream**: https://github.com/ocornut/imgui
- **Pinned tag**: `v1.93.1-docking` (tag object `d0c9a5b26d92187759ede4d094e16161c3eaf65b`)
- **Commit SHA**: `144727fad6ded3055d388dadc4072c9c25ee1891`
- **License**: MIT License ([`imgui/LICENSE.txt`](imgui/LICENSE.txt))
- **Purpose**: Isolated docking UI library (`rd_imgui`) strictly for standalone mod tools (`port/mod_tools/`). Never linked into `rd_core`, `rd_backend_sdl3`, `rd_ui_core`, `rd_ui_gl`, `rd_enhanced`, `rd_enhanced_sdl`, or `racing_dynamite`.
- **Vendored files**:
  - `port/third_party/imgui/LICENSE.txt`
  - `port/third_party/imgui/imconfig.h`
  - `port/third_party/imgui/imgui.h`
  - `port/third_party/imgui/imgui_internal.h`
  - `port/third_party/imgui/imstb_rectpack.h`
  - `port/third_party/imgui/imstb_textedit.h`
  - `port/third_party/imgui/imstb_truetype.h`
  - `port/third_party/imgui/imgui.cpp`
  - `port/third_party/imgui/imgui_draw.cpp`
  - `port/third_party/imgui/imgui_tables.cpp`
  - `port/third_party/imgui/imgui_widgets.cpp`
  - `port/third_party/imgui/backends/imgui_impl_sdl3.h`
  - `port/third_party/imgui/backends/imgui_impl_sdl3.cpp`
  - `port/third_party/imgui/backends/imgui_impl_opengl3.h`
  - `port/third_party/imgui/backends/imgui_impl_opengl3.cpp`
  - `port/third_party/imgui/backends/imgui_impl_opengl3_loader.h`
