Current pinned-compiler instruction/state follow-up: [windows_math3d_quad_matching.md](windows_math3d_quad_matching.md). The contract below is historical and does not establish current byte matches.

# Windows 3D Math / Triangle Lightmap Quad Setup: Binary Analysis and Reconstruction Contract

## Target Routine Overview

- **Binary**: Authentic Windows `Ignition/Ignition/IGN_WIN.EXE` (SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, Image Base `0x00400000`).
- **Routine**: `Math3d_SetupTriangleLightmapQuad`
- **Location**: RVA `0x650B0` (VA `0x004650B0`), 1342 bytes.
- **FPO Record**: `(1342, 48, 3, 5156)` (1342 bytes, 48 local dwords / 192 bytes stack allocation, 3 parameters, FPO flags 5156).
- **Code Digest**: SHA-256 `b2f4229cede91dabe2a67ee177a2f909acdb4a294b1a7b834a4e2cf5290209e6`.
- **Calling Convention**: `__cdecl` (3 parameters, caller stack cleanup of 12 bytes / `0x0C`).
- **Return Type**: `void`.

---

## Calling Convention and Parameters

| Parameter | Type | Register / Stack | Description |
|---|---|---|---|
| `base_pos` | `const Vec3d *` | `[ESP + 0x04]` | World-space origin offset vector (doubles x, y, z) added to vertex positions |
| `mesh` | `const LightmapMesh *` | `[ESP + 0x08]` | Pointer to mesh descriptor containing vertex positions, face indices, and UVs |
| `triangle_index` | `int32_t` | `[ESP + 0x0C]` | 0-based face index of the triangle being setup |

---

## Data Structures

```c
#pragma pack(push, 8)
typedef struct LightmapVertex {
    float x;
    float y;
    float z;
    float u;
    float v;
} LightmapVertex;

typedef struct LightmapMesh {
    int32_t unk0;
    const float *vertices;     /* float[3] per vertex: x, y, z */
    int32_t unk8;
    int32_t unkc;
    const int32_t *indices;    /* int32_t[4] per triangle: flags, idx0, idx1, idx2 */
    const float *uvs;          /* float[6] per triangle: u0, v0, u1, v1, u2, v2 */
} LightmapMesh;
#pragma pack(pop)

extern LightmapVertex g_lightmapTriangleVertices[3]; /* VA 0x0051FEB0 */
extern LightmapVertex g_lightmapQuadVertices[4];     /* VA 0x0051FEF8 */
```

---

## Shared Global Buffers

- **`g_lightmapTriangleVertices`** (`0x0051FEB0`, 3 * 20 = 60 bytes):
  Stores the 3 world-space vertices and corresponding texture UVs of the active triangle.
  - Vertex 0: `0x0051FEB0`..`0x0051FEC3`
  - Vertex 1: `0x0051FEC4`..`0x0051FED7`
  - Vertex 2: `0x0051FED8`..`0x0051FEEB`

- **`g_lightmapQuadVertices`** (`0x0051FEF8`, 4 * 20 = 80 bytes):
  Stores the 4 world-space bounding quad corners and interpolated UVs constructed to enclose the triangle for lightmap sampling and modulation.
  - Corner 0: `0x0051FEF8`..`0x0051FF0B` (`v_end`)
  - Corner 1: `0x0051FF0C`..`0x0051FF1F` (`v_start`)
  - Corner 2: `0x0051FF20`..`0x0051FF33` (`v_start + perp_vec`)
  - Corner 3: `0x0051FF34`..`0x0051FF47` (`v_end + perp_vec`)

---

## Mathematical and Algorithmic Flow

1. **Vertex Position Offset and Triangle Staging**:
   - Extracts vertex indices `idx0`, `idx1`, `idx2` from `mesh->indices[triangle_index * 4 + 1..3]`.
   - Reads 3D coordinates from `mesh->vertices[idx * 3]`, adds `base_pos` components, and stores single-precision float results into `g_lightmapTriangleVertices[0..2]`.
   - Reads texture UVs from `mesh->uvs[triangle_index * 6 + 0..5]` and stores them directly into `g_lightmapTriangleVertices[0..2].u` and `.v`.

2. **Longest Edge (Hypotenuse) Identification**:
   - Converts the three triangle vertex positions to `double` `Vec3d`.
   - Computes squared edge distances using `Vec3d_DistanceSquared`:
     - `dist0 = Vec3d_DistanceSquared(tri[0], tri[1])`
     - `dist1 = Vec3d_DistanceSquared(tri[1], tri[2])`
     - `dist2 = Vec3d_DistanceSquared(tri[2], tri[0])`
   - Selects the longest edge index `longest_edge` (0, 1, or 2), using single-precision comparison matching the original x87 `fcom dword ptr` instructions.
   - Calculates relative vertex roles:
     - `v_start = (longest_edge + 1) % 3`
     - `v_apex  = (longest_edge + 2) % 3`
     - `v_end   = (longest_edge + 3) % 3` (which equals `longest_edge`)

