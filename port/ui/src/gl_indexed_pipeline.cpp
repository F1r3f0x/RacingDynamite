#include <rd/ui/gl_indexed_pipeline.hpp>

#include <rd/core/gfx/transition.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace rd::ui {
namespace {

u64 hash_sample(std::span<const u8> data) noexcept {
    u64 h = 14695981039346656037ull;
    h ^= static_cast<u64>(data.size());
    h *= 1099511628211ull;
    if (data.empty()) return h;
    const std::size_t step = std::max<std::size_t>(1, data.size() / 1024) | 1u;
    for (std::size_t i = 0; i < data.size(); i += step) {
        h ^= data[i];
        h *= 1099511628211ull;
    }
    h ^= data.back();
    h *= 1099511628211ull;
    return h;
}

const char* kSceneVert = R"GLSL(#version 330 core
layout (location = 0) in vec4 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in int aMode;
layout (location = 3) in int aLutId;
layout (location = 4) in int aByteOffset;
layout (location = 5) in int aFlags;

out vec2 vUv;
flat out int vMode;
flat out int vLutId;
flat out int vByteOffset;
flat out int vFlags;

void main() {
    gl_Position = aPos;
    vUv = aUv;
    vMode = aMode;
    vLutId = aLutId;
    vByteOffset = aByteOffset;
    vFlags = aFlags;
}
)GLSL";

const char* kSceneFrag = R"GLSL(#version 330 core
in vec2 vUv;
flat in int vMode;
flat in int vLutId;
flat in int vByteOffset;
flat in int vFlags;

uniform usampler2DArray uSheets;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform int uTotalLayers;

layout (location = 0) out uvec2 FragOut;

uint sample_sheet_index(vec2 uv) {
    int tx = int(floor(uv.x)) & 255;
    int ty = int(floor(uv.y)) & 255;
    int addr = vByteOffset + (ty << 8) + tx;
    int layer = clamp(addr >> 16, 0, max(0, uTotalLayers - 1));
    return texelFetch(uSheets, ivec3(addr & 255, (addr >> 8) & 255, layer), 0).r;
}

void main() {
    if (vMode == 0) {
        uint colorIdx = uint(int(floor(vUv.y + 0.5)) & 255);
        FragOut = uvec2(colorIdx, uint(vFlags));
    } else if (vMode == 1) {
        int shadeIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        int colorIdx = int(floor(vUv.y + 0.5)) & 255;
        uint outIdx = texelFetch(uLuts, ivec3(shadeIdx, colorIdx, 0), 0).r;
        FragOut = uvec2(outIdx, uint(vFlags));
    } else if (vMode == 2) {
        uint idx = sample_sheet_index(vUv);
        FragOut = uvec2(idx, uint(vFlags));
    } else if (vMode == 3) {
        uint idx = sample_sheet_index(vUv);
        if (idx == 0u) discard;
        FragOut = uvec2(idx, uint(vFlags));
    } else if (vMode == 4) {
        uint srcIdx = sample_sheet_index(vUv);
        if (srcIdx == 0u) discard;
        uvec2 dst = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).rg;
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), int(srcIdx), clamp(vLutId, 0, 3)), 0).r;
        uint cov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragOut = uvec2(outIdx, cov);
    } else {
        int rowIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        uvec2 dst = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).rg;
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), rowIdx, clamp(vLutId, 0, 3)), 0).r;
        uint cov = (dst.g == 1u) ? 1u : (vFlags != 0 ? uint(vFlags) : dst.g);
        FragOut = uvec2(outIdx, cov);
    }
}
)GLSL";

const char* kQuadVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
out vec2 vUv;
void main() {
    vUv = aUv;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kSeamFrag = R"GLSL(#version 330 core
uniform usampler2D uSrcIdx;
uniform ivec4 uVpBounds;
uniform int uRadius;
layout (location = 0) out uvec2 FragOut;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    uvec2 cur = texelFetch(uSrcIdx, p, 0).rg;
    if (cur.g != 0u) {
        FragOut = cur;
        return;
    }
    const ivec2 dirs[4] = ivec2[4](ivec2(1, 0), ivec2(0, 1), ivec2(1, 1), ivec2(1, -1));
    int bestDist = 9999;
    uint bestIdx = cur.r;
    bool sealed = false;
    for (int a = 0; a < 4; ++a) {
        ivec2 d = dirs[a];
        int dPos = 0;
        uint idxPos = 0u;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p + d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dPos = s; idxPos = v.r; break; }
        }
        if (dPos == 0) continue;
        int dNeg = 0;
        uint idxNeg = 0u;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p - d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dNeg = s; idxNeg = v.r; break; }
        }
        if (dNeg == 0) continue;
        int total = dPos + dNeg;
        if (total < bestDist) {
            bestDist = total;
            bestIdx = (dPos <= dNeg) ? idxPos : idxNeg;
            sealed = true;
        }
    }
    FragOut = sealed ? uvec2(bestIdx, 1u) : cur;
}
)GLSL";

const char* kOverlayFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uTex;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform int uLutRow;
layout (location = 0) out uvec2 FragOut;
void main() {
    ivec2 sz = textureSize(uTex, 0);
    ivec2 p = clamp(ivec2(vUv * vec2(sz)), ivec2(0), sz - ivec2(1));
    uint srcIdx = texelFetch(uTex, p, 0).r;
    if (srcIdx == 0u) discard;
    uint dstIdx = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).r;
    uint outIdx = texelFetch(uLuts, ivec3(int(dstIdx), int(srcIdx), clamp(uLutRow, 0, 3)), 0).r;
    FragOut = uvec2(outIdx, 2u);
}
)GLSL";

// Dual-source blending is core in GL 3.3. GL_ONE, GL_SRC1_ALPHA implements
// premultiplied source-over only where a previous sprite is still visible.
// Indexed content and the frame clear invalidate old pixels via coverage.
const char* kRgbaFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uSprite;
uniform usampler2D uIdxTex;
layout(location = 0, index = 0) out vec4 color;
layout(location = 0, index = 1) out vec4 factor;
void main() {
    color = texture(uSprite, vUv);
    uint coverage = texelFetch(uIdxTex, ivec2(gl_FragCoord.xy), 0).g & 3u;
    factor = vec4(coverage == 3u ? 1.0 - color.a : 0.0);
}
)GLSL";

const char* kRgbaMarkFrag = R"GLSL(#version 330 core
layout(location = 0) out uvec2 FragOut;
void main() {
    FragOut = uvec2(0u, 3u);
}
)GLSL";

const char* kWaveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uGrad;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform vec2 uCanvas;
uniform float uProgress;
uniform bool uRetainLight;
layout (location = 0) out uvec2 FragOut;
void main() {
    float px = vUv.x * uCanvas.x;
    float py = (1.0 - vUv.y) * uCanvas.y;
    float scaleH = uCanvas.y / 200.0;
    float radius = 4.0 * uProgress * scaleH;
    float halfH = uCanvas.y * 0.5;
    float halfW = uCanvas.x * 0.5;
    float lower = halfH - radius;
    float shift = 0.0;
    if (radius > 0.001 && py > lower && py < halfH + radius) {
        float norm = clamp(((py - lower) / (2.0 * radius) - 0.5) * 2.0, -1.0, 1.0);
        float arc = asin(norm);
        shift = max(0.0, cos(arc) * 0.75 * radius * (uCanvas.x / max(1.0, uCanvas.y)));
    }
    if (shift > halfW + 4.0 * scaleH) discard;
    int rowIdx = clamp(int(shift * (400.0 / max(1.0, halfW))), 0, 404);
    int colIdx = clamp(int(400.0 + (px - halfW) * (400.0 / max(1.0, halfW))), 0, 799);
    uint lighting = texelFetch(uGrad, ivec2(colIdx, rowIdx), 0).r;
    uvec2 dst = texelFetch(uDstIdx, ivec2(gl_FragCoord.xy), 0).rg;
    uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), int(lighting), 3), 0).r;
    // Keep deferred artwork (coverage 3) under both opening and closing masks.
    uint light = uRetainLight ? min(20u, (dst.g >> 2u) + lighting) : 0u;
    uint coverage = (dst.g & 3u) == 3u ? 3u : 2u;
    FragOut = uvec2(outIdx, coverage | (light << 2u));
}
)GLSL";

const char* kResolveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uIdxTex;
uniform sampler2D uPalette;
uniform sampler2D uRgba;
uniform bool uHasRgba;
uniform sampler2D uHdScene;
uniform bool uUseHdScene;
uniform ivec2 uSrcSize;
uniform ivec4 uCanvasGl;
uniform ivec2 uDividerX;
uniform int uFilterLinear;
uniform bool uOverlay;
out vec4 FragColor;

vec3 sample_resolved(ivec2 p) {
    if (p.x < uCanvasGl.x || p.x >= uCanvasGl.z || p.y < uCanvasGl.y || p.y >= uCanvasGl.w) {
        return vec3(0.0);
    }
    if (p.x >= uDividerX.x && p.x < uDividerX.y) {
        return vec3(0.0);
    }
    uvec2 pixel = texelFetch(uIdxTex, p, 0).rg;
    vec3 bg = uUseHdScene ? texelFetch(uHdScene, p, 0).rgb
                          : texelFetch(uPalette, ivec2(int(pixel.r), 0), 0).rgb;
    if (!uHasRgba || (pixel.g & 3u) != 3u) return bg;
    vec4 fg = texelFetch(uRgba, p, 0);
    // The indexed backdrop already includes MENU.TAB. Apply the same light
    // as the HD caption shader to the foreground alone.
    float light = max(0.0, 1.0 - float(pixel.g >> 2u) / 6.0);
    return bg * (1.0 - fg.a) + fg.rgb * light;
}

void main() {
    if (uOverlay) {
        uint idx = texture(uIdxTex, vUv).r;
        if (idx == 0u) discard;
        FragColor = texelFetch(uPalette, ivec2(int(idx), 0), 0);
    } else if (uFilterLinear == 0) {
        ivec2 p = clamp(ivec2(floor(vUv * vec2(uSrcSize))), ivec2(0), uSrcSize - ivec2(1));
        FragColor = vec4(sample_resolved(p), 1.0);
    } else {
        vec2 tc = vUv * vec2(uSrcSize) - vec2(0.5);
        ivec2 p0 = clamp(ivec2(floor(tc)), ivec2(0), uSrcSize - ivec2(1));
        ivec2 p1 = min(p0 + ivec2(1), uSrcSize - ivec2(1));
        vec2 f = clamp(tc - floor(tc), vec2(0.0), vec2(1.0));
        vec3 c00 = sample_resolved(p0);
        vec3 c10 = sample_resolved(ivec2(p1.x, p0.y));
        vec3 c01 = sample_resolved(ivec2(p0.x, p1.y));
        vec3 c11 = sample_resolved(p1);
        FragColor = vec4(mix(mix(c00, c10, f.x), mix(c01, c11, f.x), f.y), 1.0);
    }
}
)GLSL";

const char* kHdSceneFrag = R"GLSL(#version 330 core
in vec2 vUv;
flat in int vMode;
flat in int vLutId;
flat in int vByteOffset;
flat in int vFlags;

uniform usampler2DArray uSheets;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform sampler2D uPalette;
uniform sampler2D uDstRgba;
uniform sampler2D uLutBlend;
uniform sampler2D uHdPage;
uniform int uTotalLayers;
uniform int uHasHdPage;
uniform int uHdLayer;
uniform int uHdHasAlpha;
uniform vec3 uEnvScale;
uniform vec3 uEnvBias;
uniform int uGlideBilinear;

layout (location = 0) out vec4 FragRgba;
layout (location = 1) out uvec2 FragIdx;

vec3 pal_rgb(uint idx) {
    return texelFetch(uPalette, ivec2(int(idx), 0), 0).rgb;
}

vec4 unpack_argb(int packed_argb) {
    uint p = uint(packed_argb);
    return vec4(float((p >> 16) & 255u),
                float((p >> 8) & 255u),
                float(p & 255u),
                float((p >> 24) & 255u)) / 255.0;
}

uint fetch_sheet_xy(int tx, int ty, out int outLayer) {
    int addr = vByteOffset + ((ty & 255) << 8) + (tx & 255);
    outLayer = clamp(addr >> 16, 0, max(0, uTotalLayers - 1));
    return texelFetch(uSheets, ivec3(addr & 255, (addr >> 8) & 255, outLayer), 0).r;
}

uint sample_sheet_index(vec2 uv, out int outLayer) {
    return fetch_sheet_xy(int(floor(uv.x)), int(floor(uv.y)), outLayer);
}

vec2 compute_hd_uv(vec2 uv) {
    vec2 sub = vec2(float(vByteOffset & 255), float((vByteOffset >> 8) & 255));
    return (sub + uv) / 256.0;
}

// Atlas-safe 4-tap P_8 palette-expanded bilinear (no -0.5 offset so UVs in
// [0.359..62.078] never bleed across adjacent 64x64 atlas tile boundaries).
vec3 sample_sheet_rgb_opaque(vec2 uv, out uint outIdx, out int outLayer) {
    vec2 fl = floor(uv);
    vec2 f = uv - fl;
    int x0 = int(fl.x);
    int y0 = int(fl.y);
    outIdx = fetch_sheet_xy(x0, y0, outLayer);
    if (uGlideBilinear == 0) {
        return pal_rgb(outIdx);
    }
    int l1, l2, l3;
    uint i10 = fetch_sheet_xy(x0 + 1, y0, l1);
    uint i01 = fetch_sheet_xy(x0, y0 + 1, l2);
    uint i11 = fetch_sheet_xy(x0 + 1, y0 + 1, l3);
    vec3 c00 = pal_rgb(outIdx);
    vec3 c10 = pal_rgb(i10);
    vec3 c01 = pal_rgb(i01);
    vec3 c11 = pal_rgb(i11);
    return mix(mix(c00, c10, f.x), mix(c01, c11, f.x), f.y);
}

