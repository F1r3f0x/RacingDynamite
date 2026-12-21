# Ignition (1997) `.PAN` Horizon Sky Panorama Format

## Overview

`.PAN` files (`LEVELS/<TRACK>/<TRACK>.PAN`) store the 360-degree cylindrical horizon backdrop drawn behind distant track geometry for each circuit.

---

## 1. Binary Layout & Specifications

All 7 circuits share an identical uncompressed format:

| Property | Value | Notes |
| :--- | :--- | :--- |
| **File Size** | **65,536 bytes** | Exact `256 × 256` bytes across all 7 tracks. |
| **Header** | None | Raw byte stream starting at offset `0x00`. |
| **Color Depth** | **8 bpp** | Palette indices referencing `LEVELS/<TRACK>/<TRACK>.COL`. |
| **Dimensions** | **`256 × 256`** | Row-major, stride 256 bytes, wraps horizontally (`X & 255`). |

### Retail Track Files

| Track | File Path | Size (bytes) | Palette Dependency |
| :--- | :--- | ---: | :--- |
| Austria | `LEVELS/AUSTRIA/AUSTRIA.PAN` | 65,536 | `AUSTRIA.COL` |
| Brazil | `LEVELS/BRAZIL/BRAZIL.PAN` | 65,536 | `BRAZIL.COL` |
| Canada | `LEVELS/CANADA/CANADA.PAN` | 65,536 | `CANADA.COL` |
| Carib | `LEVELS/CARIB/CARIB.PAN` | 65,536 | `CARIB.COL` |
| Iceland | `LEVELS/ICELAND/ICELAND.PAN` | 65,536 | `ICELAND.COL` |
| Japan | `LEVELS/JAPAN/JAPAN.PAN` | 65,536 | `JAPAN.COL` |
| USA | `LEVELS/USA/USA.PAN` | 65,536 | `USA.COL` |

---

## 2. Windows Loading (`Race_LoadTrackAssets`, VA `0x00418DD0`)

In [`decomp/src/race.c`](../../decomp/src/race.c#L2215-L2246), `LOAD_TRACK_FILE("PAN", g_pShadeTable, 0x10000u)`:

1. Opens `LEVELS\<DIR><NAME>.PAN` in binary mode (`0x8000`). Missing files log `"Error while trying to read %s\n"` and exit with code `1`.
2. Allocates `file_size + 0x10000` bytes from `g_raceMemoryPool` and adds that rounded allowance to `g_raceMemoryBytesAllocated`.
3. Publishes the raw pointer to `g_pShadeTable` (VA `0x005DFE64`), checks for NULL (`Mem_FatalOutOfMemory`), then aligns the pointer up to the next 64 KB boundary (`(ptr + 0xFFFF) & ~0xFFFF`) before calling `_read`. Short reads and close errors are ignored.

During scene rendering in [`decomp/src/lisa3d.c`](../../decomp/src/lisa3d.c), the 256×256 buffer is sampled cylindrically behind 3D geometry so camera yaw wraps seamlessly modulo `256` and pitch shifts the horizon vertically.
