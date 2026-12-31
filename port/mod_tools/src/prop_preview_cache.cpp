#include <rd/mod_tools/prop_preview_cache.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <unordered_map>

namespace rd::mod_tools {
namespace {

constexpr f64 kDegToRad = 3.14159265358979323846 / 180.0;

std::uint64_t fnv1a_step(std::uint64_t h, std::uint64_t v) noexcept {
    h ^= v;
    h *= 1099511628211ull;
    return h;
}

std::uint64_t hash_prop_signature(i32 archetype_id, const formats::MshSubmesh& sub) noexcept {
    std::uint64_t h = 14695981039346656037ull;
    h = fnv1a_step(h, static_cast<std::uint64_t>(archetype_id));
    h = fnv1a_step(h, sub.vertices.size());
    h = fnv1a_step(h, sub.polygons.size());
    for (const auto& v : sub.vertices) {
        h = fnv1a_step(h, static_cast<std::uint32_t>(v.x));
        h = fnv1a_step(h, static_cast<std::uint32_t>(v.y));
        h = fnv1a_step(h, static_cast<std::uint32_t>(v.z));
    }
    for (const auto& p : sub.polygons) {
        h = fnv1a_step(h, p.header);
        h = fnv1a_step(h, p.vi0);
        h = fnv1a_step(h, p.vi1);
        h = fnv1a_step(h, p.vi2);
        h = fnv1a_step(h, p.page_offset);
    }
    return h;
}

void put_pixel(std::vector<u8>& rgba, int size, int x, int y, u8 r, u8 g, u8 b, u8 a = 255) {
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    const std::size_t idx = (static_cast<std::size_t>(y) * size + static_cast<std::size_t>(x)) * 4u;
    rgba[idx + 0u] = r;
    rgba[idx + 1u] = g;
    rgba[idx + 2u] = b;
    rgba[idx + 3u] = a;
}

void draw_line_2d(std::vector<u8>& rgba, int size, int x0, int y0, int x1, int y1, u8 r, u8 g,
                  u8 b) {
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put_pixel(rgba, size, x0, y0, r, g, b);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void draw_circle_2d(std::vector<u8>& rgba, int size, int cx, int cy, int rad, u8 r, u8 g, u8 b) {
    constexpr int kSegs = 24;
    for (int i = 0; i < kSegs; ++i) {
        const f64 a0 = (2.0 * 3.14159265358979323846 * i) / kSegs;
        const f64 a1 = (2.0 * 3.14159265358979323846 * (i + 1)) / kSegs;
        draw_line_2d(rgba, size, cx + static_cast<int>(std::lround(std::cos(a0) * rad)),
                     cy + static_cast<int>(std::lround(std::sin(a0) * rad)),
                     cx + static_cast<int>(std::lround(std::cos(a1) * rad)),
                     cy + static_cast<int>(std::lround(std::sin(a1) * rad)), r, g, b);
    }
}

std::array<u8, 3> category_tint(PropCategory cat) noexcept {
    switch (cat) {
    case PropCategory::obstacle: return {240, 180, 65};
    case PropCategory::scenery: return {150, 195, 235};
    case PropCategory::anim_surface: return {80, 230, 235};
    case PropCategory::hazard: return {240, 85, 75};
    case PropCategory::emitter: return {225, 130, 245};
    case PropCategory::sound: return {95, 215, 250};
    }
    return {180, 180, 190};
}

} // namespace

PropCategory archetype_category(i32 tag) noexcept {
    if (tag >= 150 && tag < 200) return PropCategory::obstacle;
    if (tag == 200) return PropCategory::scenery;
    if (tag == 250) return PropCategory::anim_surface;
    if (tag >= 300 && tag < 350) return PropCategory::hazard;
    if (tag >= 350 && tag < 360) return PropCategory::emitter;
    if (tag >= 400 && tag < 500) return PropCategory::sound;
    return PropCategory::scenery;
}

std::string archetype_label(i32 tag) {
    if (tag == 150 || tag == 154) return "Light Obstacle";
    if (tag == 152) return "Heavy Obstacle";
    if (tag == 153) return "Med Obstacle";
    if (tag >= 150 && tag < 200) return "Obstacle";
    if (tag == 200) return "Scenery";
    if (tag == 250) return "Anim UV";
    if (tag == 300) return "Hazard/Train";
    if (tag == 302) return "Tornado";
    if (tag == 303) return "Boulder";
    if (tag == 304) return "Ski Lift/Haz";
    if (tag == 305) return "Geyser";
    if (tag >= 300 && tag < 350) return "Hazard";
    if (tag == 354) return "Lens Flare";
    if (tag >= 350 && tag < 360) return "Emitter";
    if (tag >= 400 && tag < 500) return "Sound #" + std::to_string(tag - 400);
    return "Tag " + std::to_string(tag);
}

void render_submesh_thumbnail_rgba(const formats::MshSubmesh& sub,
                                   std::span<const u8> tex_sheet0,
                                   const hal::Palette256& pal,
                                   i32 archetype_id,
                                   int size,
                                   std::vector<u8>& out_rgba) {
    const int s = std::clamp(size, 32, 256);
    out_rgba.assign(static_cast<std::size_t>(s) * s * 4u, 255u);

    // Dark studio gradient background + subtle border
    for (int y = 0; y < s; ++y) {
        const f32 t = static_cast<f32>(y) / static_cast<f32>(s - 1);
        const u8 bg_r = static_cast<u8>(18 + t * 14);
        const u8 bg_g = static_cast<u8>(23 + t * 16);
        const u8 bg_b = static_cast<u8>(34 + t * 20);
        for (int x = 0; x < s; ++x) {
            const bool border = (x == 0 || y == 0 || x == s - 1 || y == s - 1);
            put_pixel(out_rgba, s, x, y, border ? 58 : bg_r, border ? 72 : bg_g,
                      border ? 96 : bg_b, 255);
        }
    }

    const PropCategory cat = archetype_category(archetype_id);
    const auto tint = category_tint(cat);

    // Compute world-up bounds (wx = v.x, wy = -v.y, wz = v.z)
    bool has_geom = !sub.vertices.empty() && !sub.polygons.empty() && archetype_id < 358;
    f64 min_x = 1e30, max_x = -1e30;
    f64 min_y = 1e30, max_y = -1e30;
    f64 min_z = 1e30, max_z = -1e30;
    for (const auto& v : sub.vertices) {
        const f64 wx = static_cast<f64>(v.x);
        const f64 wy = -static_cast<f64>(v.y);
        const f64 wz = static_cast<f64>(v.z);
        min_x = std::min(min_x, wx);
        max_x = std::max(max_x, wx);
        min_y = std::min(min_y, wy);
        max_y = std::max(max_y, wy);
        min_z = std::min(min_z, wz);
        max_z = std::max(max_z, wz);
    }
    const f64 span_x = has_geom ? (max_x - min_x) : 0.0;
    const f64 span_y = has_geom ? (max_y - min_y) : 0.0;
    const f64 span_z = has_geom ? (max_z - min_z) : 0.0;
    const f64 max_span = std::max({span_x, span_y, span_z});
    if (max_span < 1.0) has_geom = false;

    if (!has_geom) {
        // Procedural icon for invisible sound/particle markers
        const int cx = s / 2;
        const int cy = s / 2;
        if (cat == PropCategory::sound) {
            draw_circle_2d(out_rgba, s, cx, cy, s / 8, tint[0], tint[1], tint[2]);
            draw_circle_2d(out_rgba, s, cx, cy, s / 4, tint[0], tint[1], tint[2]);
            draw_circle_2d(out_rgba, s, cx, cy, (s * 3) / 8, tint[0], tint[1], tint[2]);
        } else {
            const int r = s / 3;
            draw_line_2d(out_rgba, s, cx - r, cy, cx + r, cy, tint[0], tint[1], tint[2]);
            draw_line_2d(out_rgba, s, cx, cy - r, cx, cy + r, tint[0], tint[1], tint[2]);
            draw_line_2d(out_rgba, s, cx - (r * 2) / 3, cy - (r * 2) / 3, cx + (r * 2) / 3,
                         cy + (r * 2) / 3, tint[0], tint[1], tint[2]);
            draw_line_2d(out_rgba, s, cx - (r * 2) / 3, cy + (r * 2) / 3, cx + (r * 2) / 3,
                         cy - (r * 2) / 3, tint[0], tint[1], tint[2]);
        }
        return;
    }

    // Isometric 3/4 view transform
    const f64 cx = 0.5 * (min_x + max_x);
    const f64 cy = 0.5 * (min_y + max_y);
    const f64 cz = 0.5 * (min_z + max_z);
    const f64 yaw = 35.0 * kDegToRad;
    const f64 pitch = 24.0 * kDegToRad;
    const f64 cyaw = std::cos(yaw), syaw = std::sin(yaw);
    const f64 cp = std::cos(pitch), sp = std::sin(pitch);

    struct ProjV {
        f64 x = 0, y = 0, z = 0;
        f64 wx = 0, wy = 0, wz = 0;
    };
    std::vector<ProjV> pverts(sub.vertices.size());
    f64 pmin_x = 1e30, pmax_x = -1e30, pmin_y = 1e30, pmax_y = -1e30;
    for (std::size_t i = 0; i < sub.vertices.size(); ++i) {
        const f64 vx = static_cast<f64>(sub.vertices[i].x) - cx;
        const f64 vy = -static_cast<f64>(sub.vertices[i].y) - cy;
        const f64 vz = static_cast<f64>(sub.vertices[i].z) - cz;
        const f64 rx = vx * cyaw + vz * syaw;
        const f64 rz = -vx * syaw + vz * cyaw;
        const f64 ry = vy * cp - rz * sp;
        const f64 fz = vy * sp + rz * cp;
        pverts[i] = {rx, ry, fz, vx, vy, vz};
        pmin_x = std::min(pmin_x, rx);
        pmax_x = std::max(pmax_x, rx);
        pmin_y = std::min(pmin_y, ry);
        pmax_y = std::max(pmax_y, ry);
    }

    const f64 pspan = std::max({pmax_x - pmin_x, pmax_y - pmin_y, 1.0});
    const f64 scale = (static_cast<f64>(s) * 0.78) / pspan;
    const f64 pcx = 0.5 * (pmin_x + pmax_x);
    const f64 pcy = 0.5 * (pmin_y + pmax_y);

    for (auto& pv : pverts) {
        pv.x = (pv.x - pcx) * scale + static_cast<f64>(s) * 0.5;
        pv.y = static_cast<f64>(s) * 0.5 - (pv.y - pcy) * scale;
    }

    std::vector<f32> zbuf(static_cast<std::size_t>(s) * s, -std::numeric_limits<f32>::max());
    const std::array<f64, 3> light_dir = {0.42, 0.76, 0.49};

    for (const auto& poly : sub.polygons) {
        if (poly.vi0 >= pverts.size() || poly.vi1 >= pverts.size() || poly.vi2 >= pverts.size()) {
            continue;
        }
        const auto& a = pverts[poly.vi0];
        const auto& b = pverts[poly.vi1];
        const auto& c = pverts[poly.vi2];

        const f64 area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::abs(area) < 0.25) continue;

        // Simple directional face shading
        const f64 e1x = b.wx - a.wx, e1y = b.wy - a.wy, e1z = b.wz - a.wz;
        const f64 e2x = c.wx - a.wx, e2y = c.wy - a.wy, e2z = c.wz - a.wz;
        f64 nx = e1y * e2z - e1z * e2y;
        f64 ny = e1z * e2x - e1x * e2z;
        f64 nz = e1x * e2y - e1y * e2x;
        const f64 nlen = std::sqrt(nx * nx + ny * ny + nz * nz);
        f64 shade = 0.85;
        if (nlen > 1e-6) {
            const f64 ndotl = std::abs((nx * light_dir[0] + ny * light_dir[1] + nz * light_dir[2]) / nlen);
            shade = 0.58 + 0.42 * ndotl;
        }

        const int x0 = std::clamp(static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))), 1, s - 2);
        const int x1 = std::clamp(static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))), 1, s - 2);
        const int y0 = std::clamp(static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))), 1, s - 2);
        const int y1 = std::clamp(static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))), 1, s - 2);

        const u8 op = poly.opcode();
        const bool cutout = (op == 0x12u || op == 0x16u);
        const bool has_tex = !tex_sheet0.empty() &&
                             static_cast<std::size_t>(poly.page_offset) + 65536u <= tex_sheet0.size();
        const f64 inv_area = 1.0 / area;
        const f64 u0 = static_cast<f64>(poly.tu0) / 256.0;
        const f64 v0 = static_cast<f64>(poly.tv0) / 256.0;
        const f64 u1 = static_cast<f64>(poly.tu1) / 256.0;
        const f64 v1 = static_cast<f64>(poly.tv1) / 256.0;
        const f64 u2 = static_cast<f64>(poly.tu2) / 256.0;
        const f64 v2 = static_cast<f64>(poly.tv2) / 256.0;

        for (int py = y0; py <= y1; ++py) {
            const f64 sy = static_cast<f64>(py) + 0.5;
            for (int px = x0; px <= x1; ++px) {
                const f64 sx = static_cast<f64>(px) + 0.5;
                const f64 w0 = ((b.x - sx) * (c.y - sy) - (b.y - sy) * (c.x - sx)) * inv_area;
                const f64 w1 = ((c.x - sx) * (a.y - sy) - (c.y - sy) * (a.x - sx)) * inv_area;
                const f64 w2 = 1.0 - w0 - w1;
                if (w0 < -1e-4 || w1 < -1e-4 || w2 < -1e-4) continue;

                const f32 z = static_cast<f32>(w0 * a.z + w1 * b.z + w2 * c.z);
                const std::size_t zi = static_cast<std::size_t>(py) * s + static_cast<std::size_t>(px);
                if (z <= zbuf[zi]) continue;

                u8 r = tint[0], g = tint[1], bl = tint[2];
                if (has_tex) {
                    const int tu = static_cast<int>(std::floor(w0 * u0 + w1 * u1 + w2 * u2)) & 255;
                    const int tv = static_cast<int>(std::floor(w0 * v0 + w1 * v1 + w2 * v2)) & 255;
                    const u8 cidx = tex_sheet0[static_cast<std::size_t>(poly.page_offset) +
                                               static_cast<std::size_t>(tv) * 256u +
                                               static_cast<std::size_t>(tu)];
                    if (cutout && cidx == 0u) continue;
                    r = pal[cidx].r;
                    g = pal[cidx].g;
                    bl = pal[cidx].b;
                }
                zbuf[zi] = z;
                put_pixel(out_rgba, s, px, py,
                          static_cast<u8>(std::clamp(r * shade, 0.0, 255.0)),
                          static_cast<u8>(std::clamp(g * shade, 0.0, 255.0)),
                          static_cast<u8>(std::clamp(bl * shade, 0.0, 255.0)), 255);
            }
        }
    }
}