// Chromakey-0 bilinear: averages RGB strictly over non-zero texels so
// foliage, fences, and water cutouts never develop dark border fringes.
vec3 sample_sheet_rgb_chromakey(vec2 uv, out uint outIdx, out int outLayer, out float outCov) {
    vec2 fl = floor(uv);
    vec2 f = uv - fl;
    int x0 = int(fl.x);
    int y0 = int(fl.y);
    outIdx = fetch_sheet_xy(x0, y0, outLayer);
    if (uGlideBilinear == 0) {
        outCov = (outIdx == 0u) ? 0.0 : 1.0;
        return pal_rgb(outIdx);
    }
    int l1, l2, l3;
    uint i10 = fetch_sheet_xy(x0 + 1, y0, l1);
    uint i01 = fetch_sheet_xy(x0, y0 + 1, l2);
    uint i11 = fetch_sheet_xy(x0 + 1, y0 + 1, l3);
    float w00 = (1.0 - f.x) * (1.0 - f.y);
    float w10 = f.x * (1.0 - f.y);
    float w01 = (1.0 - f.x) * f.y;
    float w11 = f.x * f.y;
    vec3 sum = vec3(0.0);
    float wsum = 0.0;
    if (outIdx != 0u) { sum += pal_rgb(outIdx) * w00; wsum += w00; }
    if (i10 != 0u) { sum += pal_rgb(i10) * w10; wsum += w10; }
    if (i01 != 0u) { sum += pal_rgb(i01) * w01; wsum += w01; }
    if (i11 != 0u) { sum += pal_rgb(i11) * w11; wsum += w11; }
    outCov = wsum;
    return (wsum > 0.0001) ? (sum / wsum) : vec3(0.0);
}

// Zero-black bilinear for additive/darken sprites and lamps: index 0 contributes
// (0,0,0) so sprites feather smoothly to zero instead of popping on tile edges.
vec3 sample_sheet_rgb_zero_black(vec2 uv, out uint outIdx, out int outLayer, out bool allZero) {
    vec2 fl = floor(uv);
    vec2 f = uv - fl;
    int x0 = int(fl.x);
    int y0 = int(fl.y);
    outIdx = fetch_sheet_xy(x0, y0, outLayer);
    if (uGlideBilinear == 0) {
        allZero = (outIdx == 0u);
        return allZero ? vec3(0.0) : pal_rgb(outIdx);
    }
    int l1, l2, l3;
    uint i10 = fetch_sheet_xy(x0 + 1, y0, l1);
    uint i01 = fetch_sheet_xy(x0, y0 + 1, l2);
    uint i11 = fetch_sheet_xy(x0 + 1, y0 + 1, l3);
    allZero = (outIdx == 0u && i10 == 0u && i01 == 0u && i11 == 0u);
    if (allZero) return vec3(0.0);
    vec3 c00 = (outIdx == 0u) ? vec3(0.0) : pal_rgb(outIdx);
    vec3 c10 = (i10 == 0u) ? vec3(0.0) : pal_rgb(i10);
    vec3 c01 = (i01 == 0u) ? vec3(0.0) : pal_rgb(i01);
    vec3 c11 = (i11 == 0u) ? vec3(0.0) : pal_rgb(i11);
    return mix(mix(c00, c10, f.x), mix(c01, c11, f.x), f.y);
}

void main() {
    if (vMode == 0) {
        uint colorIdx = uint(int(floor(vUv.y + 0.5)) & 255);
        FragRgba = vec4(pal_rgb(colorIdx), 1.0);
        FragIdx = uvec2(colorIdx, uint(vFlags));
    } else if (vMode == 1) {
        int shadeIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        int colorIdx = int(floor(vUv.y + 0.5)) & 255;
        uint outIdx = texelFetch(uLuts, ivec3(shadeIdx, colorIdx, 0), 0).r;
        FragRgba = vec4(pal_rgb(outIdx), 1.0);
        FragIdx = uvec2(outIdx, uint(vFlags));
    } else if (vMode == 2) {
        int layer = 0;
        uint idx = 0u;
        vec3 rgb;
        if (uHasHdPage != 0) {
            idx = sample_sheet_index(vUv, layer);
            if (layer == uHdLayer) {
                vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
                rgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0);
            } else {
                rgb = sample_sheet_rgb_opaque(vUv, idx, layer);
            }
        } else {
            rgb = sample_sheet_rgb_opaque(vUv, idx, layer);
        }
        FragRgba = vec4(rgb, 1.0);
        FragIdx = uvec2(idx, uint(vFlags));
    } else if (vMode == 3) {
        int layer = 0;
        uint idx = 0u;
        vec3 rgb;
        if (uHasHdPage != 0) {
            idx = sample_sheet_index(vUv, layer);
            if (layer == uHdLayer) {
                vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
                if (uHdHasAlpha != 0) {
                    if (hd.a < 0.5) discard;
                } else {
                    if (idx == 0u) discard;
                }
                rgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0);
            } else {
                float cov = 0.0;
                rgb = sample_sheet_rgb_chromakey(vUv, idx, layer, cov);
                if (cov < 0.5) discard;
            }
        } else {
            float cov = 0.0;
            rgb = sample_sheet_rgb_chromakey(vUv, idx, layer, cov);
            if (cov < 0.5) discard;
        }
        FragRgba = vec4(rgb, 1.0);
        FragIdx = uvec2(idx, uint(vFlags));
    } else if (vMode == 4) {
        int layer = 0;
        uint srcIdx = sample_sheet_index(vUv, layer);
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        int lid = clamp(vLutId, 0, 3);
        vec3 outRgb;
        if (uHasHdPage != 0 && layer == uHdLayer) {
            vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
            if (uHdHasAlpha != 0) {
                if (hd.a < 0.01) discard;
            } else {
                if (srcIdx == 0u) discard;
            }
            uint effIdx = srcIdx;
            if (effIdx == 0u) {
                int x0 = int(floor(vUv.x));
                int y0 = int(floor(vUv.y));
                const ivec2 offs[8] = ivec2[8](
                    ivec2(-1, 0), ivec2(1, 0), ivec2(0, -1), ivec2(0, 1),
                    ivec2(-1, -1), ivec2(1, -1), ivec2(-1, 1), ivec2(1, 1));
                for (int k = 0; k < 8; ++k) {
                    int nbLayer = -1;
                    uint nbIdx = fetch_sheet_xy(x0 + offs[k].x, y0 + offs[k].y, nbLayer);
                    if (nbLayer == layer && nbIdx != 0u) {
                        effIdx = nbIdx;
                        break;
                    }
                }
                if (effIdx == 0u) discard;
            }
            vec3 hdRgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0);
            vec4 ab = texelFetch(uLutBlend, ivec2(int(effIdx), lid), 0);
            float aScale = (uHdHasAlpha != 0) ? hd.a : 1.0;
            if (ab.a >= 0.98) {
                if ((ab.r + ab.g + ab.b) <= 0.025) discard;
                outRgb = clamp(dstRgb + hdRgb * aScale, 0.0, 1.0);
            } else {
                float blendA = clamp((1.0 - ab.a) * aScale, 0.0, 1.0);
                outRgb = clamp(mix(dstRgb, hdRgb, blendA), 0.0, 1.0);
            }
        } else {
            if (srcIdx == 0u) discard;
            vec4 ab = texelFetch(uLutBlend, ivec2(int(srcIdx), lid), 0);
            outRgb = clamp(ab.rgb + ab.a * dstRgb, 0.0, 1.0);
        }
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), int(srcIdx), lid), 0).r;
        uint cov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(outIdx, cov);
    } else if (vMode == 5) {
        int rowIdx = clamp(int(floor(vUv.x + 0.5)), 0, 255);
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        int lid = clamp(vLutId, 0, 3);
        vec4 ab = texelFetch(uLutBlend, ivec2(rowIdx, lid), 0);
        vec3 outRgb = clamp(ab.rgb + ab.a * dstRgb, 0.0, 1.0);
        uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), rowIdx, lid), 0).r;
        uint cov = (dst.g == 1u) ? 1u : (vFlags != 0 ? uint(vFlags) : dst.g);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(outIdx, cov);
    } else if (vMode == 6) {
        // 3Dfx Textured Translucent (0x13 / 0x77 / 0x07): Src * A + Dst * (1 - A)
        int layer = 0;
        uint srcIdx = 0u;
        float alpha = float(vLutId & 255) / 255.0;
        vec3 texRgb;
        float cov = 1.0;
        if (uHasHdPage != 0) {
            srcIdx = sample_sheet_index(vUv, layer);
            if (layer == uHdLayer) {
                vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
                texRgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0);
                cov = (uHdHasAlpha != 0) ? hd.a : ((srcIdx != 0u) ? 1.0 : 0.0);
            } else {
                texRgb = sample_sheet_rgb_chromakey(vUv, srcIdx, layer, cov);
            }
        } else {
            texRgb = sample_sheet_rgb_chromakey(vUv, srcIdx, layer, cov);
        }
        if (cov < 0.01) discard;
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = mix(dstRgb, texRgb, clamp(alpha * cov, 0.0, 1.0));
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    } else if (vMode == 7) {
        // 3Dfx Textured Additive (0x18 / 0x7C / 0x1A): Dst + Src * A
        int layer = 0;
        uint srcIdx = 0u;
        float alpha = float(vLutId & 255) / 255.0;
        vec3 texRgb;
        if (uHasHdPage != 0) {
            srcIdx = sample_sheet_index(vUv, layer);
            if (layer == uHdLayer) {
                vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
                float aScale = (uHdHasAlpha != 0) ? hd.a : ((srcIdx != 0u) ? 1.0 : 0.0);
                if (aScale < 0.01) discard;
                texRgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0) * aScale;
            } else {
                bool allZero = false;
                texRgb = sample_sheet_rgb_zero_black(vUv, srcIdx, layer, allZero);
                if (allZero) discard;
            }
        } else {
            bool allZero = false;
            texRgb = sample_sheet_rgb_zero_black(vUv, srcIdx, layer, allZero);
            if (allZero) discard;
        }
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = clamp(dstRgb + texRgb * alpha, 0.0, 1.0);
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    } else if (vMode == 8) {
        // 3Dfx Textured Darken (0x1B): Dst * (1 - SrcColor)
        int layer = 0;
        uint srcIdx = 0u;
        vec3 texRgb;
        if (uHasHdPage != 0) {
            srcIdx = sample_sheet_index(vUv, layer);
            if (layer == uHdLayer) {
                vec4 hd = texture(uHdPage, compute_hd_uv(vUv));
                float aScale = (uHdHasAlpha != 0) ? hd.a : ((srcIdx != 0u) ? 1.0 : 0.0);
                if (aScale < 0.01) discard;
                texRgb = clamp(hd.rgb * uEnvScale + uEnvBias, 0.0, 1.0) * aScale;
            } else {
                bool allZero = false;
                texRgb = sample_sheet_rgb_zero_black(vUv, srcIdx, layer, allZero);
                if (allZero) discard;
            }
        } else {
            bool allZero = false;
            texRgb = sample_sheet_rgb_zero_black(vUv, srcIdx, layer, allZero);
            if (allZero) discard;
        }
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = clamp(dstRgb * (vec3(1.0) - texRgb), 0.0, 1.0);
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    } else if (vMode == 9) {
        // 3Dfx Untextured Translucent RGB (0x14 shadow / 0x02 point)
        vec4 c = unpack_argb(vLutId);
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = mix(dstRgb, c.rgb, c.a);
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    } else if (vMode == 10) {
        // 3Dfx Untextured Additive RGB (0x1C ghost car & 0x0D gradient rain)
        vec4 c = mix(unpack_argb(vLutId), unpack_argb(vByteOffset), clamp(vUv.x, 0.0, 1.0));
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = clamp(dstRgb + c.rgb * c.a, 0.0, 1.0);
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    } else {
        // 3Dfx Untextured Darken RGB (0x1D skidmarks / shadows): Dst * (1 - SrcColor)
        vec4 c = unpack_argb(vLutId);
        ivec2 fragP = ivec2(gl_FragCoord.xy);
        uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
        vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
        vec3 outRgb = clamp(dstRgb * (vec3(1.0) - c.rgb), 0.0, 1.0);
        uint outCov = (dst.g == 1u) ? 1u : uint(vFlags);
        FragRgba = vec4(outRgb, 1.0);
        FragIdx = uvec2(dst.r, outCov);
    }
}
)GLSL";

