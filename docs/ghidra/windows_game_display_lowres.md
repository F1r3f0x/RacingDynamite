# Windows Game Display Low Resolution Configuration

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Game_SetDisplayLowRes` (`0x00418610`, RVA `0x18610`) located in `platform.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x00418610` (RVA `0x18610`)
- **Code Size**: 51 bytes (0x33 bytes: `0x00418610` - `0x00418642`, followed by `int 3` alignment padding to `0x0041864F`)
- **FPO Data**: `(51, 0, 0, 0)`
  - Frame pointer omitted, 0 locals, 0 parameters, 0 saved registers
- **SHA-256**: `f47f3385d12d5a3e739221136c49d563b8e33ae95e442be6d2e174253b7cd8fd`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Game_SetDisplayLowRes(void)`
- **Classification**: `production_code` (graphics display mode initialization / software 320x200 8bpp configuration)

---

## 2. Global Variable Context and Memory Layout

The routine interacts with display dimension globals and the primary software rendering surface buffer:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x00553000` | `g_gameWidth553000` | `volatile int32_t` | Active game display width in pixels (set to 320) |
| `0x00563C10` | `g_gameHeight563C10` | `volatile int32_t` | Active game display height in pixels (set to 200) |
| `0x00563DB0` | `g_gameSurfaceBuffer563DB0` | `uint8_t[64000]` | Direct software backbuffer surface memory (320x200 bytes) |

---

## 3. Algorithm and Calling Relationships

`Game_SetDisplayLowRes` directly initializes low-resolution 320x200x8 software rendering mode:

1. Writes `320` (`0x140`) to `g_gameWidth553000` (`0x00553000`).
2. Writes `200` (`0xC8`) to `g_gameHeight563C10` (`0x00563C10`).
3. Calls `Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, 320, 320, 200, 8)` (`0x00456CC0`):
   - `pixels`: `0x00563DB0` (`g_gameSurfaceBuffer563DB0`)
   - `stride`: `320` (`0x140`)
   - `width`: `320` (`0x140`)
   - `height`: `200` (`0xC8`)
   - `option`: `8` (8-bit palette depth)
4. Returns to caller.

### Downstream Call
- `Gfx_ConfigureDispatch` (`0x00456CC0`, RVA `0x56CC0`) in `geputget.c`.

### Callers
- Called by `sub_00418DD0` at `0x00418F84` when initializing or switching into software low-resolution rendering mode during game setup.

---

## 4. Disassembly Analysis

```asm
0x00418610: mov      dword ptr [0x553000], 0x140   ; g_gameWidth553000 = 320
0x0041861A: mov      dword ptr [0x563c10], 0xc8    ; g_gameHeight563C10 = 200
0x00418624: push     8                             ; option = 8 bpp
0x00418626: push     0xc8                          ; height = 200
0x0041862B: push     0x140                         ; width = 320
0x00418630: push     0x140                         ; stride = 320
0x00418635: push     0x563db0                      ; pixels = g_gameSurfaceBuffer563DB0
0x0041863A: call     0x456cc0                      ; Gfx_ConfigureDispatch
0x0041863F: add      esp, 0x14                     ; cdecl cleanup of 5 arguments (20 bytes)
0x00418642: ret
```

---

## 5. Reconstruction

```c
/*
 * @original Game_SetDisplayLowRes (IGN_WIN.EXE @ 0x00418610, platform.c)
 * @fidelity EXACT
 */
void Game_SetDisplayLowRes(void) {
    g_gameWidth553000 = 320;
    g_gameHeight563C10 = 200;
    Gfx_ConfigureDispatch(g_gameSurfaceBuffer563DB0, 320, 320, 200, 8);
}
```

---

## 6. Verification and Parity

- **Compilation**: Verified under Clang 19.1.1 direct compilation into `build/platform_validation.dll`.
- **Differential Emulation**: 30 random randomized-seed trials in `tools/verify_platform.py` comparing `IGN_WIN.EXE` against `platform_validation.dll` in Unicorn emulation.
- **Assertions**:
  - Global variables `g_gameWidth553000` and `g_gameHeight563C10` updated to `320` and `200`.
  - Dispatch call arguments verified byte-for-byte: `('Gfx_ConfigureDispatch', 0x563DB0, 320, 320, 200, 8)`.
  - Preserved register integrity (`EBX`, `ESI`, `EDI`, `EBP`) verified across all trials.