PropPreviewCache::~PropPreviewCache() {
    shutdown();
}

void PropPreviewCache::init(const rd::ui::GlApi& gl) {
    shutdown();
    gl_ = &gl;
}

void PropPreviewCache::clear_textures() {
    if (gl_) {
        for (auto& it : items_) {
            if (it.texture) gl_->DeleteTextures(1, &it.texture);
            it.texture = 0;
        }
    }
    items_.clear();
}

void PropPreviewCache::shutdown() {
    clear_textures();
    gl_ = nullptr;
}

void PropPreviewCache::rebuild(const EditableTrackDocument& theme_doc, const EngineContext& ctx) {
    clear_textures();
    if (!gl_) return;

    std::span<const u8> sheet0;
    if (!ctx.lisa.textures.sheets.empty()) {
        sheet0 = ctx.lisa.textures.sheets[0].mip_level(0);
    } else if (!ctx.world.loading.pages[0].empty()) {
        sheet0 = ctx.world.loading.pages[0];
    }
    const auto& pal = ctx.primary_surface.palette;

    // Deduplicate identical (archetype_id, submesh) prop templates
    std::unordered_map<std::uint64_t, std::size_t> sig_to_item;
    for (std::size_t i = 0; i < theme_doc.placements.size(); ++i) {
        const auto& p = theme_doc.placements[i];
        if (p.archetype_id < 150) continue;
        if (p.submesh_index < 0 ||
            static_cast<std::size_t>(p.submesh_index) >= theme_doc.submeshes.size()) {
            continue;
        }
        const auto& sm = theme_doc.submeshes[static_cast<std::size_t>(p.submesh_index)];
        const std::uint64_t sig = hash_prop_signature(p.archetype_id, sm);
        if (auto it = sig_to_item.find(sig); it != sig_to_item.end()) {
            ++items_[it->second].instance_count;
            continue;
        }

        i32 min_x = 0, max_x = 0, min_y = 0, max_y = 0, min_z = 0, max_z = 0;
        if (!sm.vertices.empty()) {
            min_x = max_x = sm.vertices[0].x;
            min_y = max_y = sm.vertices[0].y;
            min_z = max_z = sm.vertices[0].z;
            for (const auto& v : sm.vertices) {
                min_x = std::min(min_x, v.x);
                max_x = std::max(max_x, v.x);
                min_y = std::min(min_y, v.y);
                max_y = std::max(max_y, v.y);
                min_z = std::min(min_z, v.z);
                max_z = std::max(max_z, v.z);
            }
        }

        PropPaletteItem item{};
        item.representative_plc_index = static_cast<i32>(i);
        item.submesh_index = p.submesh_index;
        item.archetype_id = p.archetype_id;
        item.category = archetype_category(p.archetype_id);
        item.short_label = archetype_label(p.archetype_id);
        item.instance_count = 1;
        item.max_local_y = max_y;
        item.dim_x = max_x - min_x;
        item.dim_y = max_y - min_y;
        item.dim_z = max_z - min_z;
        item.poly_count = sm.polygons.size();

        char detail[160];
        std::snprintf(detail, sizeof(detail), "%s (tag %d)\nSize: %dx%dx%du | %zu tris",
                      item.short_label.c_str(), item.archetype_id, item.dim_x, item.dim_y,
                      item.dim_z, item.poly_count);
        item.detail_label = detail;

        sig_to_item.emplace(sig, items_.size());
        items_.push_back(std::move(item));
    }

    std::sort(items_.begin(), items_.end(), [](const PropPaletteItem& a, const PropPaletteItem& b) {
        if (a.category != b.category) return static_cast<u8>(a.category) < static_cast<u8>(b.category);
        if (a.archetype_id != b.archetype_id) return a.archetype_id < b.archetype_id;
        if (a.instance_count != b.instance_count) return a.instance_count > b.instance_count;
        return a.representative_plc_index < b.representative_plc_index;
    });

    // Render and upload 80x80 RGBA thumbnails
    constexpr int kThumbSize = 80;
    std::vector<u8> rgba;
    gl_->ActiveTexture(GL_TEXTURE0);
    for (auto& item : items_) {
        const auto& sm = theme_doc.submeshes[static_cast<std::size_t>(item.submesh_index)];
        render_submesh_thumbnail_rgba(sm, sheet0, pal, item.archetype_id, kThumbSize, rgba);
        GLuint tex = 0;
        gl_->GenTextures(1, &tex);
        gl_->BindTexture(GL_TEXTURE_2D, tex);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kThumbSize, kThumbSize, 0, GL_RGBA,
                        GL_UNSIGNED_BYTE, rgba.data());
        item.texture = tex;
    }
    gl_->BindTexture(GL_TEXTURE_2D, 0);
}

} // namespace rd::mod_tools