const char* kHdSeamFrag = R"GLSL(#version 330 core
uniform usampler2D uSrcIdx;
uniform sampler2D uSrcRgba;
uniform ivec4 uVpBounds;
uniform int uRadius;
layout (location = 0) out vec4 FragRgba;
layout (location = 1) out uvec2 FragIdx;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    uvec2 cur = texelFetch(uSrcIdx, p, 0).rg;
    vec4 curRgb = texelFetch(uSrcRgba, p, 0);
    if (cur.g != 0u) {
        FragRgba = curRgb;
        FragIdx = cur;
        return;
    }
    const ivec2 dirs[4] = ivec2[4](ivec2(1, 0), ivec2(0, 1), ivec2(1, 1), ivec2(1, -1));
    int bestDist = 9999;
    uint bestIdx = cur.r;
    vec4 bestRgb = curRgb;
    bool sealed = false;
    for (int a = 0; a < 4; ++a) {
        ivec2 d = dirs[a];
        int dPos = 0;
        uint idxPos = 0u;
        vec4 rgbPos = curRgb;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p + d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dPos = s; idxPos = v.r; rgbPos = texelFetch(uSrcRgba, q, 0); break; }
        }
        if (dPos == 0) continue;
        int dNeg = 0;
        uint idxNeg = 0u;
        vec4 rgbNeg = curRgb;
        for (int s = 1; s <= uRadius; ++s) {
            ivec2 q = p - d * s;
            if (q.x < uVpBounds.x || q.x > uVpBounds.z || q.y < uVpBounds.y || q.y > uVpBounds.w) break;
            uvec2 v = texelFetch(uSrcIdx, q, 0).rg;
            if (v.g == 1u) { dNeg = s; idxNeg = v.r; rgbNeg = texelFetch(uSrcRgba, q, 0); break; }
        }
        if (dNeg == 0) continue;
        int total = dPos + dNeg;
        if (total < bestDist) {
            bestDist = total;
            bestIdx = (dPos <= dNeg) ? idxPos : idxNeg;
            bestRgb = (dPos <= dNeg) ? rgbPos : rgbNeg;
            sealed = true;
        }
    }
    FragRgba = sealed ? bestRgb : curRgb;
    FragIdx = sealed ? uvec2(bestIdx, 1u) : cur;
}
)GLSL";

const char* kHdOverlayFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uTex;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform sampler2D uDstRgba;
uniform sampler2D uLutBlend;
uniform int uLutRow;
layout (location = 0) out vec4 FragRgba;
layout (location = 1) out uvec2 FragIdx;
void main() {
    ivec2 sz = textureSize(uTex, 0);
    ivec2 p = clamp(ivec2(vUv * vec2(sz)), ivec2(0), sz - ivec2(1));
    uint srcIdx = texelFetch(uTex, p, 0).r;
    if (srcIdx == 0u) discard;
    ivec2 fragP = ivec2(gl_FragCoord.xy);
    uint dstIdx = texelFetch(uDstIdx, fragP, 0).r;
    vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
    int lid = clamp(uLutRow, 0, 3);
    vec4 ab = texelFetch(uLutBlend, ivec2(int(srcIdx), lid), 0);
    uint outIdx = texelFetch(uLuts, ivec3(int(dstIdx), int(srcIdx), lid), 0).r;
    FragRgba = vec4(clamp(ab.rgb + ab.a * dstRgb, 0.0, 1.0), 1.0);
    FragIdx = uvec2(outIdx, 2u);
}
)GLSL";

const char* kHdWaveFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform usampler2D uGrad;
uniform usampler2DArray uLuts;
uniform usampler2D uDstIdx;
uniform sampler2D uDstRgba;
uniform sampler2D uLutBlend;
uniform vec2 uCanvas;
uniform float uProgress;
uniform bool uRetainLight;
layout (location = 0) out vec4 FragRgba;
layout (location = 1) out uvec2 FragIdx;
void main() {
    float px = vUv.x * uCanvas.x;
    float py = (1.0 - vUv.y) * uCanvas.y;
    float scaleH = uCanvas.y / 200.0;
    float radius = 4.0 * uProgress * scaleH;
    float halfH = uCanvas.y * 0.5;
    float halfW = uCanvas.x * 0.5;
    float lower = halfH - radius;
    float shift = 0.0;
    if (radius > 0.001 && py > lower && py < halfH + radius) {
        float norm = clamp(((py - lower) / (2.0 * radius) - 0.5) * 2.0, -1.0, 1.0);
        float arc = asin(norm);
        shift = max(0.0, cos(arc) * 0.75 * radius * (uCanvas.x / max(1.0, uCanvas.y)));
    }
    if (shift > halfW + 4.0 * scaleH) discard;
    int rowIdx = clamp(int(shift * (400.0 / max(1.0, halfW))), 0, 404);
    int colIdx = clamp(int(400.0 + (px - halfW) * (400.0 / max(1.0, halfW))), 0, 799);
    uint lighting = texelFetch(uGrad, ivec2(colIdx, rowIdx), 0).r;
    ivec2 fragP = ivec2(gl_FragCoord.xy);
    uvec2 dst = texelFetch(uDstIdx, fragP, 0).rg;
    vec3 dstRgb = texelFetch(uDstRgba, fragP, 0).rgb;
    vec4 ab = texelFetch(uLutBlend, ivec2(int(lighting), 3), 0);
    uint outIdx = texelFetch(uLuts, ivec3(int(dst.r), int(lighting), 3), 0).r;
    uint light = uRetainLight ? min(20u, (dst.g >> 2u) + lighting) : 0u;
    uint coverage = (dst.g & 3u) == 3u ? 3u : 2u;
    FragRgba = vec4(clamp(ab.rgb + ab.a * dstRgb, 0.0, 1.0), 1.0);
    FragIdx = uvec2(outIdx, coverage | (light << 2u));
}
)GLSL";

const char* kHdPromoteFrag = R"GLSL(#version 330 core
uniform usampler2D uIdxTex;
uniform sampler2D uPalette;
layout (location = 0) out vec4 FragRgba;
void main() {
    uint idx = texelFetch(uIdxTex, ivec2(gl_FragCoord.xy), 0).r;
    FragRgba = vec4(texelFetch(uPalette, ivec2(int(idx), 0), 0).rgb, 1.0);
}
)GLSL";

void fit_lut_rows_rgba(std::span<const u8> lut, const hal::Palette256& palette, f32* dst_rgba) {
    if (lut.size() < 65536) {
        for (std::size_t s = 0; s < 256; ++s) {
            dst_rgba[s * 4 + 0] = 0.0f;
            dst_rgba[s * 4 + 1] = 0.0f;
            dst_rgba[s * 4 + 2] = 0.0f;
            dst_rgba[s * 4 + 3] = 1.0f;
        }
        return;
    }
    struct Rgb {
        f64 r, g, b;
    };
    std::array<Rgb, 256> pal{};
    f64 xr = 0.0, xg = 0.0, xb = 0.0;
    for (std::size_t d = 0; d < 256; ++d) {
        pal[d] = {palette[d].r / 255.0, palette[d].g / 255.0, palette[d].b / 255.0};
        xr += pal[d].r;
        xg += pal[d].g;
        xb += pal[d].b;
    }
    xr /= 256.0;
    xg /= 256.0;
    xb /= 256.0;
    f64 den = 0.0;
    for (std::size_t d = 0; d < 256; ++d) {
        const f64 dr = pal[d].r - xr, dg = pal[d].g - xg, db = pal[d].b - xb;
        den += dr * dr + dg * dg + db * db;
    }
    for (std::size_t s = 0; s < 256; ++s) {
        const u8* row = lut.data() + (s << 8);
        bool is_id = true, is_const = true;
        const u8 c0 = row[0];
        for (std::size_t d = 0; d < 256; ++d) {
            if (row[d] != static_cast<u8>(d)) is_id = false;
            if (row[d] != c0) is_const = false;
            if (!is_id && !is_const) break;
        }
        if (is_id) {
            dst_rgba[s * 4 + 0] = 0.0f;
            dst_rgba[s * 4 + 1] = 0.0f;
            dst_rgba[s * 4 + 2] = 0.0f;
            dst_rgba[s * 4 + 3] = 1.0f;
            continue;
        }
        if (is_const) {
            dst_rgba[s * 4 + 0] = static_cast<f32>(pal[c0].r);
            dst_rgba[s * 4 + 1] = static_cast<f32>(pal[c0].g);
            dst_rgba[s * 4 + 2] = static_cast<f32>(pal[c0].b);
            dst_rgba[s * 4 + 3] = 0.0f;
            continue;
        }
        f64 yr = 0.0, yg = 0.0, yb = 0.0;
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& y = pal[row[d]];
            yr += y.r;
            yg += y.g;
            yb += y.b;
        }
        yr /= 256.0;
        yg /= 256.0;
        yb /= 256.0;
        f64 num = 0.0;
        for (std::size_t d = 0; d < 256; ++d) {
            const auto& x = pal[d];
            const auto& y = pal[row[d]];
            num += (x.r - xr) * (y.r - yr) + (x.g - xg) * (y.g - yg) + (x.b - xb) * (y.b - yb);
        }
        const f64 mul = (den > 1e-9) ? std::clamp(num / den, 0.0, 1.0) : 0.0;
        dst_rgba[s * 4 + 0] = static_cast<f32>(std::clamp(yr - mul * xr, 0.0, 1.0));
        dst_rgba[s * 4 + 1] = static_cast<f32>(std::clamp(yg - mul * xg, 0.0, 1.0));
        dst_rgba[s * 4 + 2] = static_cast<f32>(std::clamp(yb - mul * xb, 0.0, 1.0));
        dst_rgba[s * 4 + 3] = static_cast<f32>(mul);
    }
}

} // namespace

GlIndexedPipeline::~GlIndexedPipeline() {
    shutdown();
}

void GlIndexedPipeline::shutdown() {
    if (!gl_) return;
    if (idx_fbo_) gl_->DeleteFramebuffers(1, &idx_fbo_);
    if (idx_tex_) gl_->DeleteTextures(1, &idx_tex_);
    if (snap_fbo_) gl_->DeleteFramebuffers(1, &snap_fbo_);
    if (snap_tex_) gl_->DeleteTextures(1, &snap_tex_);
    if (rgba_fbo_) gl_->DeleteFramebuffers(1, &rgba_fbo_);
    if (rgba_tex_) gl_->DeleteTextures(1, &rgba_tex_);
    if (rgba_prog_) gl_->DeleteProgram(rgba_prog_);
    if (rgba_mark_prog_) gl_->DeleteProgram(rgba_mark_prog_);
    if (hd_scene_fbo_) gl_->DeleteFramebuffers(1, &hd_scene_fbo_);
    if (hd_scene_tex_) gl_->DeleteTextures(1, &hd_scene_tex_);
    if (hd_snap_fbo_) gl_->DeleteFramebuffers(1, &hd_snap_fbo_);
    if (hd_snap_tex_) gl_->DeleteTextures(1, &hd_snap_tex_);
    if (lut_blend_tex_) gl_->DeleteTextures(1, &lut_blend_tex_);
    if (hd_scene_prog_) gl_->DeleteProgram(hd_scene_prog_);
    if (hd_seam_prog_) gl_->DeleteProgram(hd_seam_prog_);
    if (hd_overlay_prog_) gl_->DeleteProgram(hd_overlay_prog_);
    if (hd_wave_prog_) gl_->DeleteProgram(hd_wave_prog_);
    if (hd_promote_prog_) gl_->DeleteProgram(hd_promote_prog_);
    if (sheets_tex_) gl_->DeleteTextures(1, &sheets_tex_);
    if (palette_tex_) gl_->DeleteTextures(1, &palette_tex_);
    if (luts_tex_) gl_->DeleteTextures(1, &luts_tex_);
    if (wave_tex_) gl_->DeleteTextures(1, &wave_tex_);

    if (scene_vbo_) gl_->DeleteBuffers(1, &scene_vbo_);
    if (scene_vao_) gl_->DeleteVertexArrays(1, &scene_vao_);
    if (scene_prog_) gl_->DeleteProgram(scene_prog_);

    if (seam_vbo_) gl_->DeleteBuffers(1, &seam_vbo_);
    if (seam_vao_) gl_->DeleteVertexArrays(1, &seam_vao_);
    if (seam_prog_) gl_->DeleteProgram(seam_prog_);

    if (overlay_vbo_) gl_->DeleteBuffers(1, &overlay_vbo_);
    if (overlay_vao_) gl_->DeleteVertexArrays(1, &overlay_vao_);
    if (overlay_prog_) gl_->DeleteProgram(overlay_prog_);

    if (wave_vbo_) gl_->DeleteBuffers(1, &wave_vbo_);
    if (wave_vao_) gl_->DeleteVertexArrays(1, &wave_vao_);
    if (wave_prog_) gl_->DeleteProgram(wave_prog_);

    if (resolve_vbo_) gl_->DeleteBuffers(1, &resolve_vbo_);
    if (resolve_vao_) gl_->DeleteVertexArrays(1, &resolve_vao_);
    if (resolve_prog_) gl_->DeleteProgram(resolve_prog_);

    idx_fbo_ = idx_tex_ = snap_fbo_ = snap_tex_ = 0;
    idx_w_ = idx_h_ = 0;
    sheets_tex_ = palette_tex_ = luts_tex_ = 0;
    wave_tex_ = 0;
    rgba_fbo_ = rgba_tex_ = rgba_prog_ = rgba_mark_prog_ = 0;
    rgba_active_ = rgba_failed_ = false;
    hd_scene_fbo_ = hd_scene_tex_ = hd_snap_fbo_ = hd_snap_tex_ = lut_blend_tex_ = 0;
    hd_scene_prog_ = hd_seam_prog_ = hd_overlay_prog_ = hd_wave_prog_ = hd_promote_prog_ = 0;
    hd_scene_active_ = hd_failed_ = idx_touched_this_frame_ = false;
    glide_state_ = {};
    lut_blend_dirty_ = true;
    hd_pages_.clear();
    for (auto& raw : lut_raw_bytes_) raw.clear();
    opaque_hd_ = blend_hd_ = {};
    opaque_hd_layer_ = blend_hd_layer_ = -1;
    total_layers_ = 0;
    palette_valid_ = false;
    scissor_enabled_ = false;
    sheet_cache_.clear();
    sheet_base_bytes_.clear();
    lut_cache_ = {};
    scene_vbo_ = scene_vao_ = scene_prog_ = 0;
    seam_vbo_ = seam_vao_ = seam_prog_ = 0;
    overlay_vbo_ = overlay_vao_ = overlay_prog_ = 0;
    wave_vbo_ = wave_vao_ = wave_prog_ = 0;
    resolve_vbo_ = resolve_vao_ = resolve_prog_ = 0;
    gl_ = nullptr;
}

