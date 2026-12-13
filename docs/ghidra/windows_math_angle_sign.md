# Windows Authentic Math: Scalar Sign and Angle Wrapping Routines

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains five compact mathematical utility routines in `.text` immediately preceding the 3D vector and palette math routines:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Math_SignDouble` | `0x461D0` / `0x004461D0` | 71 bytes | `(71, 0, 2, 0)` | `9dde5be66d57a060e5fe440911e09ca96d4384f4917e5b3626cf5821b5b89772` |
| `Math_SignInt` | `0x46220` / `0x00446220` | 30 bytes | `(30, 0, 1, 0)` | `72c602c72d3d8aaf2c0bed9a018e99cb0aa8d9ec6a3db1fe1a2e0bfcc16d09e0` |
| `Math_NormalizeAngleDegrees` | `0x462D0` / `0x004462D0` | 93 bytes | `(93, 0, 2, 0)` | `c745a75adefe171c12e7751957102423910fc03b12f9be95cd6ee3e2b0ed2228` |
| `Math_NormalizeAngleRadians` | `0x46330` / `0x00446330` | 93 bytes | `(93, 0, 2, 0)` | `9128cd5fe1e206f6c46d383539a2937a9a8de90ced8a94e33e147583576ad83e` |
| `Math_WrapRange` | `0x46390` / `0x00446390` | 113 bytes | `(113, 0, 4, 0)` | `ed8a35d7e7a37ebc74cb672c06c30d71549ced0825e3e1f7721c2c9d21a8b578` |

All five routines use standard `cdecl` calling convention and omit frame pointers (`fUseBP = 0`).

## 2. Mathematical Constants

These routines utilize IEEE-754 double-precision constants in `.rdata`:

| Address | Value | Symbolic Meaning |
|---|---|---|
| `0x0047AD68` | `0.0` | Zero |
| `0x0047AD70` | `1.0` | Positive unit |
| `0x0047AD78` | `-1.0` | Negative unit |
| `0x0047AD80` | `-2.0` | Invalid / exception sign value |
| `0x0047AD88` | `0.0` | Degree lower bound |
| `0x0047AD90` | `360.0` | Degrees in a full circle |
| `0x0047AD98` | `0.0` | Radian lower bound |
| `0x0047ADA0` | `6.2831853071796` | $2\pi$ radians in a full circle |
| `0x0047ADA8` | `0.0` | Range lower bound |

## 3. Disassembly & Logical Breakdown

### 3.1 `Math_SignDouble` (`0x004461D0`)

Evaluates the sign of a 64-bit IEEE-754 floating-point scalar:
- If `val > 0.0`: returns `1.0`.
- If `val == 0.0` (ignoring IEEE sign bit): returns `0.0`.
- If `val < 0.0`: returns `-1.0`.
- Fallthrough (e.g. unordered NaN comparison): returns `-2.0`.

### 3.2 `Math_SignInt` (`0x00446220`)

Evaluates the sign of a 32-bit signed integer scalar:
- If `val > 0`: returns `1`.
- If `val == 0`: returns `0`.
- If `val < 0`: computes `(val < 0 ? 1 : 0) - 2 = -1` and returns `-1`.

### 3.3 `Math_NormalizeAngleDegrees` (`0x004462D0`)

Normalizes an angular scalar in degrees to the half-open interval $[0.0, 360.0)$:
- While `angle < 0.0`: `angle += 360.0`.
- While `angle >= 360.0`: `angle -= 360.0`.
- Returns normalized `angle`.

### 3.4 `Math_NormalizeAngleRadians` (`0x00446330`)

Normalizes an angular scalar in radians to the half-open interval $[0.0, 2\pi)$:
- While `angle < 0.0`: `angle += 6.2831853071796`.
- While `angle >= 6.2831853071796`: `angle -= 6.2831853071796`.
- Returns normalized `angle`.

### 3.5 `Math_WrapRange` (`0x00446390`)

General range wrapping utility for positive range bounds:
- Takes `(double val, double range)`.
- If `val < 0.0`: while `val < 0.0`: `val += range`.
- If `val >= range`: while `val >= range`: `val -= range`.
- Returns wrapped `val`.

## 4. Verification Plan

- Register in `tools/verify_math3d.py`.
- Run 30+ differential Unicorn emulation trials per routine covering:
  - Exact zeros (`+0.0`, `-0.0`, integer `0`)
  - Positive and negative normal values
  - Sub-degree and sub-radian values
  - Multi-cycle wrapping (e.g. `±720.0`, `±1080.0`, `±4\pi`, `±10\pi`)
  - Boundary conditions (`360.0`, `2\pi`, `0.0`)
  - Arbitrary range steps for `Math_WrapRange`
