# Authentic Windows Ignition 3D Vector Math Library

## Executive Summary

- Target executable: `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, image base `0x00400000`).
- Range: `RVA 0x00065910 .. 0x00065B90` (`VA 0x00465910 .. 0x00465B90`), contiguous 575 bytes.
- Module ownership: `math3d` (`decomp/src/math3d.c`, `decomp/include/math3d.h`).
- Subsystem responsibility: Core double-precision 3D vector arithmetic, Euclidean norms, distances, dot and cross products, vector scaling, and triangle surface normal calculation used by the 3D physics, collision, and rendering pipelines.

## Data Structure Layout

### `Vec3d` (Size 24 bytes, 0x18)
```c
typedef struct Vec3d {
    double x; /* +0x00 (8 bytes) */
    double y; /* +0x08 (8 bytes) */
    double z; /* +0x10 (8 bytes) */
} Vec3d;
```

## Routine Catalog

### 1. `Vec3d_NormalizedDiffDot` (`RVA 0x00065910`, `VA 0x00465910`, 75 bytes)
- **FPO**: `(75, 6, 3, 522)` (locals: 24 bytes / 6 dwords, regs: esi, edi, max args: 3 dwords).
- **SHA-256**: `71141ac2c75930226ab517a5e5d53cd1877baa14537d20818e9abcf33bd19aa0`.
- **Prototype**: `double Vec3d_NormalizedDiffDot(const Vec3d *target, const Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Computes a temporary vector `tmp = *a - *b`, normalizes it (`Vec3d_Normalize(&tmp)`), and returns the dot product of `tmp` with `target` (`Vec3d_DotProduct(&tmp, target)`).

### 2. `Vec3d_DotProduct` (`RVA 0x00065960`, `VA 0x00465960`, 29 bytes)
- **FPO**: `(29, 0, 2, 0)` (0 locals, 0 saved regs, 2 args, no frame pointer).
- **SHA-256**: `64d49f50826ed3219aa51ee2b1d8bc13189212bc3830319420c7ae928b4aefb6`.
- **Prototype**: `double Vec3d_DotProduct(const Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Returns `(b->y * a->y + b->z * a->z) + b->x * a->x`.

### 3. `Vec3d_ComputeNormal` (`RVA 0x00065980`, `VA 0x00465980`, 124 bytes)
- **FPO**: `(124, 12, 4, 783)` (locals: 48 bytes / 12 dwords for two Vec3d temporaries, regs: ebx, esi, edi).
- **SHA-256**: `5975d7b6a338103adaa3d01aa22917ca935719296f3d67de33b6459de490354b`.
- **Prototype**: `void Vec3d_ComputeNormal(const Vec3d *a, const Vec3d *b, const Vec3d *c, Vec3d *out);`
- **Semantics**:
  Computes the surface normal of a triangle with vertices `a, b, c`:
  `v1 = *a - *b`, `v2 = *c - *b`, normalizes both `v1` and `v2`, and stores the cross product `v1 x v2` into `out`.

### 4. `Vec3d_CrossProduct` (`RVA 0x00065A00`, `VA 0x00465A00`, 59 bytes)
- **FPO**: `(59, 0, 3, 0)` (0 locals, 0 saved regs, 3 args, no frame pointer).
- **SHA-256**: `4e8c4eb3784a530c713344a6440ae7ea3bb8356601bf8a7e55cab0c1ef2ebf1b`.
- **Prototype**: `void Vec3d_CrossProduct(const Vec3d *a, const Vec3d *b, Vec3d *out);`
- **Semantics**:
  Calculates `out->x = a->y * b->z - b->y * a->z`, `out->y = b->x * a->z - a->x * b->z`, `out->z = a->x * b->y - b->x * a->y`.

### 5. `Vec3d_Distance` (`RVA 0x00065A40`, `VA 0x00465A40`, 43 bytes)
- **FPO**: `(43, 0, 2, 0)`.
- **SHA-256**: `07c7cf6691baaa37177c18ee333728ef43fb6b4454faa0a29d75c04cebb2930a`.
- **Prototype**: `double Vec3d_Distance(const Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Returns `sqrt((a->y - b->y)^2 + (a->z - b->z)^2 + (a->x - b->x)^2)`.

### 6. `Vec3d_DistanceSquared` (`RVA 0x00065A70`, `VA 0x00465A70`, 41 bytes)
- **FPO**: `(41, 0, 2, 0)`.
- **SHA-256**: `1c7e10273e6764287051b22867e87cc9e081486f3d2183fcfc30933f3a0d32c2`.
- **Prototype**: `double Vec3d_DistanceSquared(const Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Returns `(a->y - b->y)^2 + (a->z - b->z)^2 + (a->x - b->x)^2`.

### 7. `Vec3d_Length` (`RVA 0x00065AA0`, `VA 0x00465AA0`, 27 bytes)
- **FPO**: `(27, 0, 1, 0)`.
- **SHA-256**: `2ce7ec0f3ac27af3149755e0dc94d27908f5e217b3e82bc16e07c025e0a209cf`.
- **Prototype**: `double Vec3d_Length(const Vec3d *v);`
- **Semantics**:
  Returns `sqrt(v->x^2 + v->y^2 + v->z^2)`.

### 8. `Vec3d_Normalize` (`RVA 0x00065AC0`, `VA 0x00465AC0`, 53 bytes)
- **FPO**: `(53, 1, 1, 260)`.
- **SHA-256**: `002248f6269ea8a9c471a3e25da6ddd0329bf247db4a5d4cd289d254925b5d46`.
- **Prototype**: `void Vec3d_Normalize(Vec3d *v);`
- **Semantics**:
  Calculates `len = (float)Vec3d_Length(v)`. If `len != 0.0f`, divides `v` by `len` via `Vec3d_ScaleDiv(v, len)`.

### 9. `Vec3d_ScaleDiv` (`RVA 0x00065B00`, `VA 0x00465B00`, 29 bytes)
- **FPO**: `(29, 0, 2, 0)`.
- **SHA-256**: `399139f074aff514cf9d1fb512bf1508d04edea2d50624b7c02dbd351f196e1f`.
- **Prototype**: `void Vec3d_ScaleDiv(Vec3d *v, float scale);`
- **Semantics**:
  Divides `v->x`, `v->y`, `v->z` in place by `scale`.

### 10. `Vec3d_ScaleMul` (`RVA 0x00065B20`, `VA 0x00465B20`, 29 bytes)
- **FPO**: `(29, 0, 2, 0)`.
- **SHA-256**: `841792ca8012ed9b2cf4399335d0e0a3bec57c079f62fed088561b6f22e8c2c1`.
- **Prototype**: `void Vec3d_ScaleMul(Vec3d *v, float scale);`
- **Semantics**:
  Multiplies `v->x`, `v->y`, `v->z` in place by `scale`.

### 11. `Vec3d_Subtract` (`RVA 0x00065B40`, `VA 0x00465B40`, 33 bytes)
- **FPO**: `(33, 0, 2, 0)`.
- **SHA-256**: `7a57a363eeb0ad3f347ed4367319573906f91bec32ce9a485dfe42e4be96b576`.
- **Prototype**: `void Vec3d_Subtract(Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Subtracts `b` from `a` in place: `a->x -= b->x`, `a->y -= b->y`, `a->z -= b->z`.

### 12. `Vec3d_Add` (`RVA 0x00065B70`, `VA 0x00465B70`, 33 bytes)
- **FPO**: `(33, 0, 2, 0)`.
- **SHA-256**: `12d88163dc53ed782ee6c973c3ee2bab7456a38d0f3debb1af16add9168c2964`.
- **Prototype**: `void Vec3d_Add(Vec3d *a, const Vec3d *b);`
- **Semantics**:
  Adds `b` to `a` in place: `a->x += b->x`, `a->y += b->y`, `a->z += b->z`.