bool GlIndexedPipeline::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    api.GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &max_array_layers_);
    if (max_array_layers_ < 4) max_array_layers_ = 256;

    scene_prog_ = link_gl_program(api, kSceneVert, kSceneFrag, error);
    if (!scene_prog_) return false;
    scene_u_sheets_ = api.GetUniformLocation(scene_prog_, "uSheets");
    scene_u_luts_ = api.GetUniformLocation(scene_prog_, "uLuts");
    scene_u_dst_idx_ = api.GetUniformLocation(scene_prog_, "uDstIdx");
    scene_u_total_layers_ = api.GetUniformLocation(scene_prog_, "uTotalLayers");

    api.GenVertexArrays(1, &scene_vao_);
    api.GenBuffers(1, &scene_vbo_);
    api.BindVertexArray(scene_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, scene_vbo_);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(IndexedVertex),
                            reinterpret_cast<const void*>(offsetof(IndexedVertex, x)));
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(IndexedVertex),
                            reinterpret_cast<const void*>(offsetof(IndexedVertex, u)));
    api.EnableVertexAttribArray(2);
    api.VertexAttribIPointer(2, 1, GL_INT, sizeof(IndexedVertex),
                             reinterpret_cast<const void*>(offsetof(IndexedVertex, mode)));
    api.EnableVertexAttribArray(3);
    api.VertexAttribIPointer(3, 1, GL_INT, sizeof(IndexedVertex),
                             reinterpret_cast<const void*>(offsetof(IndexedVertex, lut_id)));
    api.EnableVertexAttribArray(4);
    api.VertexAttribIPointer(4, 1, GL_INT, sizeof(IndexedVertex),
                             reinterpret_cast<const void*>(offsetof(IndexedVertex, byte_offset)));
    api.EnableVertexAttribArray(5);
    api.VertexAttribIPointer(5, 1, GL_INT, sizeof(IndexedVertex),
                             reinterpret_cast<const void*>(offsetof(IndexedVertex, flags)));

    auto make_quad_vao = [&](GLuint& vao, GLuint& vbo) {
        api.GenVertexArrays(1, &vao);
        api.GenBuffers(1, &vbo);
        api.BindVertexArray(vao);
        api.BindBuffer(GL_ARRAY_BUFFER, vbo);
        api.BufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(f32), nullptr, GL_DYNAMIC_DRAW);
        api.EnableVertexAttribArray(0);
        api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32), nullptr);
        api.EnableVertexAttribArray(1);
        api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32),
                                reinterpret_cast<const void*>(2 * sizeof(f32)));
    };

    seam_prog_ = link_gl_program(api, kQuadVert, kSeamFrag, error);
    if (!seam_prog_) return false;
    seam_u_src_idx_ = api.GetUniformLocation(seam_prog_, "uSrcIdx");
    seam_u_vp_bounds_ = api.GetUniformLocation(seam_prog_, "uVpBounds");
    seam_u_radius_ = api.GetUniformLocation(seam_prog_, "uRadius");
    make_quad_vao(seam_vao_, seam_vbo_);

    overlay_prog_ = link_gl_program(api, kQuadVert, kOverlayFrag, error);
    if (!overlay_prog_) return false;
    overlay_u_tex_ = api.GetUniformLocation(overlay_prog_, "uTex");
    overlay_u_luts_ = api.GetUniformLocation(overlay_prog_, "uLuts");
    overlay_u_dst_idx_ = api.GetUniformLocation(overlay_prog_, "uDstIdx");
    overlay_u_lut_row_ = api.GetUniformLocation(overlay_prog_, "uLutRow");
    make_quad_vao(overlay_vao_, overlay_vbo_);

    wave_prog_ = link_gl_program(api, kQuadVert, kWaveFrag, error);
    if (!wave_prog_) return false;
    wave_u_grad_ = api.GetUniformLocation(wave_prog_, "uGrad");
    wave_u_luts_ = api.GetUniformLocation(wave_prog_, "uLuts");
    wave_u_dst_idx_ = api.GetUniformLocation(wave_prog_, "uDstIdx");
    wave_u_canvas_ = api.GetUniformLocation(wave_prog_, "uCanvas");
    wave_u_progress_ = api.GetUniformLocation(wave_prog_, "uProgress");
    wave_u_retain_light_ = api.GetUniformLocation(wave_prog_, "uRetainLight");
    make_quad_vao(wave_vao_, wave_vbo_);

    resolve_prog_ = link_gl_program(api, kQuadVert, kResolveFrag, error);
    if (!resolve_prog_) return false;
    resolve_u_idx_tex_ = api.GetUniformLocation(resolve_prog_, "uIdxTex");
    resolve_u_palette_ = api.GetUniformLocation(resolve_prog_, "uPalette");
    resolve_u_src_size_ = api.GetUniformLocation(resolve_prog_, "uSrcSize");
    resolve_u_canvas_gl_ = api.GetUniformLocation(resolve_prog_, "uCanvasGl");
    resolve_u_divider_x_ = api.GetUniformLocation(resolve_prog_, "uDividerX");
    resolve_u_filter_linear_ = api.GetUniformLocation(resolve_prog_, "uFilterLinear");
    resolve_u_overlay_ = api.GetUniformLocation(resolve_prog_, "uOverlay");
    resolve_u_rgba_ = api.GetUniformLocation(resolve_prog_, "uRgba");
    resolve_u_has_rgba_ = api.GetUniformLocation(resolve_prog_, "uHasRgba");
    resolve_u_hd_scene_ = api.GetUniformLocation(resolve_prog_, "uHdScene");
    resolve_u_use_hd_scene_ = api.GetUniformLocation(resolve_prog_, "uUseHdScene");
    make_quad_vao(resolve_vao_, resolve_vbo_);

    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);

    api.ActiveTexture(GL_TEXTURE0);
    api.GenTextures(1, &sheets_tex_);
    api.BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    std::vector<u8> zero_layer(65536, 0);
    api.TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, 1, 0, GL_RED_INTEGER,
                   GL_UNSIGNED_BYTE, zero_layer.data());
    total_layers_ = 1;

    api.GenTextures(1, &palette_tex_);
    api.BindTexture(GL_TEXTURE_2D, palette_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   palette_rgba_.data());

    lut_identity_.resize(65536);
    for (u32 s = 0; s < 256; ++s) {
        for (u32 d = 0; d < 256; ++d) {
            lut_identity_[(s << 8) | d] = static_cast<u8>(d);
        }
    }

    api.GenTextures(1, &luts_tex_);
    api.BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, 4, 0, GL_RED_INTEGER,
                   GL_UNSIGNED_BYTE, nullptr);
    for (GLint layer = 0; layer < 4; ++layer) {
        api.TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, 256, 256, 1, GL_RED_INTEGER,
                          GL_UNSIGNED_BYTE, lut_identity_.data());
    }

    api.GenTextures(1, &wave_tex_);
    api.BindTexture(GL_TEXTURE_2D, wave_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    const auto grad = gfx::wave_gradient();
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, 800, 405, 0, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                   grad.data());

    api.BindVertexArray(0);
    api.ActiveTexture(GL_TEXTURE0);
    return true;
}

bool GlIndexedPipeline::ensure_fbos(i32 w, i32 h) {
    if (w <= 0 || h <= 0) return false;
    if (idx_fbo_ && snap_fbo_ && idx_w_ == w && idx_h_ == h) return true;
    if (rgba_fbo_) gl_->DeleteFramebuffers(1, &rgba_fbo_);
    if (rgba_tex_) gl_->DeleteTextures(1, &rgba_tex_);
    rgba_fbo_ = rgba_tex_ = 0;
    rgba_failed_ = false;
    if (hd_scene_fbo_) gl_->DeleteFramebuffers(1, &hd_scene_fbo_);
    if (hd_scene_tex_) gl_->DeleteTextures(1, &hd_scene_tex_);
    if (hd_snap_fbo_) gl_->DeleteFramebuffers(1, &hd_snap_fbo_);
    if (hd_snap_tex_) gl_->DeleteTextures(1, &hd_snap_tex_);
    hd_scene_fbo_ = hd_scene_tex_ = hd_snap_fbo_ = hd_snap_tex_ = 0;
    hd_failed_ = false;
    if (idx_fbo_) {
        gl_->DeleteFramebuffers(1, &idx_fbo_);
        idx_fbo_ = 0;
    }
    if (idx_tex_) {
        gl_->DeleteTextures(1, &idx_tex_);
        idx_tex_ = 0;
    }
    if (snap_fbo_) {
        gl_->DeleteFramebuffers(1, &snap_fbo_);
        snap_fbo_ = 0;
    }
    if (snap_tex_) {
        gl_->DeleteTextures(1, &snap_tex_);
        snap_tex_ = 0;
    }

    auto make_rg8ui_fbo = [&](GLuint& fbo, GLuint& tex) -> bool {
        gl_->GenTextures(1, &tex);
        gl_->BindTexture(GL_TEXTURE_2D, tex);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RG8UI, w, h, 0, GL_RG_INTEGER, GL_UNSIGNED_BYTE,
                        nullptr);

        gl_->GenFramebuffers(1, &fbo);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, fbo);
        gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        const bool ok = (gl_->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        return ok;
    };

    if (!make_rg8ui_fbo(idx_fbo_, idx_tex_) || !make_rg8ui_fbo(snap_fbo_, snap_tex_)) {
        if (idx_fbo_) gl_->DeleteFramebuffers(1, &idx_fbo_);
        if (idx_tex_) gl_->DeleteTextures(1, &idx_tex_);
        if (snap_fbo_) gl_->DeleteFramebuffers(1, &snap_fbo_);
        if (snap_tex_) gl_->DeleteTextures(1, &snap_tex_);
        idx_fbo_ = idx_tex_ = snap_fbo_ = snap_tex_ = 0;
        idx_w_ = idx_h_ = 0;
        return false;
    }
    idx_w_ = w;
    idx_h_ = h;
    return true;
}

bool GlIndexedPipeline::begin_frame(i32 render_w, i32 render_h) {
    if (!gl_ || !ensure_fbos(render_w, render_h)) return false;
    rgba_active_ = false;
    hd_scene_active_ = false;
    glide_state_ = {};
    idx_touched_this_frame_ = false;
    hd_pages_.clear();
    env_scale_ = {1.0f, 1.0f, 1.0f};
    env_bias_ = {0.0f, 0.0f, 0.0f};
    opaque_hd_ = blend_hd_ = {};
    opaque_hd_layer_ = blend_hd_layer_ = -1;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;
    gl_->Viewport(0, 0, idx_w_, idx_h_);
    const GLuint zero_px[4] = {0u, 0u, 0u, 0u};
    gl_->ClearBufferuiv(GL_COLOR, 0, zero_px);
    return true;
}

void GlIndexedPipeline::clear_viewport(u8 color_idx, u8 cov_flag) {
    if (!gl_) return;
    idx_touched_this_frame_ = true;
    const GLuint px[4] = {static_cast<GLuint>(color_idx), static_cast<GLuint>(cov_flag), 0u, 0u};
    if (hd_scene_active_) {
        const auto& c = cached_palette_[color_idx];
        const GLfloat rgba[4] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1.0f};
        gl_->ClearBufferfv(GL_COLOR, 0, rgba);
        gl_->ClearBufferuiv(GL_COLOR, 1, px);
    } else {
        gl_->ClearBufferuiv(GL_COLOR, 0, px);
    }
}

void GlIndexedPipeline::set_viewport_top_down(const PixelRect& r, bool scissor) {
    if (!gl_) return;
    const i32 gl_y = idx_h_ - (r.y + r.h);
    gl_->Viewport(r.x, gl_y, r.w, r.h);
    scissor_enabled_ = scissor;
    if (scissor) {
        gl_->Enable(GL_SCISSOR_TEST);
        gl_->Scissor(r.x, gl_y, r.w, r.h);
    } else {
        gl_->Disable(GL_SCISSOR_TEST);
    }
}

void GlIndexedPipeline::disable_scissor() {
    if (!gl_) return;
    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;
}

