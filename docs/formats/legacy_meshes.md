# Ignition (1997) Graphics Library Mesh Formats (Text, Binary Format 3 & `.3DS`)

## Overview

Separate from the runtime Lisa3D `.MSH` track/car format ([msh_tri.md](msh_tri.md)), `IGN_WIN.EXE`'s graphics resource library contains a multi-format 3D mesh dispatcher (`Gfx_SelectMeshFormat`, RVA `0x61A90`; `Gfx_LoadMeshByFormat`, RVA `0x61BA0`). All three importers share a hidden 20-byte (`5 × uint32_t`) ID-list return parameter placed ahead of their explicit cdecl arguments.

Verified behavioral specs live in:

* [Text & 3DS readers](../ports/mesh-inputs.md) (`0x61EA0`, `0x62540`)
* [Legacy binary mesh reader](../ghidra/windows_legacy_binary_mesh.md) (`0x62110`)
* [3DS wrapper & loader](../ghidra/windows_graphics_3ds_parser.md) (`0x62440`)
* [Mesh image loaders](../ports/mesh-images.md) (`0x63250`, `0x633A0`)

---

## 1. Text Mesh Format (RVA `0x61EA0`)

Implemented in [`decomp/src/graphics_text_mesh.c`](../../decomp/src/graphics_text_mesh.c) ([header](../../decomp/include/graphics_text_mesh.h)):

* Skips the first line via `Gfx_TextMeshNextLine` (scanning for CR/LF past embedded NULs).
* Reads signed integer `vertex_count`, choosing primitive template `5` (`< 100`), `6` (`< 10,000`), or `7` (`< 100,000`); counts `>= 100,000` return empty initialized lists immediately.
* Scans 3-float vertices scaled by `g_gfxTextMeshCoordinateScale` (ignoring scan return values and line boundaries), followed by 3-index triangle faces.
* Publishes `count12 = written_faces + 1` (even when zero faces are read) and appends a nonzero primitive ID followed by `0`.

---

## 2. Legacy Binary Mesh Format — Format 3 (RVA `0x62110`)

Implemented in [`decomp/src/graphics_resources.c`](../../decomp/src/graphics_resources.c):

* Reads consecutive submeshes starting with `int32_t vertex_count` (`< 50` → template `5`, `< 5,000` → template `6`, `< 50,000` → template `7`; `>= 50,000` returns immediately without terminators).
* Each vertex is **20 bytes**: `int32_t x, y, z` followed by `float u, v`.
* **Asymmetric UV scaling:** Input `u` and `(1.0f - v)` are multiplied by `65,535.0f` and truncated to integer; output face UVs multiply back by `1.0f / 65,536.0f`.
* Each face indexes three vertex/UV pairs and consumes a NUL-terminated material filename routed to `Gfx_LoadLegacyPicTexture` (RVA `0x63250`, see [pic.md](pic.md)). Normal exit appends zero terminators to the named, image, and primitive ID lists.

---

## 3. Autodesk `.3DS` Chunk Format — Format 4 (RVAs `0x62440` / `0x62540`)

Implemented in [`decomp/src/graphics_mesh_reader.c`](../../decomp/src/graphics_mesh_reader.c). Selected when the filename extension is `.3ds`. Uses standard 6-byte little-endian chunk headers `{ uint16_t tag; uint32_t length; }`:

| Tag | Meaning | Notable Parser Behavior |
| :--- | :--- | :--- |
| `0x4D4D` / `0x3D3D` | Root / 3D Editor container | Recursively walks child chunks up to `header + length`. |
| `0x4000` | Named object | Reads NUL-terminated name; allocates 48-byte object node. |
| `0x4100` | Triangular mesh | Container for geometry chunks below. |
| `0x4110` | Vertex list | Reads 3D coordinates; clears material array through parameter offset `28`. |
| `0x4120` | Face list | Four `uint32_t` words per face; missing UV base falls back to `(0x3F7FFFEF, 0x3F7FFFEF, 0, 0x3F7FFFEF, 0, 0)`. |
| `0x4130` | Face material group | Exact-match material lookup; retains previous material if unmatched. |
| `0x4140` | Mapping coordinates | Six UV words per face. |
| `0x4160` | Local coordinate frame | Nine `float` basis components + pivot coordinates. |
| `0xAFFF` / `0xA000` | Material / name | Allocates 20-byte material node. |
| `0xA300` | Texture filename | Rewrites the three characters after `.` to `TGA` in place and calls `Gfx_LoadTgaTexture` (`0x633A0`). |
| `0xB000`–`0xB020` | Keyframer / pivot | Negates pivot dot products through `__ftol` (first sum order `Z, X, Y`; later `X, Y, Z`). |

Every chunk unconditionally resets the stream cursor to `header + length` on return, even if child parsing consumed fewer or more bytes.
