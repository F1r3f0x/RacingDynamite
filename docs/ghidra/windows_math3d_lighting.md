Current instruction/precision follow-up: [windows_math3d_apply_light_matching.md](windows_math3d_apply_light_matching.md). The contract below records earlier analysis.

# Windows 3D Math / Lightmap Lighting Calculation: Binary Analysis and Reconstruction Contract

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_ApplyLight`
- **Location**: RVA `0x655F0` (VA `0x004655F0`), 785 bytes.
- **FPO Record**: `(785, 45, 11, 5144)` (785 bytes, 45 local dwords, 11 parameters, SEH / prolog length 5144).
- **Code Digest**: SHA-256 `26f4d3abbc9b7f5b75b19b65bda3dd1bd46cf9dea31808ff3807ba373bbacf9d`.
- **Calling Convention**: `__cdecl` (11 parameters, caller stack cleanup of 44 bytes / `0x2C`).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `width` | `int32_t` | `[ESP + 0x04]` | Surface lightmap grid width in pixels |
| `height` | `int32_t` | `[ESP + 0x08]` | Surface lightmap grid height in scanlines |
| `dst` | `uint8_t *` | `[ESP + 0x0C]` | Pointer to 24-bit RGB lightmap buffer (stride 768 / `0x300` bytes) |
| `p0` | `const Vec3d *` | `[ESP + 0x10]` | 3D world position of patch top-left corner |
| `p1` | `const Vec3d *` | `[ESP + 0x14]` | 3D world position of patch top-right corner |
| `p2` | `const Vec3d *` | `[ESP + 0x18]` | 3D world position of patch bottom-left corner |
| `p3` | `const Vec3d *` | `[ESP + 0x1C]` | 3D world position of patch bottom-right corner |
| `normal` | `const Vec3d *` | `[ESP + 0x20]` | 3D surface unit normal vector |
| `light_pos` | `const Vec3d *` | `[ESP + 0x24]` | 3D world position of point light source |
| `light` | `const LightSource *` | `[ESP + 0x28]` | Light attributes struct: color (`r`, `g`, `b`) and intensity |
| `context` | `const LightingParams *` | `[ESP + 0x2C]` | Lighting context: intensity scale multiplier |

---

## Data Structures

```c
#pragma pack(push, 8)
typedef struct LightSource {
    int32_t unk0;
    int32_t color_r;
    int32_t color_g;
    int32_t color_b;
    uint8_t pad10[12];
    float intensity;
} LightSource;

typedef struct LightingParams {
    uint8_t pad0[20];
    float intensity_scale;
} LightingParams;
#pragma pack(pop)
```

---

## Functional Specification

1. **Light Contribution Early-Out**:
   Computes diffuse dot product and distance attenuation at top-left corner `p0`:
   $$\text{dot} = \text{Vec3d\_NormalizedDiffDot}(\text{normal}, p0, \text{light\_pos})$$
   $$\text{dist} = \text{Vec3d\_Distance}(p0, \text{light\_pos})$$
   $$\text{atten} = \frac{300.0}{\text{dist}^2 + 1.0}$$
   $$\text{light\_val} = \text{context}\to\text{intensity\_scale} \cdot \text{dot} \cdot \text{light}\to\text{intensity} \cdot \text{atten}$$
   If $\text{light\_val} < 0.005$, the routine exits immediately without modifying the lightmap buffer.

2. **Bilinear Patch Step Vectors**:
   Computes vertical interpolation step vectors along the left and right edges:
   $$\vec{\Delta v}_{left} = \frac{p2 - p0}{\text{height}}$$
   $$\vec{\Delta v}_{right} = \frac{p3 - p1}{\text{height}}$$
   Computes RGB channel intensity scale factors:
   $$\text{scale}_R = \text{light}\to\text{color\_r} \cdot \text{context}\to\text{intensity\_scale} \cdot \text{light}\to\text{intensity}$$
   $$\text{scale}_G = \text{light}\to\text{color\_g} \cdot \text{context}\to\text{intensity\_scale} \cdot \text{light}\to\text{intensity}$$
   $$\text{scale}_B = \text{light}\to\text{color\_b} \cdot \text{context}\to\text{intensity\_scale} \cdot \text{light}\to\text{intensity}$$

3. **Pixel Accumulation and Saturation Clamping**:
   For each row from `height` down to 1:
   - Interpolates horizontal step vector $\vec{\Delta u} = \frac{\text{right} - \text{left}}{\text{width}}$.
   - For each pixel from `width` down to 1:
     - Computes surface diffuse dot product with the light vector:
       $$\text{pt\_dot} = \text{Vec3d\_NormalizedDiffDot}(\text{normal}, \vec{pt}, \text{light\_pos})$$
     - If $\text{pt\_dot} > 0.0$:
       - Computes point distance squared: $\text{dist}^2 = \text{Vec3d\_DistanceSquared}(\vec{pt}, \text{light\_pos})$.
       - Attenuation factor: $\text{factor} = \frac{300.0}{\text{dist}^2 + 1.0} \cdot \text{pt\_dot}$.
       - Accumulates into 24-bit destination RGB buffer with saturation clamping at 255 (`0xFF`):
         $$\text{new\_r} = \min(255, \text{dst}[0] + \lfloor \text{factor} \cdot \text{scale}_R \rfloor)$$
         $$\text{new\_g} = \min(255, \text{dst}[1] + \lfloor \text{factor} \cdot \text{scale}_G \rfloor)$$
         $$\text{new\_b} = \min(255, \text{dst}[2] + \lfloor \text{factor} \cdot \text{scale}_B \rfloor)$$
     - Advances pixel position $\vec{pt} \mathrel{+}= \vec{\Delta u}$ and buffer pointer $\text{dst} \mathrel{+}= 3$.
   - Advances edge positions $\text{left} \mathrel{+}= \vec{\Delta v}_{left}$, $\text{right} \mathrel{+}= \vec{\Delta v}_{right}$.
   - Advances destination buffer by fixed scanline pitch: $\text{row\_dst} \mathrel{+}= 768$ (`0x300` bytes).

4. **Integration Context**:
   Called by the master lightmap baking routine at RVA `0x63CD0` (specifically at VA `0x004646D9`) after clearing lightmap memory with `Math3d_ClearRGB` (RVA `0x64FF0`) and calculating patch geometry. The resulting 24-bit lightmap buffer is subsequently modulated with texture data by `0x64C00` and quantized to 8-bit palette indices by `Math3d_QuantizeRGBToPalette` (RVA `0x64B80`).