void GlIndexedPipeline::sync_sheets(const gfx::LisaTextures& textures) {
    if (!gl_) return;
    const std::size_t count = textures.sheets.size();
    bool needs_realloc = (count != sheet_cache_.size());
    i32 needed_layers = 0;

    if (!needs_realloc) {
        for (std::size_t i = 0; i < count; ++i) {
            const auto span = textures.sheets[i].mip_level(0);
            const i32 layers = span.empty() ? 0 : static_cast<i32>((span.size() + 65535) / 65536);
            if (layers != sheet_cache_[i].layer_count) {
                needs_realloc = true;
                break;
            }
            needed_layers += layers;
        }
    }
    if (needs_realloc) {
        sheet_cache_.assign(count, {});
        sheet_base_bytes_.assign(count, 0);
        needed_layers = 0;
        for (std::size_t i = 0; i < count; ++i) {
            const auto span = textures.sheets[i].mip_level(0);
            const i32 layers = span.empty() ? 0 : static_cast<i32>((span.size() + 65535) / 65536);
            sheet_cache_[i].base_layer = needed_layers;
            sheet_cache_[i].layer_count = layers;
            sheet_base_bytes_[i] = needed_layers * 65536;
            needed_layers += layers;
        }
        const i32 alloc_layers = std::clamp<i32>(needed_layers, 1, max_array_layers_);
        sheet_staging_.assign(static_cast<std::size_t>(alloc_layers) * 65536, 0);
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
        gl_->TexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8UI, 256, 256, alloc_layers, 0, GL_RED_INTEGER,
                        GL_UNSIGNED_BYTE, sheet_staging_.data());
        total_layers_ = alloc_layers;
    }

    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
    for (std::size_t i = 0; i < count; ++i) {
        const auto span = textures.sheets[i].mip_level(0);
        auto& entry = sheet_cache_[i];
        if (span.empty() || entry.layer_count <= 0) continue;
        if (entry.base_layer >= total_layers_) continue;
        const i32 upload_layers = std::min(entry.layer_count, total_layers_ - entry.base_layer);
        const u64 h = hash_sample(span);
        if (!needs_realloc && entry.ptr == span.data() && entry.size == span.size() &&
            entry.hash == h) {
            continue;
        }
        const std::size_t bytes = static_cast<std::size_t>(upload_layers) * 65536;
        if (sheet_staging_.size() < bytes) sheet_staging_.resize(bytes, 0);
        const std::size_t copy_bytes = std::min(span.size(), bytes);
        std::memcpy(sheet_staging_.data(), span.data(), copy_bytes);
        if (copy_bytes < bytes) {
            std::memset(sheet_staging_.data() + copy_bytes, 0, bytes - copy_bytes);
        }
        gl_->TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, entry.base_layer, 256, 256, upload_layers,
                           GL_RED_INTEGER, GL_UNSIGNED_BYTE, sheet_staging_.data());
        ++counters_.sheet_uploads;
        entry.ptr = span.data();
        entry.size = span.size();
        entry.hash = h;
    }
}

void GlIndexedPipeline::sync_palette(const hal::Palette256& palette) {
    if (!gl_) return;
    const bool pal_changed =
        !palette_valid_ || (std::memcmp(palette.data(), cached_palette_.data(), 768) != 0);
    if (!pal_changed) return;
    cached_palette_ = palette;
    palette_valid_ = true;
    for (std::size_t i = 0; i < 256; ++i) {
        palette_rgba_[i * 4 + 0] = palette[i].r;
        palette_rgba_[i * 4 + 1] = palette[i].g;
        palette_rgba_[i * 4 + 2] = palette[i].b;
        palette_rgba_[i * 4 + 3] = 255u;
    }
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
    gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                       palette_rgba_.data());
    lut_blend_dirty_ = true;
}

void GlIndexedPipeline::sync_luts(const std::array<std::span<const u8>, 4>& luts) {
    if (!gl_) return;
    bool bound = false;
    for (std::size_t layer = 0; layer < 4; ++layer) {
        const auto lut = luts[layer];
        const u8* src_ptr = (lut.size() >= 65536) ? lut.data() : lut_identity_.data();
        const std::size_t src_sz = (lut.size() >= 65536) ? lut.size() : lut_identity_.size();
        const u64 h = (lut.size() >= 65536) ? hash_sample(lut) : 0ull;
        auto& entry = lut_cache_[layer];
        if (entry.valid && entry.ptr == src_ptr && entry.size == src_sz && entry.hash == h) {
            continue;
        }
        if (!bound) {
            gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
            gl_->ActiveTexture(GL_TEXTURE1);
            gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
            bound = true;
        }
        gl_->TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, static_cast<GLint>(layer), 256, 256, 1,
                           GL_RED_INTEGER, GL_UNSIGNED_BYTE, src_ptr);
        ++counters_.lut_uploads;
        entry.ptr = src_ptr;
        entry.size = src_sz;
        entry.hash = h;
        entry.valid = true;
        lut_raw_bytes_[layer].assign(src_ptr, src_ptr + 65536u);
        lut_blend_dirty_ = true;
    }
    if (bound) gl_->ActiveTexture(GL_TEXTURE0);
}

bool GlIndexedPipeline::ensure_hd_resources() {
    if (!gl_ || !idx_fbo_ || hd_failed_) return false;
    if (!hd_scene_prog_) {
        std::string err;
        hd_scene_prog_ = link_gl_program(*gl_, kSceneVert, kHdSceneFrag, &err);
        if (hd_scene_prog_) hd_seam_prog_ = link_gl_program(*gl_, kQuadVert, kHdSeamFrag, &err);
        if (hd_seam_prog_)
            hd_overlay_prog_ = link_gl_program(*gl_, kQuadVert, kHdOverlayFrag, &err);
        if (hd_overlay_prog_) hd_wave_prog_ = link_gl_program(*gl_, kQuadVert, kHdWaveFrag, &err);
        if (hd_wave_prog_)
            hd_promote_prog_ = link_gl_program(*gl_, kQuadVert, kHdPromoteFrag, &err);
        if (!hd_promote_prog_) {
            SDL_Log("Cannot initialize HD 3D scene shaders: %s", err.c_str());
            if (hd_scene_prog_) gl_->DeleteProgram(hd_scene_prog_);
            if (hd_seam_prog_) gl_->DeleteProgram(hd_seam_prog_);
            if (hd_overlay_prog_) gl_->DeleteProgram(hd_overlay_prog_);
            if (hd_wave_prog_) gl_->DeleteProgram(hd_wave_prog_);
            hd_scene_prog_ = hd_seam_prog_ = hd_overlay_prog_ = hd_wave_prog_ = 0;
            hd_failed_ = true;
            return false;
        }
        hd_scene_u_sheets_ = gl_->GetUniformLocation(hd_scene_prog_, "uSheets");
        hd_scene_u_luts_ = gl_->GetUniformLocation(hd_scene_prog_, "uLuts");
        hd_scene_u_dst_idx_ = gl_->GetUniformLocation(hd_scene_prog_, "uDstIdx");
        hd_scene_u_palette_ = gl_->GetUniformLocation(hd_scene_prog_, "uPalette");
        hd_scene_u_dst_rgba_ = gl_->GetUniformLocation(hd_scene_prog_, "uDstRgba");
        hd_scene_u_lut_blend_ = gl_->GetUniformLocation(hd_scene_prog_, "uLutBlend");
        hd_scene_u_hd_page_ = gl_->GetUniformLocation(hd_scene_prog_, "uHdPage");
        hd_scene_u_total_layers_ = gl_->GetUniformLocation(hd_scene_prog_, "uTotalLayers");
        hd_scene_u_has_hd_page_ = gl_->GetUniformLocation(hd_scene_prog_, "uHasHdPage");
        hd_scene_u_hd_layer_ = gl_->GetUniformLocation(hd_scene_prog_, "uHdLayer");
        hd_scene_u_hd_has_alpha_ = gl_->GetUniformLocation(hd_scene_prog_, "uHdHasAlpha");
        hd_scene_u_env_scale_ = gl_->GetUniformLocation(hd_scene_prog_, "uEnvScale");
        hd_scene_u_env_bias_ = gl_->GetUniformLocation(hd_scene_prog_, "uEnvBias");
        hd_scene_u_glide_bilinear_ = gl_->GetUniformLocation(hd_scene_prog_, "uGlideBilinear");

        hd_seam_u_src_idx_ = gl_->GetUniformLocation(hd_seam_prog_, "uSrcIdx");
        hd_seam_u_src_rgba_ = gl_->GetUniformLocation(hd_seam_prog_, "uSrcRgba");
        hd_seam_u_vp_bounds_ = gl_->GetUniformLocation(hd_seam_prog_, "uVpBounds");
        hd_seam_u_radius_ = gl_->GetUniformLocation(hd_seam_prog_, "uRadius");

        hd_overlay_u_tex_ = gl_->GetUniformLocation(hd_overlay_prog_, "uTex");
        hd_overlay_u_luts_ = gl_->GetUniformLocation(hd_overlay_prog_, "uLuts");
        hd_overlay_u_dst_idx_ = gl_->GetUniformLocation(hd_overlay_prog_, "uDstIdx");
        hd_overlay_u_dst_rgba_ = gl_->GetUniformLocation(hd_overlay_prog_, "uDstRgba");
        hd_overlay_u_lut_blend_ = gl_->GetUniformLocation(hd_overlay_prog_, "uLutBlend");
        hd_overlay_u_lut_row_ = gl_->GetUniformLocation(hd_overlay_prog_, "uLutRow");

        hd_wave_u_grad_ = gl_->GetUniformLocation(hd_wave_prog_, "uGrad");
        hd_wave_u_luts_ = gl_->GetUniformLocation(hd_wave_prog_, "uLuts");
        hd_wave_u_dst_idx_ = gl_->GetUniformLocation(hd_wave_prog_, "uDstIdx");
        hd_wave_u_dst_rgba_ = gl_->GetUniformLocation(hd_wave_prog_, "uDstRgba");
        hd_wave_u_lut_blend_ = gl_->GetUniformLocation(hd_wave_prog_, "uLutBlend");
        hd_wave_u_canvas_ = gl_->GetUniformLocation(hd_wave_prog_, "uCanvas");
        hd_wave_u_progress_ = gl_->GetUniformLocation(hd_wave_prog_, "uProgress");
        hd_wave_u_retain_light_ = gl_->GetUniformLocation(hd_wave_prog_, "uRetainLight");

        hd_promote_u_idx_ = gl_->GetUniformLocation(hd_promote_prog_, "uIdxTex");
        hd_promote_u_palette_ = gl_->GetUniformLocation(hd_promote_prog_, "uPalette");
    }

    if (!lut_blend_tex_) {
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->GenTextures(1, &lut_blend_tex_);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256, 4, 0, GL_RGBA, GL_FLOAT, nullptr);
        lut_blend_dirty_ = true;
    }

    if (!hd_scene_fbo_) {
        auto make_mrt_fbo = [&](GLuint& fbo, GLuint& rgba_t, GLuint idx_t) -> bool {
            gl_->ActiveTexture(GL_TEXTURE0);
            gl_->GenTextures(1, &rgba_t);
            gl_->BindTexture(GL_TEXTURE_2D, rgba_t);
            gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, idx_w_, idx_h_, 0, GL_RGBA,
                            GL_UNSIGNED_BYTE, nullptr);

            gl_->GenFramebuffers(1, &fbo);
            gl_->BindFramebuffer(GL_FRAMEBUFFER, fbo);
            gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rgba_t,
                                      0);
            gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, idx_t,
                                      0);
            const GLenum bufs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
            gl_->DrawBuffers(2, bufs);
            return gl_->CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        };

        if (!make_mrt_fbo(hd_scene_fbo_, hd_scene_tex_, idx_tex_) ||
            !make_mrt_fbo(hd_snap_fbo_, hd_snap_tex_, snap_tex_)) {
            if (hd_scene_fbo_) gl_->DeleteFramebuffers(1, &hd_scene_fbo_);
            if (hd_scene_tex_) gl_->DeleteTextures(1, &hd_scene_tex_);
            if (hd_snap_fbo_) gl_->DeleteFramebuffers(1, &hd_snap_fbo_);
            if (hd_snap_tex_) gl_->DeleteTextures(1, &hd_snap_tex_);
            hd_scene_fbo_ = hd_scene_tex_ = hd_snap_fbo_ = hd_snap_tex_ = 0;
            gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
            hd_failed_ = true;
            return false;
        }
        gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    } else {
        // Re-sync COLOR_ATTACHMENT1 in case idx_tex_/snap_tex_ were swapped on an indexed frame.
        gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_fbo_);
        gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, idx_tex_, 0);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_snap_fbo_);
        gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, snap_tex_, 0);
        gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_active_ ? hd_scene_fbo_ : idx_fbo_);
    }
    return true;
}

void GlIndexedPipeline::bind_active_scene_fbo() {
    if (!gl_) return;
    if (hd_scene_active_ && hd_scene_fbo_) {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_fbo_);
        const GLenum bufs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        gl_->DrawBuffers(2, bufs);
    } else {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    }
}

void GlIndexedPipeline::sync_lut_blend_texture() {
    if (!gl_ || !lut_blend_tex_ || !lut_blend_dirty_) return;
    for (std::size_t layer = 0; layer < 4; ++layer) {
        const std::span<const u8> raw =
            lut_raw_bytes_[layer].size() >= 65536u
                ? std::span<const u8>(lut_raw_bytes_[layer])
                : std::span<const u8>(lut_identity_);
        fit_lut_rows_rgba(raw, cached_palette_, lut_blend_rgba_.data() + layer * 256u * 4u);
    }
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
    gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 4, GL_RGBA, GL_FLOAT, lut_blend_rgba_.data());
    lut_blend_dirty_ = false;
}