3. **Orthogonal Projection and Perpendicular Height**:
   - Constructs edge vector $\vec{H} = \text{tri}[v_{end}] - \text{tri}[v_{start}]$ and apex vector $\vec{A} = \text{tri}[v_{apex}] - \text{tri}[v_{start}]$.
   - Computes lengths `len_edge = Vec3d_Length(&edge_vec)` and `len_apex = Vec3d_Length(&apex_vec)`.
   - Normalizes both vectors via `Vec3d_Normalize`.
   - Calculates scalar projection parameter along the base edge:
     $$t = \frac{\vec{A}_{norm} \cdot \vec{H}_{norm} \times \text{len\_apex}}{\text{len\_edge}}$$
   - Reconstructs unnormalized base projection point:
     $$\vec{P}_{base} = \text{tri}[v_{start}] + (\text{tri}[v_{end}] - \text{tri}[v_{start}]) \times t$$
   - Calculates perpendicular offset vector from projection point to apex:
     $$\vec{V}_{perp} = \text{tri}[v_{apex}] - \vec{P}_{base}$$

4. **Bounding Quad Construction**:
   - Corner 0: $\text{tri}[v_{end}]$
   - Corner 1: $\text{tri}[v_{start}]$
   - Corner 2: $\text{tri}[v_{start}] + \vec{V}_{perp}$
   - Corner 3: $\text{tri}[v_{end}] + \vec{V}_{perp}$

5. **Texture UV Extrapolation**:
   - Linearly interpolates UVs at base projection point $t$:
     $$U_{base} = U_{start} + (U_{end} - U_{start}) \times t$$
     $$V_{base} = V_{start} + (V_{end} - V_{start}) \times t$$
   - Calculates perpendicular UV offset to apex:
     $$\Delta U = U_{apex} - U_{base}$$
     $$\Delta V = V_{apex} - V_{base}$$
   - Assigns quad corner UVs:
     - Corner 0 UV: $(U_{end}, V_{end})$
     - Corner 1 UV: $(U_{start}, V_{start})$
     - Corner 2 UV: $(U_{start} + \Delta U, V_{start} + \Delta V)$
     - Corner 3 UV: $(U_{end} + \Delta U, V_{end} + \Delta V)$


## Integration review and actual verification scope, 2026-10-19

The inherited unfinished feature was preserved under ignored
`build/workflow/triangle-takeover-20261019` before changes. Its70 random cases
accepted quad-coordinate differences up to1e-4. A separate exact diagnostic found
a one-bit float difference at seed2. No passing database result was recorded from
that draft or from the diagnostic adaptation.

Local instruction inspection confirms explicit32-bit stack spills of both lengths
at VAs465395/4653A6 and projection factor at4653F3. Production C uses volatile
float locals for those stores and the maximum squared distance. The second and
third distance comparisons and UV deltas retain explicit long-double temporaries,
reflecting the original x87 register values before32-bit publication; original
comparisons precede their float stores. Additional checks
found UV differences in24-bit x87 precision when GCC reassociated arithmetic.
Both whole-module builders now disable association and reciprocal transforms,
preserve signed zeros and special values, while retaining the provisional GCC
x87 compile setup. No original numerical bug is repaired or hidden by a tolerance.
The original source filename is unknown; the annotation states that explicitly.
Compile-time assertions check20-byte output vertices,24-byte mesh descriptor,
and pointer field offsets16/20.

The strengthened contract compares all60 triangle bytes and80 quad bytes exactly
for960 cases:70 seeded meshes and10 deterministic configurations in each of12
masked x87 precision/rounding modes. Zero, collinear, repeated-point, equal-edge,
tiny and large triangles are included; resulting exceptional values are compared
as bytes. It verifies ordinary cdecl stack/saved registers, preserved control word
and empty x87 stack from an independently empty entry stack. Existing17 math
routine contracts retain their stated numeric tolerances; this feature does not
upgrade those to instruction or native equality.

Actual recorded `tools/verify_math3d.py` verification passes1,845 root comparisons,
including960 exact cases for this routine. The actual final source and compiler
flags were compiled for that run; both results are in the active Windows store.
The full inventory renewal, fidelity audit and export/check passed after that
recording. Final snapshot and commit validation are recorded in the active plan;
the staged policy gate and tracked hooks apply to the separate feature commit.
No native lightmap rasterization, arbitrary fault/aliasing, nonempty x87 stack,
unmasked exception behavior, original compiler or playable-game parity is proved.