void GlIndexedPipeline::promote_indexed_to_hd_scene() {
    if (!gl_ || !hd_scene_fbo_ || !hd_promote_prog_) return;
    const bool was_scissor = scissor_enabled_;
    if (was_scissor) gl_->Disable(GL_SCISSOR_TEST);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_fbo_);
    const GLenum only_rgba[1] = {GL_COLOR_ATTACHMENT0};
    gl_->DrawBuffers(1, only_rgba);
    gl_->Viewport(0, 0, idx_w_, idx_h_);
    gl_->Disable(GL_BLEND);

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };
    gl_->UseProgram(hd_promote_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
    gl_->Uniform1i(hd_promote_u_idx_, 0);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
    gl_->Uniform1i(hd_promote_u_palette_, 1);
    gl_->BindVertexArray(resolve_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, resolve_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++counters_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
    const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    gl_->DrawBuffers(2, both);
    if (was_scissor) gl_->Enable(GL_SCISSOR_TEST);
}

void GlIndexedPipeline::set_hd_pages(std::span<const HdPageBinding> pages,
                                     std::array<f32, 3> env_scale, std::array<f32, 3> env_bias) {
    env_scale_ = env_scale;
    env_bias_ = env_bias;
    bool any_hd = false;
    for (const auto& p : pages) {
        if (p.tex != 0) {
            any_hd = true;
            break;
        }
    }
    if (!any_hd) {
        hd_pages_.clear();
        return;
    }
    if (!ensure_hd_resources()) {
        hd_pages_.clear();
        return;
    }
    hd_pages_.assign(pages.begin(), pages.end());
    sync_lut_blend_texture();
    if (!hd_scene_active_) {
        if (idx_touched_this_frame_) {
            promote_indexed_to_hd_scene();
        } else {
            gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_fbo_);
            const GLenum only_rgba[1] = {GL_COLOR_ATTACHMENT0};
            gl_->DrawBuffers(1, only_rgba);
            const GLfloat zero_rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            gl_->ClearBufferfv(GL_COLOR, 0, zero_rgba);
        }
        hd_scene_active_ = true;
    }
    bind_active_scene_fbo();
}

void GlIndexedPipeline::clear_hd_pages() noexcept {
    hd_pages_.clear();
    env_scale_ = {1.0f, 1.0f, 1.0f};
    env_bias_ = {0.0f, 0.0f, 0.0f};
}

void GlIndexedPipeline::set_glide_state(const GlideRenderOptions& opts) {
    glide_state_ = opts;
    if (!opts.effects_enabled && !opts.bilinear_filter) return;
    if (!ensure_hd_resources()) {
        glide_state_ = {};
        return;
    }
    sync_lut_blend_texture();
    if (!hd_scene_active_) {
        if (idx_touched_this_frame_) {
            promote_indexed_to_hd_scene();
        } else {
            gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_scene_fbo_);
            const GLenum only_rgba[1] = {GL_COLOR_ATTACHMENT0};
            gl_->DrawBuffers(1, only_rgba);
            const GLfloat zero_rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            gl_->ClearBufferfv(GL_COLOR, 0, zero_rgba);
        }
        hd_scene_active_ = true;
    }
    bind_active_scene_fbo();
}

i32 GlIndexedPipeline::sheet_base_byte(i32 sheet_idx) const noexcept {
    if (sheet_idx < 0 || static_cast<std::size_t>(sheet_idx) >= sheet_base_bytes_.size()) {
        return 0;
    }
    return sheet_base_bytes_[static_cast<std::size_t>(sheet_idx)];
}

bool GlIndexedPipeline::has_sheet(i32 sheet_idx) const noexcept {
    if (sheet_idx < 0 || static_cast<std::size_t>(sheet_idx) >= sheet_cache_.size()) {
        return false;
    }
    return sheet_cache_[static_cast<std::size_t>(sheet_idx)].layer_count > 0;
}

GLuint GlIndexedPipeline::dst_read_tex() const noexcept {
    return (gl_ && gl_->has_texture_barrier) ? idx_tex_ : snap_tex_;
}

GLuint GlIndexedPipeline::dst_rgba_read_tex() const noexcept {
    return (gl_ && gl_->has_texture_barrier) ? hd_scene_tex_ : hd_snap_tex_;
}

void GlIndexedPipeline::sync_dst_for_blend(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1) {
    if (!gl_) return;
    if (gl_->has_texture_barrier) {
        gl_->TextureBarrier();
        ++counters_.texture_barriers;
    } else {
        snapshot_rect(gl_x0, gl_y0, gl_x1, gl_y1);
    }
}

void GlIndexedPipeline::snapshot_rect(i32 gl_x0, i32 gl_y0, i32 gl_x1, i32 gl_y1) {
    const i32 x0 = std::clamp(gl_x0, 0, idx_w_);
    const i32 y0 = std::clamp(gl_y0, 0, idx_h_);
    const i32 x1 = std::clamp(gl_x1, 0, idx_w_);
    const i32 y1 = std::clamp(gl_y1, 0, idx_h_);
    if (x0 >= x1 || y0 >= y1) return;

    if (scissor_enabled_) gl_->Disable(GL_SCISSOR_TEST);
    if (hd_scene_active_) {
        gl_->BindFramebuffer(GL_READ_FRAMEBUFFER, hd_scene_fbo_);
        gl_->BindFramebuffer(GL_DRAW_FRAMEBUFFER, hd_snap_fbo_);
        gl_->ReadBuffer(GL_COLOR_ATTACHMENT0);
        const GLenum a0[1] = {GL_COLOR_ATTACHMENT0};
        gl_->DrawBuffers(1, a0);
        gl_->BlitFramebuffer(x0, y0, x1, y1, x0, y0, x1, y1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        gl_->ReadBuffer(GL_COLOR_ATTACHMENT1);
        const GLenum a1[1] = {GL_COLOR_ATTACHMENT1};
        gl_->DrawBuffers(1, a1);
        gl_->BlitFramebuffer(x0, y0, x1, y1, x0, y0, x1, y1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        gl_->DrawBuffers(2, both);
        gl_->ReadBuffer(GL_COLOR_ATTACHMENT0);
        ++counters_.snapshot_blits;
        counters_.snapshot_mpix += static_cast<f64>(x1 - x0) * static_cast<f64>(y1 - y0) * 1e-6;
        bind_active_scene_fbo();
    } else {
        gl_->BindFramebuffer(GL_READ_FRAMEBUFFER, idx_fbo_);
        gl_->BindFramebuffer(GL_DRAW_FRAMEBUFFER, snap_fbo_);
        gl_->BlitFramebuffer(x0, y0, x1, y1, x0, y0, x1, y1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        ++counters_.snapshot_blits;
        counters_.snapshot_mpix += static_cast<f64>(x1 - x0) * static_cast<f64>(y1 - y0) * 1e-6;
        gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    }
    if (scissor_enabled_) gl_->Enable(GL_SCISSOR_TEST);
}

void GlIndexedPipeline::draw_scene_batch(std::span<const IndexedVertex> verts, bool bind_snapshot) {
    draw_scene_batch_internal(verts, bind_snapshot, {}, -1);
}

void GlIndexedPipeline::draw_scene_batch_internal(std::span<const IndexedVertex> verts,
                                                  bool bind_snapshot, const HdPageBinding& hd,
                                                  i32 hd_layer) {
    if (!gl_ || verts.empty()) return;
    idx_touched_this_frame_ = true;
    gl_->Disable(GL_BLEND);

    if (hd_scene_active_) {
        sync_lut_blend_texture();
        bind_active_scene_fbo();
        gl_->UseProgram(hd_scene_prog_);

        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
        gl_->Uniform1i(hd_scene_u_sheets_, 0);

        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(hd_scene_u_luts_, 1);

        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, bind_snapshot ? dst_read_tex() : snap_tex_);
        gl_->Uniform1i(hd_scene_u_dst_idx_, 2);

        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
        gl_->Uniform1i(hd_scene_u_palette_, 3);

        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, bind_snapshot ? dst_rgba_read_tex() : hd_snap_tex_);
        gl_->Uniform1i(hd_scene_u_dst_rgba_, 4);

        gl_->ActiveTexture(GL_TEXTURE5);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->Uniform1i(hd_scene_u_lut_blend_, 5);

        gl_->ActiveTexture(GL_TEXTURE6);
        gl_->BindTexture(GL_TEXTURE_2D, hd.tex ? hd.tex : palette_tex_);
        gl_->Uniform1i(hd_scene_u_hd_page_, 6);

        gl_->Uniform1i(hd_scene_u_total_layers_, total_layers_);
        gl_->Uniform1i(hd_scene_u_has_hd_page_, hd.tex ? 1 : 0);
        gl_->Uniform1i(hd_scene_u_hd_layer_, hd_layer);
        gl_->Uniform1i(hd_scene_u_hd_has_alpha_, hd.has_alpha ? 1 : 0);
        gl_->Uniform3f(hd_scene_u_env_scale_, env_scale_[0], env_scale_[1], env_scale_[2]);
        gl_->Uniform3f(hd_scene_u_env_bias_, env_bias_[0], env_bias_[1], env_bias_[2]);
        gl_->Uniform1i(hd_scene_u_glide_bilinear_, glide_state_.bilinear_filter ? 1 : 0);
    } else {
        gl_->UseProgram(scene_prog_);

        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, sheets_tex_);
        gl_->Uniform1i(scene_u_sheets_, 0);

        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(scene_u_luts_, 1);

        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, bind_snapshot ? dst_read_tex() : snap_tex_);
        gl_->Uniform1i(scene_u_dst_idx_, 2);

        gl_->Uniform1i(scene_u_total_layers_, total_layers_);
    }

    gl_->BindVertexArray(scene_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, scene_vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(verts.size() * sizeof(IndexedVertex)), verts.data(),
                    GL_STREAM_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
    ++counters_.draw_calls;
    if (bind_snapshot) {
        ++counters_.blend_batches;
        counters_.blend_tris += static_cast<u32>(verts.size() / 3);
    } else {
        counters_.opaque_tris += static_cast<u32>(verts.size() / 3);
    }
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlIndexedPipeline::flush_opaque() {
    if (opaque_verts_.empty()) return;
    draw_scene_batch_internal(opaque_verts_, false, opaque_hd_, opaque_hd_layer_);
    opaque_verts_.clear();
    opaque_hd_ = {};
    opaque_hd_layer_ = -1;
}

void GlIndexedPipeline::flush_blend() {
    if (blend_verts_.empty()) return;
    flush_opaque();
    sync_dst_for_blend(dirty_x0_, dirty_y0_, dirty_x1_, dirty_y1_);
    draw_scene_batch_internal(blend_verts_, true, blend_hd_, blend_hd_layer_);
    blend_verts_.clear();
    blend_rects_.clear();
    blend_hd_ = {};
    blend_hd_layer_ = -1;
    dirty_x0_ = batch_vp_gl_x1_;
    dirty_y0_ = batch_vp_gl_y1_;
    dirty_x1_ = batch_vp_gl_x0_;
    dirty_y1_ = batch_vp_gl_y0_;
}

void GlIndexedPipeline::begin_painter_batch(const PixelRect& vp, std::size_t reserve_tris) {
    opaque_verts_.clear();
    blend_verts_.clear();
    blend_rects_.clear();
    opaque_hd_ = blend_hd_ = {};
    opaque_hd_layer_ = blend_hd_layer_ = -1;
    if (reserve_tris > 0) {
        opaque_verts_.reserve(reserve_tris * 3);
    }
    batch_vp_gl_x0_ = vp.x;
    batch_vp_gl_y0_ = idx_h_ - (vp.y + vp.h);
    batch_vp_gl_x1_ = vp.x + vp.w;
    batch_vp_gl_y1_ = idx_h_ - vp.y;
    batch_f_vp_w_ = static_cast<f32>(std::max(1, vp.w));
    batch_f_vp_h_ = static_cast<f32>(std::max(1, vp.h));
    dirty_x0_ = batch_vp_gl_x1_;
    dirty_y0_ = batch_vp_gl_y1_;
    dirty_x1_ = batch_vp_gl_x0_;
    dirty_y1_ = batch_vp_gl_y0_;
}

void GlIndexedPipeline::submit_painter_tri(const IndexedVertex& v0, const IndexedVertex& v1,
                                           const IndexedVertex& v2, u32 group_id) {
    constexpr f32 kMinClipW = 0.01f;
    const bool is_blended = (v0.mode >= 4);

    i32 gx0, gy0, gx1, gy1;
    const bool all_front = (v0.w > kMinClipW) && (v1.w > kMinClipW) && (v2.w > kMinClipW);
    if (all_front) {
        const f32 nx0 = v0.x / v0.w, ny0 = v0.y / v0.w;
        const f32 nx1 = v1.x / v1.w, ny1 = v1.y / v1.w;
        const f32 nx2 = v2.x / v2.w, ny2 = v2.y / v2.w;
        const f32 min_nx = std::min({nx0, nx1, nx2});
        const f32 max_nx = std::max({nx0, nx1, nx2});
        const f32 min_ny = std::min({ny0, ny1, ny2});
        const f32 max_ny = std::max({ny0, ny1, ny2});
        if (max_nx < -1.0f || min_nx > 1.0f || max_ny < -1.0f || min_ny > 1.0f) return;

        gx0 = batch_vp_gl_x0_ + static_cast<i32>(std::floor((min_nx * 0.5f + 0.5f) * batch_f_vp_w_)) - 1;
        gx1 = batch_vp_gl_x0_ + static_cast<i32>(std::ceil((max_nx * 0.5f + 0.5f) * batch_f_vp_w_)) + 1;
        gy0 = batch_vp_gl_y0_ + static_cast<i32>(std::floor((min_ny * 0.5f + 0.5f) * batch_f_vp_h_)) - 1;
        gy1 = batch_vp_gl_y0_ + static_cast<i32>(std::ceil((max_ny * 0.5f + 0.5f) * batch_f_vp_h_)) + 1;
        gx0 = std::clamp(gx0, batch_vp_gl_x0_, batch_vp_gl_x1_);
        gx1 = std::clamp(gx1, batch_vp_gl_x0_, batch_vp_gl_x1_);
        gy0 = std::clamp(gy0, batch_vp_gl_y0_, batch_vp_gl_y1_);
        gy1 = std::clamp(gy1, batch_vp_gl_y0_, batch_vp_gl_y1_);
        if (gx0 >= gx1 || gy0 >= gy1) return;
    } else {
        gx0 = batch_vp_gl_x0_;
        gy0 = batch_vp_gl_y0_;
        gx1 = batch_vp_gl_x1_;
        gy1 = batch_vp_gl_y1_;
    }

    if (!blend_verts_.empty()) {
        if (gx0 < dirty_x1_ && gx1 > dirty_x0_ && gy0 < dirty_y1_ && gy1 > dirty_y0_) {
            bool overlaps = false;
            for (const auto& r : blend_rects_) {
                if (group_id != 0 && group_id == r.group_id) continue;
                if (gx0 < r.x1 && gx1 > r.x0 && gy0 < r.y1 && gy1 > r.y0) {
                    overlaps = true;
                    break;
                }
            }
            if (overlaps) flush_blend();
        }
    }

    HdPageBinding tri_hd{};
    i32 tri_layer = -1;
    if (hd_scene_active_ && !hd_pages_.empty() &&
        ((v0.mode >= 2 && v0.mode <= 4) || (v0.mode >= 6 && v0.mode <= 8))) {
        tri_layer = std::clamp(v0.byte_offset >> 16, 0, std::max(0, total_layers_ - 1));
        if (static_cast<std::size_t>(tri_layer) < hd_pages_.size()) {
            tri_hd = hd_pages_[static_cast<std::size_t>(tri_layer)];
        }
    }

    if (is_blended) {
        if (!blend_verts_.empty() &&
            (blend_hd_.tex != tri_hd.tex || (tri_hd.tex != 0 && blend_hd_layer_ != tri_layer))) {
            flush_blend();
        }
        if (blend_verts_.empty()) {
            blend_hd_ = tri_hd;
            blend_hd_layer_ = tri_layer;
        }
        blend_verts_.push_back(v0);
        blend_verts_.push_back(v1);
        blend_verts_.push_back(v2);
        blend_rects_.push_back({gx0, gy0, gx1, gy1, group_id});
        dirty_x0_ = std::min(dirty_x0_, gx0);
        dirty_y0_ = std::min(dirty_y0_, gy0);
        dirty_x1_ = std::max(dirty_x1_, gx1);
        dirty_y1_ = std::max(dirty_y1_, gy1);
        return;
    }

    if (!opaque_verts_.empty() &&
        (opaque_hd_.tex != tri_hd.tex || (tri_hd.tex != 0 && opaque_hd_layer_ != tri_layer))) {
        flush_opaque();
    }
    if (opaque_verts_.empty()) {
        opaque_hd_ = tri_hd;
        opaque_hd_layer_ = tri_layer;
    }
    opaque_verts_.push_back(v0);
    opaque_verts_.push_back(v1);
    opaque_verts_.push_back(v2);
}

void GlIndexedPipeline::end_painter_batch() {
    flush_blend();
    flush_opaque();
}

void GlIndexedPipeline::run_seam_seal_pass(std::span<const PixelRect> viewports) {
    if (!gl_ || viewports.empty()) return;

    if (hd_scene_active_) {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, hd_snap_fbo_);
        const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        gl_->DrawBuffers(2, both);
    } else {
        gl_->BindFramebuffer(GL_FRAMEBUFFER, snap_fbo_);
    }
    gl_->Disable(GL_BLEND);

    const bool full_cover = (viewports.size() == 1) && (viewports[0].x == 0) &&
                            (viewports[0].y == 0) && (viewports[0].w == idx_w_) &&
                            (viewports[0].h == idx_h_);
    if (!full_cover) {
        gl_->Disable(GL_SCISSOR_TEST);
        scissor_enabled_ = false;
        gl_->Viewport(0, 0, idx_w_, idx_h_);
        const GLuint zero_px[4] = {0u, 0u, 0u, 0u};
        if (hd_scene_active_) {
            const GLfloat zero_rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};
            gl_->ClearBufferfv(GL_COLOR, 0, zero_rgba);
            gl_->ClearBufferuiv(GL_COLOR, 1, zero_px);
        } else {
            gl_->ClearBufferuiv(GL_COLOR, 0, zero_px);
        }
    }

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };

    if (hd_scene_active_) {
        gl_->UseProgram(hd_seam_prog_);
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
        gl_->Uniform1i(hd_seam_u_src_idx_, 0);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D, hd_scene_tex_);
        gl_->Uniform1i(hd_seam_u_src_rgba_, 1);
    } else {
        gl_->UseProgram(seam_prog_);
        gl_->ActiveTexture(GL_TEXTURE0);
        gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
        gl_->Uniform1i(seam_u_src_idx_, 0);
    }
    gl_->BindVertexArray(seam_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, seam_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);

    for (const PixelRect& vp : viewports) {
        if (vp.w <= 0 || vp.h <= 0) continue;
        set_viewport_top_down(vp, true);
        const i32 gl_x0 = vp.x;
        const i32 gl_y0 = idx_h_ - (vp.y + vp.h);
        const i32 gl_x1 = vp.x + vp.w;
        const i32 gl_y1 = idx_h_ - vp.y;
        const i32 radius = std::clamp<i32>(static_cast<i32>(std::lround(vp.h / 240.0)), 2, 8);
        if (hd_scene_active_) {
            gl_->Uniform4i(hd_seam_u_vp_bounds_, gl_x0, gl_y0, gl_x1 - 1, gl_y1 - 1);
            gl_->Uniform1i(hd_seam_u_radius_, radius);
        } else {
            gl_->Uniform4i(seam_u_vp_bounds_, gl_x0, gl_y0, gl_x1 - 1, gl_y1 - 1);
            gl_->Uniform1i(seam_u_radius_, radius);
        }
        gl_->DrawArrays(GL_TRIANGLES, 0, 6);
        ++counters_.draw_calls;
    }

    gl_->BindVertexArray(0);
    std::swap(idx_fbo_, snap_fbo_);
    std::swap(idx_tex_, snap_tex_);
    if (hd_scene_active_) {
        std::swap(hd_scene_fbo_, hd_snap_fbo_);
        std::swap(hd_scene_tex_, hd_snap_tex_);
    }
    bind_active_scene_fbo();
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlIndexedPipeline::init_overlay_slot(IndexedOverlaySlot& slot) {
    if (!gl_) return;
    gl_->GenTextures(1, &slot.tex);
    gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    slot.w = 0;
    slot.h = 0;
}

void GlIndexedPipeline::delete_overlay_slot(IndexedOverlaySlot& slot) {
    if (gl_ && slot.tex) gl_->DeleteTextures(1, &slot.tex);
    slot.tex = 0;
    slot.w = 0;
    slot.h = 0;
}

void GlIndexedPipeline::upload_overlay_slot(IndexedOverlaySlot& slot, std::span<const u8> pixels,
                                            i32 tex_w, i32 tex_h) {
    if (!gl_ || tex_w <= 0 || tex_h <= 0 ||
        pixels.size() < static_cast<std::size_t>(tex_w) * tex_h) {
        return;
    }
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    gl_->ActiveTexture(GL_TEXTURE4);
    gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
    if (tex_w != slot.w || tex_h != slot.h) {
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_R8UI, tex_w, tex_h, 0, GL_RED_INTEGER,
                        GL_UNSIGNED_BYTE, pixels.data());
        slot.w = tex_w;
        slot.h = tex_h;
    } else {
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tex_w, tex_h, GL_RED_INTEGER, GL_UNSIGNED_BYTE,
                           pixels.data());
    }
    gl_->ActiveTexture(GL_TEXTURE0);
    ++counters_.overlay_uploads;
}

void GlIndexedPipeline::draw_overlay_slot(const PixelRect& dst, const IndexedOverlaySlot& slot,
                                          i32 lut_row) {
    if (!gl_ || !slot.tex || slot.w <= 0 || slot.h <= 0 || dst.w <= 0 || dst.h <= 0) return;
    const i32 gl_x0 = dst.x;
    const i32 gl_y0 = idx_h_ - (dst.y + dst.h);
    const i32 gl_x1 = dst.x + dst.w;
    const i32 gl_y1 = idx_h_ - dst.y;
    sync_dst_for_blend(gl_x0, gl_y0, gl_x1, gl_y1);

    set_viewport_top_down(dst, false);

    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 1.0f,
    };

    gl_->Disable(GL_BLEND);
    idx_touched_this_frame_ = true;
    if (hd_scene_active_) {
        sync_lut_blend_texture();
        bind_active_scene_fbo();
        gl_->UseProgram(hd_overlay_prog_);
        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
        gl_->Uniform1i(hd_overlay_u_tex_, 4);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(hd_overlay_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(hd_overlay_u_dst_idx_, 2);
        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, dst_rgba_read_tex());
        gl_->Uniform1i(hd_overlay_u_dst_rgba_, 3);
        gl_->ActiveTexture(GL_TEXTURE5);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->Uniform1i(hd_overlay_u_lut_blend_, 5);
        gl_->Uniform1i(hd_overlay_u_lut_row_, lut_row);
    } else {
        gl_->UseProgram(overlay_prog_);
        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
        gl_->Uniform1i(overlay_u_tex_, 4);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(overlay_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(overlay_u_dst_idx_, 2);
        gl_->Uniform1i(overlay_u_lut_row_, lut_row);
    }

    gl_->BindVertexArray(overlay_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++counters_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlIndexedPipeline::draw_overlay_quad_transformed(const PixelRect& clip_rect,
                                                      const IndexedOverlaySlot& slot,
                                                      const std::array<f32, 8>& screen_xy,
                                                      i32 lut_row) {
    if (!gl_ || !slot.tex || slot.w <= 0 || slot.h <= 0 || idx_w_ <= 0 || idx_h_ <= 0 ||
        clip_rect.w <= 0 || clip_rect.h <= 0) {
        return;
    }

    f32 min_x = screen_xy[0], max_x = screen_xy[0];
    f32 min_y = screen_xy[1], max_y = screen_xy[1];
    for (int i = 1; i < 4; ++i) {
        min_x = std::min(min_x, screen_xy[static_cast<std::size_t>(i * 2)]);
        max_x = std::max(max_x, screen_xy[static_cast<std::size_t>(i * 2)]);
        min_y = std::min(min_y, screen_xy[static_cast<std::size_t>(i * 2 + 1)]);
        max_y = std::max(max_y, screen_xy[static_cast<std::size_t>(i * 2 + 1)]);
    }

    const i32 cx0 = std::max<i32>(0, clip_rect.x);
    const i32 cy0 = std::max<i32>(0, clip_rect.y);
    const i32 cx1 = std::min<i32>(idx_w_, clip_rect.x + clip_rect.w);
    const i32 cy1 = std::min<i32>(idx_h_, clip_rect.y + clip_rect.h);
    if (cx1 <= cx0 || cy1 <= cy0) return;
    const i32 bx0 = std::clamp<i32>(static_cast<i32>(std::floor(min_x)), cx0, cx1);
    const i32 by0 = std::clamp<i32>(static_cast<i32>(std::floor(min_y)), cy0, cy1);
    const i32 bx1 = std::clamp<i32>(static_cast<i32>(std::ceil(max_x)), bx0, cx1);
    const i32 by1 = std::clamp<i32>(static_cast<i32>(std::ceil(max_y)), by0, cy1);
    if (bx1 <= bx0 || by1 <= by0) return;

    sync_dst_for_blend(bx0, idx_h_ - by1, bx1, idx_h_ - by0);

    bind_active_scene_fbo();
    bind_overlay_quad(clip_rect, screen_xy);
    gl_->Disable(GL_BLEND);
    idx_touched_this_frame_ = true;
    if (hd_scene_active_) {
        sync_lut_blend_texture();
        gl_->UseProgram(hd_overlay_prog_);
        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
        gl_->Uniform1i(hd_overlay_u_tex_, 4);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(hd_overlay_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(hd_overlay_u_dst_idx_, 2);
        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, dst_rgba_read_tex());
        gl_->Uniform1i(hd_overlay_u_dst_rgba_, 3);
        gl_->ActiveTexture(GL_TEXTURE5);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->Uniform1i(hd_overlay_u_lut_blend_, 5);
        gl_->Uniform1i(hd_overlay_u_lut_row_, lut_row);
    } else {
        gl_->UseProgram(overlay_prog_);
        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, slot.tex);
        gl_->Uniform1i(overlay_u_tex_, 4);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(overlay_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(overlay_u_dst_idx_, 2);
        gl_->Uniform1i(overlay_u_lut_row_, lut_row);
    }

    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++counters_.draw_calls;
    disable_scissor();
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

void GlIndexedPipeline::bind_overlay_quad(const PixelRect& clip, const std::array<f32, 8>& screen_xy) {
    gl_->Viewport(0, 0, idx_w_, idx_h_);
    gl_->Enable(GL_SCISSOR_TEST);
    scissor_enabled_ = true;
    gl_->Scissor(clip.x, idx_h_ - clip.y - clip.h, clip.w, clip.h);

    auto to_ndc_x = [&](f32 x) { return (x / static_cast<f32>(idx_w_)) * 2.0f - 1.0f; };
    auto to_ndc_y = [&](f32 y) { return 1.0f - (y / static_cast<f32>(idx_h_)) * 2.0f; };
    const f32 nx0 = to_ndc_x(screen_xy[0]), ny0 = to_ndc_y(screen_xy[1]);
    const f32 nx1 = to_ndc_x(screen_xy[2]), ny1 = to_ndc_y(screen_xy[3]);
    const f32 nx2 = to_ndc_x(screen_xy[4]), ny2 = to_ndc_y(screen_xy[5]);
    const f32 nx3 = to_ndc_x(screen_xy[6]), ny3 = to_ndc_y(screen_xy[7]);

    const f32 quad[24] = {
        nx0, ny0, 0.0f, 0.0f,
        nx1, ny1, 1.0f, 0.0f,
        nx2, ny2, 1.0f, 1.0f,
        nx0, ny0, 0.0f, 0.0f,
        nx2, ny2, 1.0f, 1.0f,
        nx3, ny3, 0.0f, 1.0f,
    };

    gl_->BindVertexArray(overlay_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, overlay_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
}

void GlIndexedPipeline::draw_overlay_buffer(const PixelRect& dst, IndexedOverlaySlot& slot,
                                            std::span<const u8> pixels, i32 tex_w, i32 tex_h,
                                            i32 lut_row) {
    if (tex_w <= 0 || tex_h <= 0 || dst.w <= 0 || dst.h <= 0 ||
        pixels.size() < static_cast<std::size_t>(tex_w) * tex_h) {
        return;
    }
    upload_overlay_slot(slot, pixels, tex_w, tex_h);
    draw_overlay_slot(dst, slot, lut_row);
}

bool GlIndexedPipeline::prepare_rgba_layers() {
    if (rgba_fbo_) return true;
    if (!gl_ || !idx_fbo_ || rgba_failed_) return false;
    if (!rgba_prog_) {
        std::string error;
        rgba_prog_ = link_gl_program(*gl_, kQuadVert, kRgbaFrag, &error);
        if (rgba_prog_) rgba_mark_prog_ = link_gl_program(*gl_, kQuadVert, kRgbaMarkFrag, &error);
        if (!rgba_mark_prog_) {
            SDL_Log("Cannot draw menu artwork: %s", error.c_str());
            if (rgba_prog_) gl_->DeleteProgram(rgba_prog_);
            rgba_prog_ = 0;
            rgba_failed_ = true;
            return false;
        }
        gl_->UseProgram(rgba_prog_);
        gl_->Uniform1i(gl_->GetUniformLocation(rgba_prog_, "uSprite"), 0);
        gl_->Uniform1i(gl_->GetUniformLocation(rgba_prog_, "uIdxTex"), 1);
        gl_->UseProgram(0);
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->GenTextures(1, &rgba_tex_);
    gl_->BindTexture(GL_TEXTURE_2D, rgba_tex_);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, idx_w_, idx_h_, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->GenFramebuffers(1, &rgba_fbo_);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, rgba_fbo_);
    gl_->FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rgba_tex_, 0);
    const GLenum status = gl_->CheckFramebufferStatus(GL_FRAMEBUFFER);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        SDL_Log("Cannot allocate %dx%d menu artwork target (GL status %u, error %u)",
                idx_w_, idx_h_, status, gl_->GetError());
        gl_->DeleteFramebuffers(1, &rgba_fbo_);
        gl_->DeleteTextures(1, &rgba_tex_);
        rgba_fbo_ = rgba_tex_ = 0;
        rgba_failed_ = true;
        return false;
    }
    return true;
}

void GlIndexedPipeline::defer_rgba_layer(GLuint texture, const PixelRect& dst) {
    const f32 x = static_cast<f32>(dst.x), y = static_cast<f32>(dst.y);
    const f32 right = x + dst.w, bottom = y + dst.h;
    defer_rgba_quad(texture, dst, {x, y, right, y, right, bottom, x, bottom});
}

void GlIndexedPipeline::defer_rgba_quad(GLuint texture, const PixelRect& clip,
                                        const std::array<f32, 8>& screen_xy) {
    if (!texture || clip.w <= 0 || clip.h <= 0 || !prepare_rgba_layers()) return;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, rgba_fbo_);
    bind_overlay_quad(clip, screen_xy);
    gl_->UseProgram(rgba_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, texture);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, idx_tex_);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_ONE, GL_SRC1_ALPHA);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->Disable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);

    // Rasterize the same triangles and scissor. Marking a bounding box here
    // would revive stale pixels at the corners of a rotated sprite.
    gl_->BindFramebuffer(GL_FRAMEBUFFER, idx_fbo_);
    gl_->UseProgram(rgba_mark_prog_);
    gl_->ColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_FALSE);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    gl_->BindVertexArray(0);
    disable_scissor();
    bind_active_scene_fbo();
    counters_.draw_calls += 2;
    rgba_active_ = true;
}

GLuint GlIndexedPipeline::draw_wave_overlay(const PixelRect& canvas, f32 progress, bool retain_light) {
    if (!gl_ || canvas.w <= 0 || canvas.h <= 0) return 0;
    const i32 gl_x0 = canvas.x;
    const i32 gl_y0 = idx_h_ - (canvas.y + canvas.h);
    const i32 gl_x1 = canvas.x + canvas.w;
    const i32 gl_y1 = idx_h_ - canvas.y;
    sync_dst_for_blend(gl_x0, gl_y0, gl_x1, gl_y1);

    set_viewport_top_down(canvas, false);
    static constexpr f32 kFullQuad[24] = {
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
    };
    gl_->Disable(GL_BLEND);
    idx_touched_this_frame_ = true;
    if (hd_scene_active_) {
        sync_lut_blend_texture();
        bind_active_scene_fbo();
        gl_->UseProgram(hd_wave_prog_);
        gl_->ActiveTexture(GL_TEXTURE5);
        gl_->BindTexture(GL_TEXTURE_2D, wave_tex_);
        gl_->Uniform1i(hd_wave_u_grad_, 5);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(hd_wave_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(hd_wave_u_dst_idx_, 2);
        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, dst_rgba_read_tex());
        gl_->Uniform1i(hd_wave_u_dst_rgba_, 3);
        gl_->ActiveTexture(GL_TEXTURE4);
        gl_->BindTexture(GL_TEXTURE_2D, lut_blend_tex_);
        gl_->Uniform1i(hd_wave_u_lut_blend_, 4);
        gl_->Uniform2f(hd_wave_u_canvas_, static_cast<f32>(canvas.w), static_cast<f32>(canvas.h));
        gl_->Uniform1f(hd_wave_u_progress_, progress);
        gl_->Uniform1i(hd_wave_u_retain_light_, retain_light || rgba_active_);
    } else {
        gl_->UseProgram(wave_prog_);
        gl_->ActiveTexture(GL_TEXTURE5);
        gl_->BindTexture(GL_TEXTURE_2D, wave_tex_);
        gl_->Uniform1i(wave_u_grad_, 5);
        gl_->ActiveTexture(GL_TEXTURE1);
        gl_->BindTexture(GL_TEXTURE_2D_ARRAY, luts_tex_);
        gl_->Uniform1i(wave_u_luts_, 1);
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, dst_read_tex());
        gl_->Uniform1i(wave_u_dst_idx_, 2);
        gl_->Uniform2f(wave_u_canvas_, static_cast<f32>(canvas.w), static_cast<f32>(canvas.h));
        gl_->Uniform1f(wave_u_progress_, progress);
        gl_->Uniform1i(wave_u_retain_light_, retain_light || rgba_active_);
    }

    gl_->BindVertexArray(wave_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, wave_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(kFullQuad), kFullQuad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++counters_.draw_calls;
    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
    return retain_light ? idx_tex_ : 0;
}

void GlIndexedPipeline::resolve(const ResolveParams& params) {
    if (!gl_ || params.dst_w <= 0 || params.dst_h <= 0 || idx_w_ <= 0 || idx_h_ <= 0) return;
    const bool overlay = params.overlay.tex != 0;
    if (overlay && (params.overlay.w <= 0 || params.overlay.h <= 0 ||
                    params.canvas.w <= 0 || params.canvas.h <= 0)) return;

    gl_->BindFramebuffer(GL_FRAMEBUFFER, params.target_fbo);
    gl_->Disable(GL_SCISSOR_TEST);
    scissor_enabled_ = false;
    gl_->Disable(GL_BLEND);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Viewport(0, 0, params.dst_w, params.dst_h);
    if (params.clear_target) {
        gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        gl_->Clear(GL_COLOR_BUFFER_BIT);
    }

    f32 x0 = -1.0f, x1 = 1.0f, y0 = -1.0f, y1 = 1.0f;
    f32 u0 = 0.0f, u1 = 1.0f, v0 = 0.0f, v1 = 1.0f;
    bool exact_int = false;

    if (overlay) {
        gl_->Viewport(params.canvas.x, params.dst_h - params.canvas.y - params.canvas.h,
                      params.canvas.w, params.canvas.h);
        std::swap(v0, v1);
    } else if (!params.cover_crop) {
        const f64 s = std::min(static_cast<f64>(params.dst_w) / std::max(1, idx_w_),
                               static_cast<f64>(params.dst_h) / std::max(1, idx_h_));
        const i32 dw = std::max(1, static_cast<i32>(std::lround(idx_w_ * s)));
        const i32 dh = std::max(1, static_cast<i32>(std::lround(idx_h_ * s)));
        const i32 ox = (params.dst_w - dw) / 2;
        const i32 oy = (params.dst_h - dh) / 2;
        x0 = (static_cast<f32>(ox) / params.dst_w) * 2.0f - 1.0f;
        x1 = (static_cast<f32>(ox + dw) / params.dst_w) * 2.0f - 1.0f;
        y0 = (static_cast<f32>(oy) / params.dst_h) * 2.0f - 1.0f;
        y1 = (static_cast<f32>(oy + dh) / params.dst_h) * 2.0f - 1.0f;
        exact_int = (dw >= idx_w_) && (dw % idx_w_ == 0) && (dh % idx_h_ == 0);
    } else {
        const f64 s = std::max(static_cast<f64>(params.dst_w) / std::max(1, idx_w_),
                               static_cast<f64>(params.dst_h) / std::max(1, idx_h_));
        const f64 vis_u = std::clamp(static_cast<f64>(params.dst_w) / (idx_w_ * s), 0.0, 1.0);
        const f64 vis_v = std::clamp(static_cast<f64>(params.dst_h) / (idx_h_ * s), 0.0, 1.0);
        u0 = static_cast<f32>(0.5 - vis_u * 0.5);
        u1 = static_cast<f32>(0.5 + vis_u * 0.5);
        v0 = static_cast<f32>(0.5 - vis_v * 0.5);
        v1 = static_cast<f32>(0.5 + vis_v * 0.5);
        exact_int = (params.dst_w == idx_w_) && (params.dst_h == idx_h_);
    }

    const f32 quad[24] = {
        x0, y0, u0, v0,
        x1, y0, u1, v0,
        x1, y1, u1, v1,
        x0, y0, u0, v0,
        x1, y1, u1, v1,
        x0, y1, u0, v1,
    };

    const i32 c_gl_x0 = params.canvas.x;
    const i32 c_gl_y0 = idx_h_ - (params.canvas.y + params.canvas.h);
    const i32 c_gl_x1 = params.canvas.x + params.canvas.w;
    const i32 c_gl_y1 = idx_h_ - params.canvas.y;

    gl_->UseProgram(resolve_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, overlay ? params.overlay.tex : idx_tex_);
    gl_->Uniform1i(resolve_u_overlay_, overlay ? 1 : 0);
    gl_->Uniform1i(resolve_u_idx_tex_, 0);
    gl_->ActiveTexture(GL_TEXTURE1);
    gl_->BindTexture(GL_TEXTURE_2D, palette_tex_);
    gl_->Uniform1i(resolve_u_palette_, 1);
    gl_->Uniform2i(resolve_u_src_size_, idx_w_, idx_h_);
    gl_->Uniform4i(resolve_u_canvas_gl_, c_gl_x0, c_gl_y0, c_gl_x1, c_gl_y1);
    gl_->Uniform2i(resolve_u_divider_x_, params.divider_x0, params.divider_x1);
    gl_->Uniform1i(resolve_u_filter_linear_, exact_int ? 0 : 1);
    const bool use_rgba = !overlay && rgba_active_;
    gl_->Uniform1i(resolve_u_has_rgba_, use_rgba);
    if (use_rgba) {
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, rgba_tex_);
        gl_->Uniform1i(resolve_u_rgba_, 2);
    } else {
        gl_->Uniform1i(resolve_u_rgba_, 1); // Same sampler type as the palette.
    }
    const bool use_hd_scene = !overlay && hd_scene_active_ && hd_scene_tex_ != 0;
    gl_->Uniform1i(resolve_u_use_hd_scene_, use_hd_scene ? 1 : 0);
    if (use_hd_scene) {
        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, hd_scene_tex_);
        gl_->Uniform1i(resolve_u_hd_scene_, 3);
    } else {
        gl_->Uniform1i(resolve_u_hd_scene_, 1);
    }

    gl_->BindVertexArray(resolve_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, resolve_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    ++counters_.draw_calls;

    // Enforce strict 4-pass GL state hygiene on exit
    if (use_hd_scene) {
        gl_->ActiveTexture(GL_TEXTURE3);
        gl_->BindTexture(GL_TEXTURE_2D, 0);
    }
    if (use_rgba) {
        gl_->ActiveTexture(GL_TEXTURE2);
        gl_->BindTexture(GL_TEXTURE_2D, 0);
    }
    if (overlay) gl_->Viewport(0, 0, params.dst_w, params.dst_h);
    gl_->BindVertexArray(0);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

} // namespace rd::ui
