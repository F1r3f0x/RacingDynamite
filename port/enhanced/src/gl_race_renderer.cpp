#include <rd/enhanced/gl_race_renderer.hpp>

#include <rd/assets/tfx_patch.hpp>
#include "../../core/src/race/pause_c.h"
#include <rd/core/gfx/hud_layout.h>
#include <rd/core/gfx/hud_motion.h>
#include <rd/core/gfx/menu_panel.hpp>
#include <rd/core/gfx/transition.hpp>
#include <rd/core/results_c.h>
#include <rd/ui/glide_materials.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace rd::enhanced {
namespace {

constexpr std::array<u8, 7> kTrackBg = {189, 41, 121, 103, 114, 190, 229};

// Match the aspect fit in GlIndexedPipeline::resolve, including a custom race resolution.
RectI resolved_canvas(const EnhancedViewportLayout& layout, i32 fb_w, i32 fb_h) {
    const f64 scale = std::min(f64(fb_w) / layout.render_w, f64(fb_h) / layout.render_h);
    const i32 w = std::max(1, i32(std::lround(layout.render_w * scale)));
    const i32 h = std::max(1, i32(std::lround(layout.render_h * scale)));
    const auto& c = layout.canvas;
    auto x = [&](i32 v) { return (fb_w - w) / 2 + i32(std::lround(f64(v) * w / layout.render_w)); };
    auto y = [&](i32 v) { return (fb_h - h) / 2 + i32(std::lround(f64(v) * h / layout.render_h)); };
    return {x(c.x), y(c.y), x(c.x + c.w) - x(c.x), y(c.y + c.h) - y(c.y)};
}

i32 label_width(const gfx::FontSystem& fonts, std::string_view text, i32 font) {
    if (font < 0 || std::size_t(font) >= fonts.fonts.size()) return 0;
    int error = 0;
    return rd_font_width(fonts.fonts.data(), font, text.data(), text.size(), &error);
}

// The core's race layers already contain .LFT glyphs. For HD captions, keep
// the same indexed sprite lookup and draw the artwork into a clean layer.
bool menu_sprite_layer(gfx::Renderer2D& renderer, const EngineContext& ctx, std::span<u8> pixels) {
    const i32 height = static_cast<i32>(pixels.size() / 320);
    const auto& lookup = ctx.menu_graphics.lookup;
    if (!ctx.world.raster.result_sprites || lookup.size() < 65536 ||
        !renderer.configure(pixels.data(), 320, 320, height, 8) ||
        !renderer.set_clip(0, 0, 320, height))
        return false;
    renderer.set_render_lookup(lookup.data());
    return true;
}

std::string initials(const auto& name) {
    return {name.begin(), std::find(name.begin(), name.begin() + 3, 0)};
}

// Compare against a blank copy of the same bitmap panels. This leaves the original
// glyphs, rank badges, trophy sprites, cars and credits, even where they overlap.
void keep_foreground(std::span<u8> mask, std::span<const u8> source) {
    for (std::size_t i = 0; i < mask.size(); ++i) {
        const u8 ink = source[i];
        mask[i] = (ink == mask[i] || (mask[i] && (ink == 0xFD || ink == 0xBC))) ? 0 : ink;
    }
}

void strip_band_fill(std::span<u8> pixels, u8 fill) noexcept {
    for (u8& px : pixels) {
        if (px == fill) px = 0;
    }
}

struct TrophyMetrics {
    i32 width, height, origin_x, origin_y;
};

TrophyMetrics trophy_metrics(i32 tier) noexcept {
    constexpr i32 widths[] = {61, 61, 69, 61};
    constexpr i32 heights[] = {103, 94, 136, 93};
    const i32 t = std::clamp<i32>(tier, 0, 3);
    return {widths[t], heights[t], widths[t] / 2, heights[t] / 2};
}

inline rd::ui::PixelRect to_pixel_rect(const RectI& r) noexcept {
    return {r.x, r.y, r.w, r.h};
}

i32 polygon_vertex_count(u8 opcode) noexcept {
    switch (opcode) {
    case 1:
    case 2:
    case 7:
    case 8: return 1;
    case 11:
    case 12:
    case 13: return 2;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23: return 3;
    default: return 0;
    }
}

void apply_primitive_material_bias(i32& depth, i16 material) noexcept {
    if (material >= 100) {
        depth -= (material == 210) ? 84 : 92;
    }
}

i32 select_hud_tier(const RaceRasterTables& r, i32 vw, i32 vh) noexcept {
    if (vw >= 640 && vh >= 480 && !r.wide_panel.empty() && !r.wide_gears.empty()) return 2;
    if (vw >= 400 && vh >= 300 && !r.normal_panel.empty()) return 1;
    return 0;
}

std::span<const u8> hud_sheet_for_tier(const RaceRasterTables& r, i32 tier) noexcept {
    if (tier == 2) return r.wide_panel;
    if (tier == 1) return r.normal_panel;
    return r.small_panel;
}

void blit_identity(i32 width, i32 height, std::span<u8> dst, std::span<const u8> sheet, i32 pitch,
                   i32 sx, i32 sy, i32 w, i32 h, i32 x, i32 y) noexcept {
    if (width <= 0 || height <= 0 || sx < 0 || sy < 0 || w <= 0 || h <= 0 || pitch <= 0 ||
        sx + w > pitch || static_cast<std::size_t>((sy + h - 1) * pitch + sx + w) > sheet.size() ||
        dst.size() < static_cast<std::size_t>(width) * height) {
        return;
    }
    const i32 j0 = std::max(0, -y);
    const i32 j1 = std::min(h, height - y);
    const i32 k0 = std::max(0, -x);
    const i32 k1 = std::min(w, width - x);
    for (i32 j = j0; j < j1; ++j) {
        const u8* src_row = sheet.data() + static_cast<std::size_t>(sy + j) * pitch + sx;
        u8* dst_row = dst.data() + static_cast<std::size_t>(y + j) * width + x;
        for (i32 k = k0; k < k1; ++k) {
            const u8 px = src_row[k];
            if (px != 0) dst_row[k] = px;
        }
    }
}

void blit_hud_rect(i32 width, i32 height, std::span<u8> dst, std::span<const u8> sheet,
                   const RdHudLayout& layout, i32 rect_idx, i32 x, i32 y) noexcept {
    const i32* r = layout.rectangles + 4 * rect_idx;
    blit_identity(width, height, dst, sheet, layout.pitch, r[0], r[1], r[2], r[3], x, y);
}

void draw_text_readonly(gfx::FontSystem& fonts, const gfx::SpriteAtlas& sprites,
                        gfx::Renderer2D& renderer, std::string_view text, i32 font_id, i32 x,
                        i32 y, i32 align) {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= fonts.fonts.size()) return;
    auto& slot = fonts.fonts[font_id];
    const auto saved = slot.alignment;
    slot.alignment = align;
    fonts.draw_text(sprites, renderer, text, font_id, x, y);
    slot.alignment = saved;
}

RectI fit_rect_centered(const RectI& outer, i32 src_w, i32 src_h) noexcept {
    if (outer.w <= 0 || outer.h <= 0 || src_w <= 0 || src_h <= 0) return outer;
    const i32 int_scale = std::min(outer.w / src_w, outer.h / src_h);
    i32 dw, dh;
    if (int_scale >= 1) {
        dw = src_w * int_scale;
        dh = src_h * int_scale;
    } else {
        const f64 s = std::min(static_cast<f64>(outer.w) / src_w,
                               static_cast<f64>(outer.h) / src_h);
        dw = std::max(1, static_cast<i32>(std::lround(src_w * s)));
        dh = std::max(1, static_cast<i32>(std::lround(src_h * s)));
    }
    return {outer.x + (outer.w - dw) / 2, outer.y + (outer.h - dh) / 2, dw, dh};
}

} // namespace

GlRaceRenderer::~GlRaceRenderer() {
    shutdown();
}

void GlRaceRenderer::shutdown() {
    own_artwork_.shutdown();
    shared_artwork_ = nullptr;
    shared_textures_ = nullptr;
    tfx_bundle_ = nullptr;
    tfx_cache_ = {};
    tfx_race_textures_.sheets.clear();
    artwork_enabled_ = true;
    last_frame_3dfx_ = false;
    obj_roles_.clear();
    if (pipeline_.gl()) {
        for (auto& s : hud_bg_tex_) pipeline_.delete_overlay_slot(s);
        for (auto& s : hud_fg_tex_) pipeline_.delete_overlay_slot(s);
        for (auto& s : corner_tex_) pipeline_.delete_overlay_slot(s);
        pipeline_.delete_overlay_slot(misc_overlay_tex_);
        for (auto& view_slots : hud_text_slots_) {
            for (auto& ts : view_slots) {
                if (ts.tex) pipeline_.gl()->DeleteTextures(1, &ts.tex);
            }
        }
    }
    hud_text_slots_ = {};
    hud_text_rgba_.clear();
    menus_ = nullptr;
    standalone_menus_.reset();
    pipeline_.shutdown();
    corners_cached_ = false;
    hud_bg_keys_ = {};
    hud_fg_keys_ = {};
    seam_stitcher_.clear();
}

void GlRaceRenderer::set_artwork_override(std::string_view id, const rd::assets::RgbaImage* image) {
    own_artwork_.set(id, image);
}

void GlRaceRenderer::set_artwork_store(const GlArtworkStore* store) noexcept {
    shared_artwork_ = store;
}

void GlRaceRenderer::set_texture_store(const GlTexturePageStore* store) noexcept {
    shared_textures_ = store;
}

void GlRaceRenderer::set_tfx_patch(const rd::assets::TfxPatchBundle* bundle) noexcept {
    if (tfx_bundle_ != bundle ||
        (bundle && tfx_cache_.valid && tfx_cache_.bundle_gen != bundle->generation)) {
        tfx_cache_ = {};
        tfx_race_textures_.sheets.clear();
    }
    tfx_bundle_ = bundle;
}

bool GlRaceRenderer::ensure_tfx_race_textures(const EngineContext& ctx) {
    if (!tfx_bundle_ || !tfx_bundle_->loaded) {
        tfx_cache_ = {};
        tfx_race_textures_.sheets.clear();
        return false;
    }
    const auto& base = ctx.lisa.textures;
    const i32 track_idx = ctx.world.track.index;
    if (track_idx < 0 || track_idx >= static_cast<i32>(rd::assets::kTfxTrackCount) ||
        base.sheets.size() < 2u + rd::assets::kTfxGeneralCount) {
        tfx_cache_ = {};
        return false;
    }
    const auto s0 = base.sheets[0].mip_level(0);
    if (s0.empty()) {
        tfx_cache_ = {};
        return false;
    }
    const std::span<const u8> s8 =
        (base.sheets.size() > 8u) ? base.sheets[8].mip_level(0) : std::span<const u8>{};
    u64 s8_hash = 0;
    if (!s8.empty()) {
        u64 h = 14695981039346656037ull;
        const std::size_t step = std::max<std::size_t>(1u, s8.size() / 64u);
        for (std::size_t i = 0; i < s8.size(); i += step) {
            h ^= s8[i];
            h *= 1099511628211ull;
        }
        s8_hash = h;
    }

    const TfxRaceCacheKey key{
        true,
        track_idx,
        s0.data(),
        s0.size(),
        s8.empty() ? nullptr : s8.data(),
        s8.size(),
        s8_hash,
        tfx_bundle_,
        tfx_bundle_->generation,
    };
    if (tfx_cache_ == key) return true;

    gfx::LisaTextures composed;
    if (!rd::assets::compose_race_tfx_textures(base, track_idx, *tfx_bundle_, composed)) {
        tfx_cache_ = {};
        return false;
    }
    tfx_race_textures_ = std::move(composed);
    tfx_cache_ = key;
    return true;
}

void GlRaceRenderer::set_artwork_enabled(bool enabled) noexcept {
    artwork_enabled_ = enabled;
}

GLuint GlRaceRenderer::artwork(std::string_view id) const noexcept {
    if (!artwork_enabled_) return 0;
    if (const GLuint own = own_artwork_.find(id)) return own;
    return shared_artwork_ ? shared_artwork_->find(id) : 0;
}

GLuint GlRaceRenderer::indexed_artwork(std::string_view prefix, i32 index) const {
    if (!artwork_enabled_) return 0;
    if (const GLuint own = own_artwork_.find_indexed(prefix, index)) return own;
    return shared_artwork_ ? shared_artwork_->find_indexed(prefix, index) : 0;
}

GLuint GlRaceRenderer::trophy_artwork(i32 tier, i32 place) const {
    if (!artwork_enabled_) return 0;
    if (const GLuint own = own_artwork_.find_trophy(tier, place)) return own;
    return shared_artwork_ ? shared_artwork_->find_trophy(tier, place) : 0;
}

GLuint GlRaceRenderer::hud_text_texture(std::size_t view_slot, std::size_t text_slot,
                                        i32 hud_font_slot, std::string_view text, i32 target_w,
                                        i32 target_h, i32 raster_scale) {
    if (!artwork_enabled_ || !menus_ || !pipeline_.gl()) return 0;
    const auto* atlas = menus_->font_atlas();
    if (!atlas || !atlas->has_hud_font_override(hud_font_slot)) return 0;
    if (view_slot >= hud_text_slots_.size() || text_slot >= hud_text_slots_[view_slot].size()) {
        return 0;
    }
    auto& slot = hud_text_slots_[view_slot][text_slot];
    const u64 gen = atlas->font_override_generation();
    if (slot.tex && slot.hud_slot == hud_font_slot && slot.font_gen == gen &&
        slot.target_w == target_w && slot.target_h == target_h &&
        slot.raster_scale == raster_scale && slot.text == text) {
        return slot.tex;
    }
    i32 out_w = 0, out_h = 0;
    if (!atlas->render_hud_text_rgba(hud_font_slot, text, target_w, target_h, raster_scale,
                                     hud_text_rgba_, out_w, out_h) ||
        out_w <= 0 || out_h <= 0) {
        return 0;
    }
    const auto* gl = pipeline_.gl();
    if (!slot.tex) gl->GenTextures(1, &slot.tex);
    gl->ActiveTexture(GL_TEXTURE0);
    gl->BindTexture(GL_TEXTURE_2D, slot.tex);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, out_w, out_h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   hud_text_rgba_.data());
    gl->BindTexture(GL_TEXTURE_2D, 0);
    slot.hud_slot = hud_font_slot;
    slot.font_gen = gen;
    slot.target_w = target_w;
    slot.target_h = target_h;
    slot.raster_scale = raster_scale;
    slot.text.assign(text);
    return slot.tex;
}

bool GlRaceRenderer::init(const GlApi& api, std::string* error, ui::IgnitionMenuRenderer* menus) {
    shutdown();
    if (!pipeline_.init(api, error)) return false;
    own_artwork_.init(api);
    if (!menus) {
        standalone_menus_ = std::make_unique<ui::IgnitionMenuRenderer>();
        if (!standalone_menus_->init(api, error)) {
            shutdown();
            return false;
        }
        menus = standalone_menus_.get();
    }
    menus_ = menus;

    for (auto& s : hud_bg_tex_) pipeline_.init_overlay_slot(s);
    for (auto& s : hud_fg_tex_) pipeline_.init_overlay_slot(s);
    for (auto& s : corner_tex_) pipeline_.init_overlay_slot(s);
    pipeline_.init_overlay_slot(misc_overlay_tex_);
    corners_cached_ = false;
    hud_bg_keys_ = {};
    hud_fg_keys_ = {};

    // Identity lookup table for read-only software sprite/text composition:
    // source index 0 leaves destination untouched; non-zero writes exact source index.
    id_lut_.resize(65536);
    for (u32 s = 0; s < 256; ++s) {
        for (u32 d = 0; d < 256; ++d) {
            id_lut_[(s << 8) | d] = static_cast<u8>(s ? s : d);
        }
    }
    return true;
}

void GlRaceRenderer::push_2d_quad(const RectI& vp, f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0,
                                  f32 u1, f32 v1, i32 mode, i32 lut_id, i32 byte_offset,
                                  i32 flags) {
    const f32 nx0 = (x0 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 nx1 = (x1 / static_cast<f32>(vp.w)) * 2.0f - 1.0f;
    const f32 ny0 = 1.0f - (y0 / static_cast<f32>(vp.h)) * 2.0f;
    const f32 ny1 = 1.0f - (y1 / static_cast<f32>(vp.h)) * 2.0f;
    const SceneVertex a{nx0, ny0, 0.0f, 1.0f, u0, v0, mode, lut_id, byte_offset, flags};
    const SceneVertex b{nx1, ny0, 0.0f, 1.0f, u1, v0, mode, lut_id, byte_offset, flags};
    const SceneVertex c{nx1, ny1, 0.0f, 1.0f, u1, v1, mode, lut_id, byte_offset, flags};
    const SceneVertex d{nx0, ny1, 0.0f, 1.0f, u0, v1, mode, lut_id, byte_offset, flags};
    direct_verts_.push_back(a);
    direct_verts_.push_back(b);
    direct_verts_.push_back(c);
    direct_verts_.push_back(a);
    direct_verts_.push_back(c);
    direct_verts_.push_back(d);
}

void GlRaceRenderer::push_bucket_tri(i32 bucket, const SceneVertex& a, const SceneVertex& b,
                                     const SceneVertex& c, u32 group_id) {
    const i32 bi = std::clamp<i32>(bucket, 0, kNumBuckets - 1);
    const i32 idx = static_cast<i32>(bucket_items_.size());
    bucket_items_.push_back({bucket_heads_[bi], a, b, c, group_id});
    bucket_heads_[bi] = idx;
}

void GlRaceRenderer::render_scene_viewport(const EngineContext& ctx, std::size_t view_idx,
                                           const RectI& vp, f64 scale_x, f64 scale_y,
                                           f64 depth_bias, const InterpolationState* interp,
                                           f64 alpha, bool repair_track_seams, bool use_3dfx,
                                           const gfx::LisaCamera* camera_override) {
    const auto& w = ctx.world;
    const auto& lisa = ctx.lisa;
    if (w.racers.empty() || w.cameras.empty()) return;

    // Sky/background fill for this viewport: r = kTrackBg, g = 0 (uncovered sky/crack)
    const i32 track_idx = std::clamp(w.track.index, 0, 6);
    pipeline_.clear_viewport(kTrackBg[track_idx], 0u);

    direct_verts_.clear();
    if (track_idx == 2) {
        // CARIB special horizon sky band generalized cleanly for arbitrary viewport height (g = 0)
        const f32 band_h = static_cast<f32>(std::lround(vp.h * 25.0 / 200.0));
        push_2d_quad(vp, 0.0f, 0.0f, static_cast<f32>(vp.w), band_h, 0.0f, 114.0f, 0.0f, 114.0f,
                     0, 0, 0, 0);
        pipeline_.draw_scene_batch(direct_verts_, false);
        direct_verts_.clear();
    }

    // Read-only camera setup (interpolated when available, or editor override)
    const bool use_interp = (interp != nullptr) && interp->ready();
    gfx::LisaCamera cam = lisa.camera;
    if (view_idx == 0 && camera_override != nullptr) {
        cam = *camera_override;
    } else if (use_interp) {
        cam = interp->interpolated_camera(view_idx, alpha);
    } else {
        w.set_race_view(cam, view_idx);
    }

    const CameraBasis basis = build_camera_basis(cam, vp.w, vp.h, scale_x, scale_y, depth_bias);
    const auto ref_proj = rd_race_projection(800, 600);
    const f64 proj_norm_w =
        (w.scene.projection.width > 0)
            ? (static_cast<f64>(ref_proj.width) / w.scene.projection.width) * (scale_x / 550.0)
            : (scale_x / 550.0);
    const f64 proj_norm_h =
        (w.scene.projection.height > 0)
            ? (static_cast<f64>(ref_proj.height) / w.scene.projection.height) * (scale_y / 550.0)
            : (scale_y / 550.0);

    // Collect all frustum-visible objects without legacy vis_region far-side culling
    const u64 t_cull_start = SDL_GetTicksNS();
    candidates_.clear();
    const auto& objs = lisa.spatial_objects;
    for (u32 i = 0; i < objs.size(); ++i) {
        const auto& obj = objs[i];
        if (!obj.linked || obj.released || obj.binding.mesh.empty()) continue;
        ++last_stats_.total_objects;
        const f64 rad =
            std::max<f64>(obj.binding.radius ? static_cast<f64>(obj.binding.radius) : 500.0, 500.0) +
            256.0;
        if (use_interp) {
            const auto pose = interp->interpolated_object(i, alpha);
            if (!is_object_in_frustum_f64(basis, pose.position, rad)) {
                ++last_stats_.frustum_culled_objects;
                continue;
            }
        } else {
            if (!is_object_in_frustum(basis, obj.position, rad)) {
                ++last_stats_.frustum_culled_objects;
                continue;
            }
        }
        candidates_.push_back(i);
    }

    // Starting-grid countdown arrow (temporarily linked only in rd_core's render_viewport)
    if (view_idx < w.scene.arrows.size() && w.timing.countdown >= 60.0 &&
        w.timing.countdown < 130.0 && (static_cast<i32>(w.timing.countdown * 0.125) % 2) == 0) {
        const u32 h = w.scene.arrows[view_idx].object.value;
        if (h < objs.size() && !objs[h].released && !objs[h].binding.mesh.empty()) {
            const f64 rad =
                std::max<f64>(
                    objs[h].binding.radius ? static_cast<f64>(objs[h].binding.radius) : 500.0,
                    500.0) +
                256.0;
            if (is_object_in_frustum(basis, objs[h].position, rad) &&
                std::find(candidates_.begin(), candidates_.end(), h) == candidates_.end()) {
                candidates_.push_back(h);
            }
        }
    }

    bucket_heads_.fill(-1);
    bucket_items_.clear();
    bucket_items_.reserve(candidates_.size() * 12 + 256);

    if (use_3dfx) {
        obj_roles_.assign(objs.size(), 0u);
        for (const auto& desc : w.replay.parts) {
            if (desc.object && desc.object.value < obj_roles_.size()) {
                obj_roles_[desc.object.value] = 1u; // ghost car
            }
        }
        for (const auto& veh : w.scene.vehicles) {
            if (veh.shadow.object && veh.shadow.object.value < obj_roles_.size()) {
                obj_roles_[veh.shadow.object.value] = 2u; // car shadow
            }
        }
        for (const auto& desc : w.scene.skids) {
            if (desc.object && desc.object.value < obj_roles_.size()) {
                obj_roles_[desc.object.value] = 3u; // skidmark
            }
        }
        const u8 weather_role =
            (w.scene.weather.type == 1) ? 4u : ((w.scene.weather.type == 2) ? 5u : 0u);
        if (weather_role != 0u) {
            for (const auto& desc : w.scene.weather.objects) {
                if (desc.object && desc.object.value < obj_roles_.size()) {
                    obj_roles_[desc.object.value] = weather_role; // 4 = rain, 5 = snow
                }
            }
        }
    }

    const bool adaptive_batches = lisa.textures.adaptive_batches();
    const f32 pt_half = std::max(0.75f, static_cast<f32>(vp.h) / 800.0f);
    const f32 line_half = std::max(0.65f, static_cast<f32>(vp.h) / 1080.0f);

    auto make_screen_vert = [&](f64 sx, f64 sy, f32 u, f32 v, i32 mode, i32 lut_id,
                                i32 byte_offset, i32 flags) -> SceneVertex {
        return {
            static_cast<f32>((sx / vp.w) * 2.0 - 1.0),
            static_cast<f32>(1.0 - (sy / vp.h) * 2.0),
            0.0f,
            1.0f,
            u,
            v,
            mode,
            lut_id,
            byte_offset,
            flags,
        };
    };

    auto make_clip_vert = [&](const ProjectedVertex& pv, f32 u, f32 v, i32 mode, i32 lut_id,
                              i32 byte_offset, i32 flags) -> SceneVertex {
        const ClipPos cp = to_clip_space(basis, pv);
        return {cp.x, cp.y, cp.z, cp.w, u, v, mode, lut_id, byte_offset, flags};
    };

    u32 next_group_id = 1;
    const auto& vm = basis.view_mat;
    for (u32 obj_idx : candidates_) {
        const auto& obj = objs[obj_idx];
        const i32 sheet_idx = static_cast<i32>(obj.binding.texture_sheet);
        const i32 sheet_base = pipeline_.sheet_base_byte(sheet_idx);
        const bool has_sheet = pipeline_.has_sheet(sheet_idx);
        const i16 material = static_cast<i16>(obj.binding.option_a);
        const u8 obj_role =
            (use_3dfx && obj_idx < obj_roles_.size()) ? obj_roles_[obj_idx] : 0u;

        BinaryReader reader(obj.binding.mesh);
        u32 vcount = 0, pcount = 0;
        if (!reader.read_u32_le(vcount) || !reader.read_u32_le(pcount) ||
            vcount > reader.remaining() / 12) {
            continue;
        }

        f64 obj_pos_x, obj_pos_y, obj_pos_z;
        bool has_rot = false;
        std::array<f64, 9> om{};
        if (use_interp) {
            const auto pose = interp->interpolated_object(obj_idx, alpha);
            obj_pos_x = pose.position[0];
            obj_pos_y = pose.position[1];
            obj_pos_z = pose.position[2];
            has_rot = pose.has_rotation;
            if (has_rot) {
                om = build_object_matrix_f64(basis, pose.angles_tenths, true);
            }
        } else {
            obj_pos_x = static_cast<f64>(obj.position[0]);
            obj_pos_y = static_cast<f64>(obj.position[1]);
            obj_pos_z = static_cast<f64>(obj.position[2]);
            has_rot = (obj.parameter[0] != 0 || obj.parameter[1] != 0 || obj.parameter[2] != 0);
            if (has_rot) {
                om = build_object_matrix(basis, obj.parameter, lisa.sine);
            }
        }

        proj_verts_.resize(vcount);
        if (!has_rot) {
            // Watertight shared-vertex transform: add local offset in world space before vm multiply
            for (u32 vi = 0; vi < vcount; ++vi) {
                i32 vx = 0, vy = 0, vz = 0;
                reader.read_i32_le(vx);
                reader.read_i32_le(vy);
                reader.read_i32_le(vz);
                const f64 wx = (obj_pos_x + static_cast<f64>(vx)) - basis.cam_pos[0];
                const f64 wy = (obj_pos_y - static_cast<f64>(vy)) - basis.cam_pos[1];
                const f64 wz = (obj_pos_z + static_cast<f64>(vz)) - basis.cam_pos[2];
                const f64 xc = vm[0] * wx + vm[1] * wy + vm[2] * wz;
                const f64 yc = vm[3] * wx + vm[4] * wy + vm[5] * wz;
                const f64 zc = vm[6] * wx + vm[7] * wy + vm[8] * wz;
                proj_verts_[vi] = project_vertex(basis, xc, yc, zc);
            }
        } else {
            const f64 rx = obj_pos_x - basis.cam_pos[0];
            const f64 ry = obj_pos_y - basis.cam_pos[1];
            const f64 rz = obj_pos_z - basis.cam_pos[2];
            const f64 bx = vm[0] * rx + vm[1] * ry + vm[2] * rz;
            const f64 by = vm[3] * rx + vm[4] * ry + vm[5] * rz;
            const f64 bz = vm[6] * rx + vm[7] * ry + vm[8] * rz;
            for (u32 vi = 0; vi < vcount; ++vi) {
                i32 vx = 0, vy = 0, vz = 0;
                reader.read_i32_le(vx);
                reader.read_i32_le(vy);
                reader.read_i32_le(vz);
                const f64 fx = static_cast<f64>(vx);
                const f64 fy = static_cast<f64>(vy);
                const f64 fz = static_cast<f64>(vz);
                const f64 xc = bx + om[0] * fx + om[1] * fy + om[2] * fz;
                const f64 yc = by + om[3] * fx + om[4] * fy + om[5] * fz;
                const f64 zc = bz + om[6] * fx + om[7] * fy + om[8] * fz;
                proj_verts_[vi] = project_vertex(basis, xc, yc, zc);
            }
        }

        bool extended_run = false;
        u8 prev_blend_op = 0;
        i32 prev_blend_bucket = -1;
        u32 prev_blend_vi[3]{};
        u32 prev_blend_gid = 0;
        auto alloc_3d_blend_gid = [&](u8 op, i32 bucket, const u32 v[3]) -> u32 {
            if (prev_blend_gid != 0 && op == prev_blend_op && bucket == prev_blend_bucket) {
                int shared = 0;
                for (int a = 0; a < 3; ++a) {
                    if (v[a] == prev_blend_vi[0] || v[a] == prev_blend_vi[1] ||
                        v[a] == prev_blend_vi[2]) {
                        ++shared;
                    }
                }
                if (shared >= 2) {
                    const u32 gid = prev_blend_gid;
                    prev_blend_gid = 0; // Pair at most 2 triangles per planar quad
                    return gid;
                }
            }
            const u32 gid = next_group_id++;
            prev_blend_op = op;
            prev_blend_bucket = bucket;
            prev_blend_vi[0] = v[0];
            prev_blend_vi[1] = v[1];
            prev_blend_vi[2] = v[2];
            prev_blend_gid = gid;
            return gid;
        };

        for (u32 pi = 0; pi < pcount; ++pi) {
            u32 header = 0;
            if (!reader.read_u32_le(header)) break;
            const u8 op = static_cast<u8>(header);
            const i32 nverts = polygon_vertex_count(op);
            if (nverts == 0) break;

            u32 vi[3]{};
            bool valid_indices = true;
            for (i32 j = 0; j < nverts; ++j) {
                if (!reader.read_u32_le(vi[j]) || vi[j] >= vcount) {
                    valid_indices = false;
                    break;
                }
            }
            if (!valid_indices) break;

            if (op != 17) extended_run = (op == 21 && adaptive_batches);

            if (op == 1 || op == 2) {
                u32 color = 0;
                if (!reader.read_u32_le(color)) break;
                const auto& pv = proj_verts_[vi[0]];
                if (pv.depth_lisa <= 200.0 || pv.w <= kLisaNearW) continue;
                i32 d = (static_cast<i32>(pv.depth_lisa) * 3) >> 4;
                apply_primitive_material_bias(d, material);
                const i32 flags = 2;
                if (use_3dfx && op == 2) {
                    const i32 argb = rd::ui::glide_point_translucent_color(
                        static_cast<u8>(color & 255u), w.raster.shade, ctx.primary_surface.palette);
                    const SceneVertex a = make_screen_vert(pv.screen_x - pt_half, pv.screen_y - pt_half, 0.0f, 0.0f, 9, argb, 0, flags);
                    const SceneVertex b = make_screen_vert(pv.screen_x + pt_half, pv.screen_y - pt_half, 0.0f, 0.0f, 9, argb, 0, flags);
                    const SceneVertex c = make_screen_vert(pv.screen_x + pt_half, pv.screen_y + pt_half, 0.0f, 0.0f, 9, argb, 0, flags);
                    const SceneVertex e = make_screen_vert(pv.screen_x - pt_half, pv.screen_y + pt_half, 0.0f, 0.0f, 9, argb, 0, flags);
                    const u32 gid = next_group_id++;
                    prev_blend_gid = 0;
                    push_bucket_tri(d, a, b, c, gid);
                    push_bucket_tri(d, a, c, e, gid);
                    continue;
                }
                const i32 mode = (op == 1) ? 1 : 5;
                const i32 lut_id = (op == 1) ? 0 : 1; // .TAB vs .SHD
                const f32 u = (op == 1) ? 0.0f : static_cast<f32>(color & 255u);
                const f32 v = (op == 1) ? static_cast<f32>(color & 255u) : 0.0f;
                const SceneVertex a =
                    make_screen_vert(pv.screen_x - pt_half, pv.screen_y - pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex b =
                    make_screen_vert(pv.screen_x + pt_half, pv.screen_y - pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex c =
                    make_screen_vert(pv.screen_x + pt_half, pv.screen_y + pt_half, u, v, mode, lut_id, 0, flags);
                const SceneVertex e =
                    make_screen_vert(pv.screen_x - pt_half, pv.screen_y + pt_half, u, v, mode, lut_id, 0, flags);
                const u32 gid = (mode >= 4) ? next_group_id++ : 0u;
                prev_blend_gid = 0;
                push_bucket_tri(d, a, b, c, gid);
                push_bucket_tri(d, a, c, e, gid);
            } else if (op == 11 || op == 12 || op == 13) {
                u32 payload[3]{};
                const i32 pwords = (op == 13) ? 3 : 1;
                bool ok = true;
                for (i32 j = 0; j < pwords; ++j) {
                    if (!reader.read_u32_le(payload[j])) ok = false;
                }
                if (!ok) break;
                ProjectedVertex a = proj_verts_[vi[0]];
                ProjectedVertex b = proj_verts_[vi[1]];
                if (a.depth_lisa + b.depth_lisa <= 400.0) continue;
                if (a.w <= kLisaNearW && b.w <= kLisaNearW) continue;
                if (a.w < kLisaNearW) {
                    const f64 t = (kLisaNearW - a.w) / (b.w - a.w);
                    a = project_vertex(basis, a.xc + (b.xc - a.xc) * t,
                                       a.yc + (b.yc - a.yc) * t, a.zc + (b.zc - a.zc) * t);
                } else if (b.w < kLisaNearW) {
                    const f64 t = (kLisaNearW - b.w) / (a.w - b.w);
                    b = project_vertex(basis, b.xc + (a.xc - b.xc) * t,
                                       b.yc + (a.yc - b.yc) * t, b.zc + (a.zc - b.zc) * t);
                }
                const f64 dx = b.screen_x - a.screen_x;
                const f64 dy = b.screen_y - a.screen_y;
                const f64 len = std::hypot(dx, dy);
                if (len < 1e-4) continue;
                const f64 nx = (-dy / len) * line_half;
                const f64 ny = (dx / len) * line_half;
                i32 d = (static_cast<i32>(a.depth_lisa) + 2 * static_cast<i32>(b.depth_lisa)) >> 4;
                apply_primitive_material_bias(d, material);
                const i32 mode = (op == 13) ? 5 : 1;
                const i32 lut_id = (op == 13) ? 1 : 0; // .SHD vs .TAB
                const i32 flags = 2;
                if (use_3dfx && op == 13) {
                    const i32 top_argb = rd::ui::kGlideRainTopArgb;
                    const i32 bot_argb = rd::ui::kGlideRainBottomArgb;
                    const SceneVertex v0 =
                        make_screen_vert(a.screen_x + nx, a.screen_y + ny, 0.0f, 0.0f, 10, top_argb, bot_argb, flags);
                    const SceneVertex v1 =
                        make_screen_vert(b.screen_x + nx, b.screen_y + ny, 1.0f, 0.0f, 10, top_argb, bot_argb, flags);
                    const SceneVertex v2 =
                        make_screen_vert(b.screen_x - nx, b.screen_y - ny, 1.0f, 0.0f, 10, top_argb, bot_argb, flags);
                    const SceneVertex v3 =
                        make_screen_vert(a.screen_x - nx, a.screen_y - ny, 0.0f, 0.0f, 10, top_argb, bot_argb, flags);
                    const u32 gid = next_group_id++;
                    prev_blend_gid = 0;
                    push_bucket_tri(d, v0, v1, v2, gid);
                    push_bucket_tri(d, v0, v2, v3, gid);
                    continue;
                }
                const f32 s0 = (op == 13) ? static_cast<f32>((payload[0] >> 8) & 255u) : 0.0f;
                const f32 s1 = (op == 13) ? static_cast<f32>((payload[1] >> 8) & 255u) : 0.0f;
                const f32 col = (op == 13) ? 0.0f : static_cast<f32>(payload[0] & 255u);
                const SceneVertex v0 =
                    make_screen_vert(a.screen_x + nx, a.screen_y + ny, s0, col, mode, lut_id, 0, flags);
                const SceneVertex v1 =
                    make_screen_vert(b.screen_x + nx, b.screen_y + ny, s1, col, mode, lut_id, 0, flags);
                const SceneVertex v2 =
                    make_screen_vert(b.screen_x - nx, b.screen_y - ny, s1, col, mode, lut_id, 0, flags);
                const SceneVertex v3 =
                    make_screen_vert(a.screen_x - nx, a.screen_y - ny, s0, col, mode, lut_id, 0, flags);
                const u32 gid = (mode >= 4) ? next_group_id++ : 0u;
                prev_blend_gid = 0;
                push_bucket_tri(d, v0, v1, v2, gid);
                push_bucket_tri(d, v0, v2, v3, gid);
            } else if (op == 7 || op == 8) {
                u32 pl[7]{};
                bool ok = true;
                for (int j = 0; j < 7; ++j) {
                    if (!reader.read_u32_le(pl[j])) ok = false;
                }
                if (!ok) break;
                if (!has_sheet) continue;
                const auto& pv = proj_verts_[vi[0]];
                if (pv.depth_lisa <= 200.0 || pv.w <= kLisaNearW) continue;
                const f64 u0 = static_cast<f64>(static_cast<i32>(pl[0])) / 256.0;
                const f64 v0 = static_cast<f64>(static_cast<i32>(pl[1])) / 256.0;
                const f64 u1 = static_cast<f64>(static_cast<i32>(pl[2])) / 256.0;
                const f64 v1 = static_cast<f64>(static_cast<i32>(pl[3])) / 256.0;
                const f64 du = u1 - u0;
                const f64 dv = v1 - v0;
                const i32 page_offset = static_cast<i32>(pl[4]);
                const f64 w_in = static_cast<f64>(static_cast<i32>(pl[5]));
                const f64 h_in = static_cast<f64>(static_cast<i32>(pl[6]));
                f64 w_fp16, h_fp16;
                i32 lut_id;
                if (op == 7) {
                    const f64 factor = 4.0 / pv.depth_lisa;
                    w_fp16 = factor * (w_in * proj_norm_w);
                    h_fp16 = factor * (h_in * proj_norm_h);
                    lut_id = 1; // .SHD (active_shade)
                } else {
                    w_fp16 = 0.003952569328248501 * basis.scale_y * w_in;
                    h_fp16 = 0.004820206304829848 * basis.scale_y * h_in;
                    lut_id = 3; // .PAN (shade)
                }
                const f64 half_w = std::abs(du * (w_fp16 / 65536.0)) * 0.5;
                const f64 half_h = std::abs(dv * (h_fp16 / 65536.0)) * 0.5;
                if (half_w < 0.1 || half_h < 0.1) continue;
                i32 d = static_cast<i32>(pv.depth_lisa * 2.8) >> 4;
                if (material >= 100) d -= 92;
                const i32 byte_off = sheet_base + page_offset;
                const f32 fu0 = static_cast<f32>(u0), fv0 = static_cast<f32>(v0);
                const f32 fu1 = static_cast<f32>(u1), fv1 = static_cast<f32>(v1);
                i32 mode = 4;
                if (use_3dfx) {
                    if (op == 7 && obj_role == 5u) {
                        mode = 7; // 0x1A additive snow
                        lut_id = (pi & 1u) ? 0x7F : 0x3F;
                    } else if (op == 7) {
                        const auto mat = rd::ui::classify_glide_race_billboard(
                            sheet_idx, static_cast<i32>((u0 + u1) * 0.5),
                            static_cast<i32>((v0 + v1) * 0.5));
                        switch (mat.kind) {
                        case rd::ui::GlideBlendKind::additive:
                            mode = 7;
                            lut_id = mat.alpha;
                            break;
                        case rd::ui::GlideBlendKind::darken:
                            mode = 8;
                            lut_id = mat.alpha;
                            break;
                        case rd::ui::GlideBlendKind::translucent:
                            mode = 6;
                            lut_id = mat.alpha;
                            break;
                        case rd::ui::GlideBlendKind::opaque:
                            mode = 2;
                            lut_id = 0;
                            break;
                        case rd::ui::GlideBlendKind::cutout:
                        default:
                            mode = 3;
                            lut_id = 2;
                            break;
                        }
                    } else {
                        mode = 3; // arrow / driver name chromakey-0 cutout
                        lut_id = 2;
                    }
                }
                const SceneVertex a =
                    make_screen_vert(pv.screen_x - half_w, pv.screen_y - half_h, fu0, fv0, mode, lut_id, byte_off, 2);
                const SceneVertex b =
                    make_screen_vert(pv.screen_x + half_w, pv.screen_y - half_h, fu1, fv0, mode, lut_id, byte_off, 2);
                const SceneVertex c =
                    make_screen_vert(pv.screen_x + half_w, pv.screen_y + half_h, fu1, fv1, mode, lut_id, byte_off, 2);
                const SceneVertex e =
                    make_screen_vert(pv.screen_x - half_w, pv.screen_y + half_h, fu0, fv1, mode, lut_id, byte_off, 2);
                const u32 gid = (mode >= 4) ? next_group_id++ : 0u;
                prev_blend_gid = 0;
                push_bucket_tri(d, a, b, c, gid);
                push_bucket_tri(d, a, c, e, gid);
            } else if (op == 15 || op == 16 || op == 20) {
                u32 payload = 0;
                if (!reader.read_u32_le(payload)) break;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 depth_sum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (depth_sum <= 600.0) {
                    ++last_stats_.culled_depth_tris;
                    continue;
                }
                if (p0.w <= kLisaNearW && p1.w <= kLisaNearW && p2.w <= kLisaNearW) {
                    ++last_stats_.culled_near_tris;
                    continue;
                }
                if (!is_front_facing(basis, p0, p1, p2)) {
                    ++last_stats_.culled_backface_tris;
                    continue;
                }
                i32 d = static_cast<i32>(depth_sum) >> 4;
                i32 mode, lut_id, flags;
                i32 byte_off = 0;
                f32 u, v;
                if (op == 20) {
                    if (material >= 100) d -= 76;
                    flags = 2;
                    const u8 shade_byte = static_cast<u8>(payload & 255u);
                    mode = 5;
                    lut_id = 1; // .SHD (tiremarks & car shadows)
                    u = static_cast<f32>(shade_byte);
                    v = 0.0f;
                    if (use_3dfx) {
                        i32 argb = 0;
                        if (obj_role == 1u) {
                            if (rd::ui::glide_ghost_additive_color(shade_byte,
                                                                   ctx.primary_surface.palette,
                                                                   argb)) {
                                mode = 10;
                                lut_id = argb;
                                byte_off = argb;
                                u = 0.0f;
                            }
                        } else if (obj_role == 3u) {
                            if (rd::ui::glide_skid_darken_color(shade_byte, argb)) {
                                mode = 11;
                                lut_id = argb;
                                u = 0.0f;
                            }
                        } else if (obj_role == 2u) {
                            if (rd::ui::glide_shadow_translucent_color(0x20u,
                                                                       ctx.primary_surface.palette,
                                                                       argb)) {
                                mode = 9;
                                lut_id = argb;
                                u = 0.0f;
                            }
                        } else {
                            if (rd::ui::glide_shadow_translucent_color(shade_byte,
                                                                       ctx.primary_surface.palette,
                                                                       argb)) {
                                mode = 9;
                                lut_id = argb;
                                u = 0.0f;
                            }
                        }
                    }
                } else {
                    apply_primitive_material_bias(d, material);
                    mode = 1;
                    lut_id = 0; // .TAB
                    flags = 1;
                    u = 0.0f;
                    v = static_cast<f32>(payload & 255u);
                }
                const u32 gid = (mode >= 4) ? alloc_3d_blend_gid(op, d, vi) : 0u;
                if (mode < 4) prev_blend_gid = 0;
                push_bucket_tri(d, make_clip_vert(p0, u, v, mode, lut_id, byte_off, flags),
                                make_clip_vert(p1, u, v, mode, lut_id, byte_off, flags),
                                make_clip_vert(p2, u, v, mode, lut_id, byte_off, flags), gid);
            } else {
                // Opcodes 17, 18, 19, 21, 22, 23: textured triangles
                i32 uv[6]{};
                u32 page_offset = 0;
                bool ok = true;
                for (int j = 0; j < 6; ++j) {
                    if (!reader.read_i32_le(uv[j])) ok = false;
                }
                if (!ok || !reader.read_u32_le(page_offset)) break;
                if (!has_sheet) continue;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 depth_sum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (depth_sum <= 600.0) {
                    ++last_stats_.culled_depth_tris;
                    continue;
                }
                if (p0.w <= kLisaNearW && p1.w <= kLisaNearW && p2.w <= kLisaNearW) {
                    ++last_stats_.culled_near_tris;
                    continue;
                }
                if (!is_front_facing(basis, p0, p1, p2)) {
                    ++last_stats_.culled_backface_tris;
                    continue;
                }
                i32 d = static_cast<i32>(depth_sum) >> 4;
                const bool opaque = (op == 17 || op == 21);
                const bool cutout = (op == 18 || op == 22);
                if (opaque) {
                    if (op == 21 || extended_run) d -= 80;
                    apply_primitive_material_bias(d, material);
                } else {
                    if (op == 22 || op == 23) d -= 80;
                    if (material >= 100) d -= 92;
                }
                i32 mode = opaque ? 2 : (cutout ? 3 : 4);
                i32 lut_id = opaque ? 0 : (cutout ? 2 : 1); // .SHD for op 19/23
                i32 flags = opaque ? 1 : 2;
                if (use_3dfx) {
                    const auto mat = rd::ui::classify_glide_race_triangle(
                        track_idx, sheet_idx, op, uv[0], uv[1], uv[2], uv[3], uv[4], uv[5],
                        static_cast<i32>(page_offset));
                    switch (mat.kind) {
                    case rd::ui::GlideBlendKind::opaque:
                        mode = 2;
                        lut_id = 0;
                        flags = 1;
                        break;
                    case rd::ui::GlideBlendKind::cutout:
                        mode = 3;
                        lut_id = 2;
                        flags = 2;
                        break;
                    case rd::ui::GlideBlendKind::translucent:
                        mode = 6;
                        lut_id = mat.alpha;
                        flags = 2;
                        break;
                    case rd::ui::GlideBlendKind::additive:
                        mode = 7;
                        lut_id = mat.alpha;
                        flags = 2;
                        break;
                    case rd::ui::GlideBlendKind::darken:
                        mode = 8;
                        lut_id = mat.alpha;
                        flags = 2;
                        break;
                    default:
                        break;
                    }
                }
                const i32 byte_off = sheet_base + static_cast<i32>(page_offset);
                const u32 gid = (mode >= 4) ? alloc_3d_blend_gid(op, d, vi) : 0u;
                if (mode < 4) prev_blend_gid = 0;
                push_bucket_tri(
                    d,
                    make_clip_vert(p0, uv[0] / 256.0f, uv[1] / 256.0f, mode, lut_id, byte_off, flags),
                    make_clip_vert(p1, uv[2] / 256.0f, uv[3] / 256.0f, mode, lut_id, byte_off, flags),
                    make_clip_vert(p2, uv[4] / 256.0f, uv[5] / 256.0f, mode, lut_id, byte_off, flags),
                    gid);
            }
        }

        if (repair_track_seams && has_sheet) {
            const auto range = seam_stitcher_.range_for_object(obj_idx);
            if (range.count > 0) {
                const auto& st_tris = seam_stitcher_.triangles();
                for (u32 si = 0; si < range.count; ++si) {
                    const auto& st = st_tris[static_cast<std::size_t>(range.first + si)];
                    if (static_cast<std::size_t>(st.src_uv_byte_offset) + 28u >
                        obj.binding.mesh.size()) {
                        continue;
                    }
                    BinaryReader uv_reader(
                        obj.binding.mesh.subspan(st.src_uv_byte_offset, 28u));
                    i32 uv[6]{};
                    u32 page_offset = 0;
                    bool uv_ok = true;
                    for (int j = 0; j < 6; ++j) {
                        if (!uv_reader.read_i32_le(uv[j])) uv_ok = false;
                    }
                    if (!uv_ok || !uv_reader.read_u32_le(page_offset)) continue;

                    ProjectedVertex spv[3]{};
                    for (int k = 0; k < 3; ++k) {
                        const f64 wx = st.world_pos[k][0] - basis.cam_pos[0];
                        const f64 wy = st.world_pos[k][1] - basis.cam_pos[1];
                        const f64 wz = st.world_pos[k][2] - basis.cam_pos[2];
                        const f64 xc = vm[0] * wx + vm[1] * wy + vm[2] * wz;
                        const f64 yc = vm[3] * wx + vm[4] * wy + vm[5] * wz;
                        const f64 zc = vm[6] * wx + vm[7] * wy + vm[8] * wz;
                        spv[k] = project_vertex(basis, xc, yc, zc);
                    }
                    const f64 depth_sum =
                        spv[0].depth_lisa + spv[1].depth_lisa + spv[2].depth_lisa;
                    if (depth_sum <= 600.0) continue;
                    if (spv[0].w <= kLisaNearW && spv[1].w <= kLisaNearW &&
                        spv[2].w <= kLisaNearW) {
                        continue;
                    }
                    if (!is_front_facing(basis, spv[0], spv[1], spv[2])) continue;

                    const i32 d = (static_cast<i32>(depth_sum) >> 4) + st.bucket_bias + 2;
                    const i32 byte_off = sheet_base + static_cast<i32>(page_offset);
                    const u8 ea = st.edge_vi[0];
                    const u8 eb = st.edge_vi[1];
                    const u8 ec = st.edge_vi[2];
                    const f32 ua = uv[2 * ea] / 256.0f;
                    const f32 va = uv[2 * ea + 1] / 256.0f;
                    const f32 ub = uv[2 * eb] / 256.0f;
                    const f32 vb = uv[2 * eb + 1] / 256.0f;
                    const f32 uc = uv[2 * ec] / 256.0f;
                    const f32 vc = uv[2 * ec + 1] / 256.0f;

                    SceneVertex sv[3]{};
                    for (int k = 0; k < 3; ++k) {
                        const f32 t = st.uv_t[k];
                        const f32 eu = ua + (ub - ua) * t;
                        const f32 ev = va + (vb - va) * t;
                        const f32 fu = eu + (uc - eu) * 0.02f;
                        const f32 fv = ev + (vc - ev) * 0.02f;
                        sv[k] = make_clip_vert(spv[k], fu, fv, 2, 0, byte_off, 1);
                    }
                    push_bucket_tri(d, sv[0], sv[1], sv[2], 0u);
                    ++last_stats_.stitch_tris_drawn;
                }
            }
        }
    }

    // Exact painter's-order pixel-AABB batcher for RG8UI LUT compositing
    last_stats_.candidate_objects += static_cast<u32>(candidates_.size());
    const u64 t_draw_start = SDL_GetTicksNS();
    last_stats_.cull_xform_ms += static_cast<f64>(t_draw_start - t_cull_start) * 1e-6;

    pipeline_.begin_painter_batch(to_pixel_rect(vp), bucket_items_.size());
    for (i32 b = kNumBuckets - 1; b >= 0; --b) {
        for (i32 idx = bucket_heads_[b]; idx >= 0; idx = bucket_items_[idx].next) {
            const auto& item = bucket_items_[idx];
            pipeline_.submit_painter_tri(item.v0, item.v1, item.v2, item.group_id);
        }
    }
    pipeline_.end_painter_batch();
    last_stats_.scene_draw_ms += static_cast<f64>(SDL_GetTicksNS() - t_draw_start) * 1e-6;
}

void GlRaceRenderer::draw_hud_viewport(EngineContext& ctx, std::size_t view_idx, const RectI& vp,
                                       HudScale hud_scale_setting,
                                       const InterpolationState* interp, f64 alpha) {
    const auto& w = ctx.world;
    if (!w.replay.ghost.records.empty()) return;
    if (view_idx >= w.racers.size() || view_idx >= w.cameras.size() || view_idx >= w.physics.size()) {
        return;
    }
    const auto& r = w.racers[view_idx];
    if (r.has_quit_or_finished && w.timing.finish > 120.0) return;

    const i32 S = compute_hud_scale(vp.h, hud_scale_setting);
    const i32 vw = std::max(1, vp.w / S);
    const i32 vh = std::max(1, vp.h / S);
    const i32 tier = select_hud_tier(w.raster, vw, vh);
    const auto sheet = hud_sheet_for_tier(w.raster, tier);
    if (sheet.empty() || w.raster.panel_lookup.size() < 65536) return;
    const auto& h = rd_hud_layouts[tier];
    const auto* coords = h.coordinates;

    const std::size_t slot_idx = std::min<std::size_t>(view_idx, 1);
    const std::size_t buf_size = static_cast<std::size_t>(vw) * vh;
    const RectI hud_dst = {vp.x, vp.y, vw * S, vh * S};

    gfx::Renderer2D renderer;
    u32 local_seed = w.ai_random;
    const auto bounds = rd_hud_bounds(0, 0, vw, vh, w.cameras[view_idx].height_offset,
                                      ctx.platform.race_paused, &local_seed);

    const auto& inst = w.instruments[tier];
    const i32 gear = static_cast<i32>(r.gear_frame);
    const auto* font_atlas = (artwork_enabled_ && menus_) ? menus_->font_atlas() : nullptr;
    const u64 font_gen = font_atlas ? font_atlas->font_override_generation() : 0u;
    bool has_hud_pos_font = font_atlas && font_atlas->has_hud_font_override(0);
    bool has_hud_speed_font = font_atlas && font_atlas->has_hud_font_override(1);
    bool has_hud_yellow_font = font_atlas && font_atlas->has_hud_font_override(2);

    auto hud_text_size = [&](i32 font_id, std::string_view str, i32& out_w, i32& out_h) {
        out_w = label_width(ctx.fonts, str, font_id);
        out_h = (font_id >= 0 && static_cast<std::size_t>(font_id) < ctx.fonts.fonts.size())
                    ? ctx.fonts.fonts[static_cast<std::size_t>(font_id)].height
                    : 12;
        if (out_h <= 0) out_h = 12;
    };

    // Pass A: Background HUD layer (readout labels, readout text, speedometer dial, gear).
    // Compute readouts and sprite overrides unconditionally so RGBA quads emit even on cache hits.
    const RdHudTimes times{r.completed_laps, r.current_standing_rank, r.has_quit_or_finished,
                           r.finish_position, r.race_time_snapshot, r.lap_elapsed,
                           {r.splits[0], r.splits[1], r.splits[2]}};
    RdHudReadout draws[8]{};
    const i32 readout_count = rd_hud_readouts(
        draws, &times, tier, bounds.left, bounds.top, bounds.bottom, w.settings.game_mode,
        static_cast<i32>(w.racers.size()), w.replay.opponent_pose() != nullptr,
        w.pursuit.remaining, w.timing.countdown);

    std::array<GLuint, 3> tex_label{
        artwork("hud.label.lap"),
        artwork("hud.label.time"),
        artwork("hud.label.pos"),
    };
    GLuint tex_dial = artwork("hud.dial");
    GLuint tex_gear = (gear >= 0 && gear <= 8) ? indexed_artwork("hud.gear.", gear) : 0;

    u32 bg_art_mask = 0;
    for (i32 i = 0; i < 3; ++i) {
        if (tex_label[i]) bg_art_mask |= (1u << i);
    }
    if (tex_dial) bg_art_mask |= (1u << 3);
    if (tex_gear) bg_art_mask |= (1u << 4);
    if (has_hud_pos_font) bg_art_mask |= (1u << 5);
    if (has_hud_yellow_font) bg_art_mask |= (1u << 6);

    if (bg_art_mask != 0 && !pipeline_.prepare_rgba_layers()) {
        bg_art_mask = 0;
        tex_label = {};
        tex_dial = 0;
        tex_gear = 0;
        has_hud_pos_font = false;
        has_hud_yellow_font = false;
    }

    std::vector<ui::MenuSprite> bg_back_sprites;
    std::vector<ui::MenuSprite> bg_text_sprites;
    std::array<bool, 8> bg_text_overridden{};
    if (bg_art_mask != 0) {
        std::size_t bg_text_slot = 0;
        for (i32 i = 0; i < readout_count; ++i) {
            const auto& d = draws[i];
            if (d.handle < 3) {
                if (tex_label[d.handle]) {
                    const i32* rect = h.rectangles + d.handle * 4;
                    bg_back_sprites.push_back({tex_label[d.handle], static_cast<f32>(d.x),
                                               static_cast<f32>(d.y), static_cast<f32>(rect[2]),
                                               static_cast<f32>(rect[3]), 0});
                }
            } else {
                const bool is_pos = (d.handle >= 23);
                if ((is_pos && has_hud_pos_font) || (!is_pos && has_hud_yellow_font)) {
                    i32 tw = 0, th = 0;
                    hud_text_size(inst[is_pos ? 1 : 0], d.label, tw, th);
                    if (tw > 0 && th > 0 && bg_text_slot < 7) {
                        if (const GLuint t = hud_text_texture(slot_idx, bg_text_slot++,
                                                              is_pos ? 0 : 2, d.label, tw, th,
                                                              std::max(S, 2))) {
                            bg_text_sprites.push_back({t, static_cast<f32>(d.x),
                                                       static_cast<f32>(d.y), static_cast<f32>(tw),
                                                       static_cast<f32>(th), 0});
                            bg_text_overridden[i] = true;
                        }
                    }
                }
            }
        }
        if (tex_dial) {
            const i32* rect = h.rectangles + 3 * 4;
            bg_back_sprites.push_back({tex_dial, static_cast<f32>(bounds.dial_right + coords[5]),
                                       static_cast<f32>(bounds.dial_bottom + coords[6]),
                                       static_cast<f32>(rect[2]), static_cast<f32>(rect[3]), 0});
        }
        if (tex_gear && gear >= 0 && gear <= 8) {
            const i32* rect = h.rectangles + (4 + gear) * 4;
            bg_back_sprites.push_back({tex_gear, static_cast<f32>(bounds.right + coords[3]),
                                       static_cast<f32>(bounds.bottom + coords[4]),
                                       static_cast<f32>(rect[2]), static_cast<f32>(rect[3]), 0});
        }
    }

    const HudBgCacheKey bg_key{
        true,
        w.track.index,
        sheet.data(),
        vw,
        vh,
        tier,
        ctx.platform.race_paused != 0,
        w.cameras[view_idx].height_offset,
        w.ai_random,
        r.completed_laps,
        r.current_standing_rank,
        r.has_quit_or_finished != 0,
        r.finish_position,
        r.race_time_snapshot,
        r.lap_elapsed,
        {r.splits[0], r.splits[1], r.splits[2]},
        w.settings.game_mode,
        static_cast<i32>(w.racers.size()),
        w.replay.opponent_pose() != nullptr,
        w.pursuit.remaining,
        w.timing.countdown,
        gear,
        bg_art_mask,
        (has_hud_pos_font || has_hud_yellow_font) ? font_gen : 0u,
    };

    if (!(bg_key == hud_bg_keys_[slot_idx]) || hud_bg_tex_[slot_idx].w != vw ||
        hud_bg_tex_[slot_idx].h != vh) {
        hud_bg_.assign(buf_size, 0);
        if (!renderer.configure(hud_bg_.data(), vw, vw, vh, 8) || !renderer.set_clip(0, 0, vw, vh)) {
            return;
        }
        renderer.set_render_lookup(id_lut_.data());

        for (i32 i = 0; i < readout_count; ++i) {
            const auto& d = draws[i];
            if (d.handle < 3) {
                if (!tex_label[d.handle]) {
                    blit_hud_rect(vw, vh, hud_bg_, sheet, h, d.handle, d.x, d.y);
                }
            } else if (!bg_text_overridden[i]) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, d.label,
                                   inst[d.handle >= 23 ? 1 : 0], d.x, d.y, 0);
            }
        }

        if (!tex_dial) {
            blit_hud_rect(vw, vh, hud_bg_, sheet, h, 3, bounds.dial_right + coords[5],
                          bounds.dial_bottom + coords[6]);
        }
        if (gear >= 0 && gear <= 8 && !tex_gear) {
            blit_hud_rect(vw, vh, hud_bg_, tier == 2 ? w.raster.wide_gears : sheet, h, 4 + gear,
                          bounds.right + coords[3], bounds.bottom + coords[4]);
        }
        pipeline_.upload_overlay_slot(hud_bg_tex_[slot_idx], hud_bg_, vw, vh);
        hud_bg_keys_[slot_idx] = bg_key;
    }
    if (!bg_back_sprites.empty()) defer_indexed_sprites(hud_dst, vw, vh, bg_back_sprites, &vp);
    pipeline_.draw_overlay_slot(to_pixel_rect(hud_dst), hud_bg_tex_[slot_idx], 3);
    if (!bg_text_sprites.empty()) defer_indexed_sprites(hud_dst, vw, vh, bg_text_sprites, &vp);

    // Vector speedometer needle & turbo bar rendered directly at native viewport resolution
    pipeline_.set_viewport_top_down(to_pixel_rect(vp), true);
    direct_verts_.clear();
    auto push_hud_tri = [&](f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, u8 pal_idx) {
        const f32 c = static_cast<f32>(pal_idx);
        auto vtx = [&](f32 px, f32 py) -> SceneVertex {
            return {
                (px * S / static_cast<f32>(vp.w)) * 2.0f - 1.0f,
                1.0f - (py * S / static_cast<f32>(vp.h)) * 2.0f,
                0.0f,
                1.0f,
                0.0f,
                c,
                0,
                0,
                0,
                2,
            };
        };
        direct_verts_.push_back(vtx(x0, y0));
        direct_verts_.push_back(vtx(x1, y1));
        direct_verts_.push_back(vtx(x2, y2));
    };

    // Compute needle triangle directly from current/interpolated angle without double-stepping
    const f64 local_angle = (interp && interp->ready())
                                ? interp->interpolated_needle(view_idx, alpha)
                                : r.needle_angle;
    const f64 angle = std::min(local_angle, 270.0);
    constexpr f64 kDegToRad = 0.017453292519943334;
    const f64 cx = static_cast<f64>(bounds.dial_right + coords[9]);
    const f64 cy = static_cast<f64>(bounds.dial_bottom + coords[10]);
    const f64 r1 = static_cast<f64>(coords[11]);
    const f64 r2 = static_cast<f64>(coords[12]);
    const f64 a1 = (angle + 180.0) * kDegToRad;
    const f64 a2 = (angle + 90.0) * kDegToRad;
    const f64 a3 = angle * kDegToRad;
    const u8 needle_col = w.raster.panel_lookup[196u << 8];
    push_hud_tri(static_cast<f32>(static_cast<i32>(std::cos(a1) * r1 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a1) * r1 + cy)),
                 static_cast<f32>(static_cast<i32>(std::cos(a2) * r2 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a2) * r2 + cy)),
                 static_cast<f32>(static_cast<i32>(std::cos(a3) * r1 + cx)),
                 static_cast<f32>(static_cast<i32>(std::sin(a3) * r1 + cy)), needle_col);

    u32 bar_packets[24]{};
    rd_hud_bar(bar_packets, coords, tier, bounds.right, bounds.bottom, r.turbo_charge);
    for (int i = 0; i < 2; ++i) {
        const u32* pkt = bar_packets + 12 * i;
        const u8 bar_col = w.raster.panel_lookup[(pkt[10] & 255u) << 8];
        push_hud_tri(static_cast<i32>(pkt[1]) / 256.0f, static_cast<i32>(pkt[2]) / 256.0f,
                     static_cast<i32>(pkt[4]) / 256.0f, static_cast<i32>(pkt[5]) / 256.0f,
                     static_cast<i32>(pkt[7]) / 256.0f, static_cast<i32>(pkt[8]) / 256.0f,
                     bar_col);
    }
    pipeline_.draw_scene_batch(direct_verts_, false);
    direct_verts_.clear();

    // Pass C: Foreground HUD layer (dial hub, speed readout, boost bezel, turbo icon,
    // warning signs, pursue overlay, start lights, podium banner).
    RdProgressDraw pdraws[18]{};
    i32 pcount = 0;
    if (w.settings.game_mode == 3 && w.raster.result_sprites && w.racers.size() <= 8) {
        RdProgressCar cars[8]{};
        for (std::size_t i = 0; i < w.racers.size(); ++i) {
            const auto& car = w.racers[i];
            cars[i] = {static_cast<i32>(w.players[i].car_model_id), car.road_section_index,
                       car.current_standing_rank, car.has_quit_or_finished, car.finish_position,
                       car.elimination_frame};
        }
        pcount = rd_progress_draw(&w.raster.progress, cars, static_cast<i32>(w.racers.size()),
                                  static_cast<i32>(view_idx), 0, 0, tier,
                                  static_cast<i32>(w.track.splines.size()), w.timing.elapsed,
                                  pdraws);
    }

    RdFinishDraw finish{};
    if (w.raster.result_sprites) {
        RdFinishHud local_fh = w.finish_hud;
        u32 local_seed_fg = local_seed;
        finish = rd_finish_draw(&local_fh, static_cast<i32>(view_idx), w.settings.game_mode,
                                static_cast<i32>(w.racers.size()), r.finish_position,
                                r.has_quit_or_finished, w.timing.finish, 0, vw, bounds.top,
                                bounds.bottom, &local_seed_fg);
    }

    GLuint tex_hub = artwork("hud.dial_hub");
    GLuint tex_bezel = artwork("hud.boost_bezel");
    GLuint tex_turbo =
        (r.turbo_icon == 0 || r.turbo_icon == 1) ? indexed_artwork("hud.turbo_icon.", r.turbo_icon)
                                                 : 0;
    const bool has_sign = (r.sign_tile >= 0 && r.sign_tile < 16 && tier >= 0 && tier < 3 &&
                           !w.raster.signs[tier].empty());
    GLuint tex_sign = has_sign ? indexed_artwork("hud.sign.", r.sign_tile) : 0;
    const bool has_start = (r.start_panel >= 0 && r.start_panel < 4 && !w.raster.normal_panel.empty());
    GLuint tex_start = has_start ? indexed_artwork("hud.start_light.", r.start_panel) : 0;
    GLuint tex_podium = (w.raster.result_sprites && finish.place >= 1 && finish.place <= 3)
                            ? indexed_artwork("hud.podium_banner.", finish.place - 1)
                            : 0;

    const auto speed_str = RacerState::speed_text(w.physics[view_idx].speed);
    i32 speed_tw = 0, speed_th = 0;
    GLuint tex_speed = 0;
    if (has_hud_speed_font) {
        hud_text_size(inst[2], speed_str, speed_tw, speed_th);
        if (speed_tw > 0 && speed_th > 0) {
            tex_speed =
                hud_text_texture(slot_idx, 7, 1, speed_str, speed_tw, speed_th, std::max(S, 2));
        }
    }

    struct PursueOverride {
        GLuint tex = 0;
        f32 w = 0.0f;
        f32 h = 0.0f;
        bool back = false;
    };
    std::array<PursueOverride, 18> p_ov{};
    u64 fg_art_mask = 0;
    if (tex_hub) fg_art_mask |= (1ull << 0);
    if (tex_bezel) fg_art_mask |= (1ull << 1);
    if (tex_turbo) fg_art_mask |= (1ull << 2);
    if (tex_sign) fg_art_mask |= (1ull << 3);
    if (tex_start) fg_art_mask |= (1ull << 4);
    if (tex_podium) fg_art_mask |= (1ull << 5);
    if (tex_speed) fg_art_mask |= (1ull << 6);

    if (pcount > 0) {
        const GLuint tex_bar = artwork("hud.pursue.bar");
        const GLuint tex_leader = artwork("hud.pursue.leader");
        for (i32 i = 0; i < pcount; ++i) {
            const u32 sp = pdraws[i].sprite;
            if (sp == w.raster.progress.short_bar && tex_bar) {
                p_ov[i] = {tex_bar, 7.0f, 120.0f, true};
                fg_art_mask |= (1ull << (8 + i));
            } else if (sp == w.raster.progress.tall_bar && tex_bar) {
                p_ov[i] = {tex_bar, 7.0f, 300.0f, true};
                fg_art_mask |= (1ull << (8 + i));
            } else if (sp == w.raster.progress.leader && tex_leader) {
                p_ov[i] = {tex_leader, 17.0f, 12.0f, false};
                fg_art_mask |= (1ull << (8 + i));
            } else {
                for (i32 c = 0; c < 12; ++c) {
                    if (sp == w.raster.progress.cars[c]) {
                        if (const GLuint tc = indexed_artwork("hud.pursue.car.", c)) {
                            p_ov[i] = {tc, 12.0f, 17.0f, false};
                            fg_art_mask |= (1ull << (8 + i));
                        }
                        break;
                    }
                }
            }
        }
    }

    if (fg_art_mask != 0 && !pipeline_.prepare_rgba_layers()) {
        fg_art_mask = 0;
        tex_hub = tex_bezel = tex_turbo = tex_sign = tex_start = tex_podium = tex_speed = 0;
        p_ov = {};
        has_hud_speed_font = false;
    }

    std::vector<ui::MenuSprite> fg_back_sprites;
    std::vector<ui::MenuSprite> fg_front_sprites;
    if (fg_art_mask != 0) {
        if (tex_hub) {
            const i32* rect = h.rectangles + 26 * 4;
            fg_back_sprites.push_back({tex_hub, static_cast<f32>(bounds.dial_right + coords[7]),
                                       static_cast<f32>(bounds.dial_bottom + coords[8]),
                                       static_cast<f32>(rect[2]), static_cast<f32>(rect[3]), 0});
        }
        if (tex_bezel) {
            const i32* rect = h.rectangles + 27 * 4;
            fg_back_sprites.push_back({tex_bezel, static_cast<f32>(bounds.right + coords[13]),
                                       static_cast<f32>(bounds.bottom + coords[14]),
                                       static_cast<f32>(rect[2]), static_cast<f32>(rect[3]), 0});
        }
        if (tex_turbo) {
            const i32* rect = h.rectangles + (28 + r.turbo_icon) * 4;
            fg_back_sprites.push_back({tex_turbo, static_cast<f32>(bounds.right + coords[15]),
                                       static_cast<f32>(bounds.bottom + coords[16]),
                                       static_cast<f32>(rect[2]), static_cast<f32>(rect[3]), 0});
        }
        for (i32 i = 0; i < pcount; ++i) {
            if (!p_ov[i].tex) continue;
            ui::MenuSprite sp{p_ov[i].tex, static_cast<f32>(pdraws[i].x) / 256.0f,
                              static_cast<f32>(pdraws[i].y) / 256.0f, p_ov[i].w, p_ov[i].h, 0};
            if (p_ov[i].back) fg_back_sprites.push_back(sp);
            else fg_front_sprites.push_back(sp);
        }
        if (tex_sign) {
            const i32* srect = h.rectangles + 136;
            fg_front_sprites.push_back({tex_sign, static_cast<f32>(vw / 2 - srect[2] / 2),
                                        static_cast<f32>(bounds.top + coords[27]),
                                        static_cast<f32>(srect[2]), static_cast<f32>(srect[3]), 0});
        }
        if (tex_start) {
            const i32* srect = h.rectangles + 132;
            fg_front_sprites.push_back({tex_start, static_cast<f32>(vw / 2 - coords[24] / 2),
                                        static_cast<f32>(bounds.top + coords[25]),
                                        static_cast<f32>(srect[2]), static_cast<f32>(srect[3]), 0});
        }
        if (tex_podium) {
            const f32 sc = finish.scale ? finish.scale : 1.0f;
            fg_front_sprites.push_back({tex_podium,
                                        static_cast<f32>(finish.x) / 256.0f - 44.0f * sc,
                                        static_cast<f32>(finish.y) / 256.0f - 42.0f * sc,
                                        89.0f * sc, 84.0f * sc, 0});
        }
        if (tex_speed) {
            fg_front_sprites.push_back({tex_speed, static_cast<f32>(vw + h.text[6]),
                                        static_cast<f32>(vh + h.text[7]),
                                        static_cast<f32>(speed_tw), static_cast<f32>(speed_th), 0});
        }
    }

    // Notices span both HUDs and are composed after the two foregrounds.
    const HudFgCacheKey fg_key{
        true,
        w.track.index,
        sheet.data(),
        vw,
        vh,
        tier,
        ctx.platform.race_paused != 0,
        w.cameras[view_idx].height_offset,
        w.ai_random,
        w.physics[view_idx].speed,
        r.turbo_icon,
        r.sign_tile,
        r.start_panel,
        w.settings.game_mode,
        static_cast<i32>(w.racers.size()),
        r.finish_position,
        r.has_quit_or_finished != 0,
        w.timing.finish,
        (w.settings.game_mode == 3) ? w.timing.elapsed : 0.0,
        fg_art_mask,
        has_hud_speed_font ? font_gen : 0u,
    };

    if (!(fg_key == hud_fg_keys_[slot_idx]) || hud_fg_tex_[slot_idx].w != vw ||
        hud_fg_tex_[slot_idx].h != vh) {
        hud_fg_.assign(buf_size, 0);
        if (!renderer.configure(hud_fg_.data(), vw, vw, vh, 8) || !renderer.set_clip(0, 0, vw, vh)) {
            return;
        }
        renderer.set_render_lookup(id_lut_.data());

        if (!tex_hub) {
            blit_hud_rect(vw, vh, hud_fg_, sheet, h, 26, bounds.dial_right + coords[7],
                          bounds.dial_bottom + coords[8]);
        }
        if (!tex_speed) {
            draw_text_readonly(ctx.fonts, ctx.sprites, renderer, speed_str, inst[2],
                               vw + h.text[6], vh + h.text[7], 0);
        }
        if (!tex_bezel) {
            blit_hud_rect(vw, vh, hud_fg_, sheet, h, 27, bounds.right + coords[13],
                          bounds.bottom + coords[14]);
        }
        if ((r.turbo_icon == 0 || r.turbo_icon == 1) && !tex_turbo) {
            blit_hud_rect(vw, vh, hud_fg_, sheet, h, 28 + r.turbo_icon, bounds.right + coords[15],
                          bounds.bottom + coords[16]);
        }
        if (has_sign && !tex_sign) {
            const i32* srect = h.rectangles + 136;
            blit_identity(vw, vh, hud_fg_, w.raster.signs[tier], h.sign_pitch,
                          srect[0] + (r.sign_tile % 4) * srect[2],
                          srect[1] + (r.sign_tile / 4) * srect[3], srect[2], srect[3],
                          vw / 2 - srect[2] / 2, bounds.top + coords[27]);
        }

        for (i32 i = 0; i < pcount; ++i) {
            if (!p_ov[i].tex) {
                renderer.draw_sprite(*w.raster.result_sprites, pdraws[i].sprite,
                                     {pdraws[i].x, pdraws[i].y});
            }
        }

        if (has_start && !tex_start) {
            const i32* srect = h.rectangles + 132;
            blit_identity(vw, vh, hud_fg_, w.raster.normal_panel, rd_hud_layouts[1].pitch, srect[0],
                          srect[1] + r.start_panel * srect[3], srect[2], srect[3],
                          vw / 2 - coords[24] / 2, bounds.top + coords[25]);
        }

        if (w.raster.result_sprites && finish.place >= 1 && finish.place <= 3 && !tex_podium) {
            const gfx::SpriteTransform tf{finish.scale, 0.0f};
            renderer.draw_sprite(*w.raster.result_sprites,
                                 w.raster.finish_panels[finish.place - 1], {finish.x, finish.y},
                                 finish.scale ? &tf : nullptr);
        }

        pipeline_.upload_overlay_slot(hud_fg_tex_[slot_idx], hud_fg_, vw, vh);
        hud_fg_keys_[slot_idx] = fg_key;
    }
    if (!fg_back_sprites.empty()) defer_indexed_sprites(hud_dst, vw, vh, fg_back_sprites, &vp);
    pipeline_.draw_overlay_slot(to_pixel_rect(hud_dst), hud_fg_tex_[slot_idx], 3);
    if (!fg_front_sprites.empty()) defer_indexed_sprites(hud_dst, vw, vh, fg_front_sprites, &vp);
}

void GlRaceRenderer::draw_notices(EngineContext& ctx, const EnhancedViewportLayout& layout,
                                   HudScale scale) {
    const auto& w = ctx.world;
    if (!w.replay.ghost.records.empty() ||
        std::none_of(w.notifications.begin(), w.notifications.end(),
                     [](const auto& n) { return n.active == 1; })) return;

    // Race_DrawNotifications uses one coordinate system for both players and
    // global messages. Player 0 occupies the right half in split screen.
    const auto& canvas = layout.canvas;
    const i32 s = compute_hud_scale(canvas.h, scale);
    const i32 width = std::max(1, canvas.w / s);
    const i32 height = std::max(1, canvas.h / s);
    const i32 font = select_hud_tier(w.raster, layout.views[0].w / s, height) ? 7 : 6;
    RdNoticeView views[2]{};
    for (i32 v = 0; v < layout.view_count; ++v) {
        const auto& vp = layout.views[v];
        views[v] = {(vp.x - canvas.x) / s, (vp.x + vp.w - canvas.x) / s, height};
    }
    RdRaceTextPosition pos[5]{};
    rd_notice_draw(w.notifications.data(), views, width, font, pos);
    i32 top = height;
    for (const auto& p : pos) {
        if (p.visible) top = std::min(top, std::max(0, p.y));
    }
    if (top == height) return;

    // Upload only the strip occupied by visible text. Moving an unchanged
    // notice between players must not reuse a cached HUD from the old target.
    const i32 rows = height - top;
    overlay_scratch_.assign(static_cast<std::size_t>(width) * rows, 0);
    gfx::Renderer2D renderer;
    if (!renderer.configure(overlay_scratch_.data(), width, width, rows, 8)) return;
    renderer.set_render_lookup(id_lut_.data());
    for (std::size_t i = 0; i < w.notifications.size(); ++i) {
        const auto& n = w.notifications[i];
        const i32 target = n.target_player;
        if (!pos[i].visible || target < -1 || target >= layout.view_count) continue;
        const i32 left = target < 0 ? 0 : views[target].left;
        const i32 right = target < 0 ? width : views[target].right;
        if (!renderer.set_clip(left, 0, right, rows)) continue;
        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, n.text, ctx.fonts.system_fonts[font],
                           pos[i].x, pos[i].y - top, 1);
    }
    const RectI dst{canvas.x, canvas.y + top * s, width * s, rows * s};
    pipeline_.draw_overlay_buffer(to_pixel_rect(dst), misc_overlay_tex_, overlay_scratch_,
                                  width, rows, 3);
}

void GlRaceRenderer::defer_indexed_sprites(const RectI& dst, i32 logical_w, i32 logical_h,
                                           std::span<const ui::MenuSprite> sprites,
                                           const RectI* clip_override) {
    if (sprites.empty() || logical_w <= 0 || logical_h <= 0 || dst.w <= 0 || dst.h <= 0) return;
    const f32 sx = static_cast<f32>(dst.w) / static_cast<f32>(logical_w);
    const f32 sy = static_cast<f32>(dst.h) / static_cast<f32>(logical_h);
    const RectI base_clip = clip_override ? *clip_override : dst;
    for (const auto& sp : sprites) {
        if (!sp.texture || sp.w <= 0.0f || sp.h <= 0.0f) continue;
        RectI clip = base_clip;
        if (sp.clip_right > 0) {
            const i32 right_px = dst.x + static_cast<i32>(std::lround(sp.clip_right * sx));
            const i32 new_right = std::min(clip.x + clip.w, right_px);
            clip.w = new_right - clip.x;
        }
        if (clip.w <= 0 || clip.h <= 0) continue;
        const f32 x0 = static_cast<f32>(dst.x) + sp.x * sx;
        const f32 y0 = static_cast<f32>(dst.y) + sp.y * sy;
        const f32 x1 = x0 + sp.w * sx;
        const f32 y1 = y0 + sp.h * sy;
        if (x1 <= static_cast<f32>(clip.x) || x0 >= static_cast<f32>(clip.x + clip.w) ||
            y1 <= static_cast<f32>(clip.y) || y0 >= static_cast<f32>(clip.y + clip.h)) {
            continue;
        }
        pipeline_.defer_rgba_quad(sp.texture, to_pixel_rect(clip), {x0, y0, x1, y0, x1, y1, x0, y1});
    }
}

void GlRaceRenderer::draw_menu_foreground(const EngineContext& ctx, ui::MenuLayers frame,
                                           std::span<u8> pixels, const MenuCaptions* captions,
                                           std::span<const ui::MenuSprite> sprites) {
    const auto& lut = ctx.world.raster.panel_lookup;
    bool has_ink = !pixels.empty();
    if (lut.size() == 65536) {
        has_ink = false;
        for (u8& px : pixels) {
            if (!px) continue;
            px = lut[std::size_t(px) << 8];
            has_ink |= px != 0;
        }
    }
    frame.foreground = [&] {
        if (has_ink)
            menus_->render_indexed_text(pipeline_, pixels, frame.width, frame.height, frame.canvas,
                                        frame.fb_w, frame.fb_h, frame.target_fbo);
        if (!sprites.empty()) menus_->render_premultiplied_sprites(frame, sprites);
        if (captions && !captions->sprites.empty())
            menus_->render_premultiplied_sprites(frame, captions->sprites);
        if (captions && !captions->lines.empty()) menus_->render_text(frame, captions->lines);
    };
    menus_->render_layers(frame);
}

void GlRaceRenderer::draw_results_overlay(EngineContext& ctx, const RectI& canvas,
                                          const ui::MenuLayers* hd, MenuCaptions* captions) {
    using enum ui::UiFontId;
    const auto& w = ctx.world;
    const auto& res = w.results;
    if (!res.page || w.results_fading()) return;

    const u32 lang = std::min(5u, w.settings.language_id);
    const auto labels = rd_board_text(lang, res.page, w.settings.game_mode,
                                      w.settings.multiplayer_mode,
                                      res.page == 5 && w.qualified(), w.last_track());

    const auto& atlas = ctx.menu_graphics.panel_tiles;
    auto measure = [&](std::string_view text) { return label_width(ctx.fonts, text, w.hud_fonts[4]); };
    auto present = [&](std::span<u8> image, i32 width, i32 height,
                       std::span<const ui::MenuBandGroup> groups = {},
                       std::span<const ui::MenuSprite> sprites = {}) {
        const auto dst = fit_rect_centered(canvas, width, height);
        if (hd) {
            auto frame = *hd;
            frame.canvas = to_pixel_rect(dst);
            frame.width = width;
            frame.height = height;
            frame.groups = groups;
            draw_menu_foreground(ctx, frame, image, captions, sprites);
        } else {
            pipeline_.draw_overlay_buffer(to_pixel_rect(dst), misc_overlay_tex_, image, width, height, 3);
            if (!sprites.empty()) defer_indexed_sprites(dst, width, height, sprites);
            if (captions) {
                captions->dst = dst;
                captions->width = width;
                captions->height = height;
            }
        }
    };
    // Result cells are independent tile batches. The source sheet has a different
    // stride and row spacing from the final board assembled by rd_results_blit.
    auto panel = [&](i32 x, i32 y, i32 width, i32 dst_x, i32 dst_y,
                     bool draw_bitmap) -> ui::MenuBandRow {
        if (draw_bitmap) {
            const gfx::MenuPanel tile{x, 0, width, y, 0};
            gfx::draw_menu_panels(menu_scratch_, 320, atlas, {&tile, 1});
        }
        return {dst_x, 0, width, dst_y, false};
    };
    auto title = [&](i32 dx, i32 dy, bool draw_bitmap) {
        const i32 width = measure(labels.title);
        const i32 x = 147 - width / 2;
        if (captions) captions->lines.push_back({dx + 160, dy + 13, lft_red_lite, labels.title, true});
        return panel(x, 1, width, dx + x, dy + 1, draw_bitmap);
    };
    if (res.page == 8) {
        const i32 sh = ctx.primary_surface.height > 0 ? ctx.primary_surface.height : 200;
        if (w.raster.result_layer.size() < static_cast<std::size_t>(320) * sh) return;
        const auto layer = std::span(w.raster.result_layer).first(320 * sh);
        if (w.racers.size() < 2) {
            if (!hd && !captions) {
                pipeline_.draw_overlay_buffer(to_pixel_rect(fit_rect_centered(canvas, 320, sh)),
                                              misc_overlay_tex_, layer, 320, sh, 3);
            }
            return;
        }
        const int top = w.championship_place(1) < w.championship_place(0) ? 1 : 0;
        const i32 tier = w.settings.difficulty_tier;
        std::array<GLuint, 2> trophy_tex{};
        std::array<GLuint, 2> badge_tex{};
        bool has_override = false;
        for (int i : {0, 1}) {
            const int driver = i ? 1 - top : top;
            const int rank = w.championship_place(driver) - 1;
            if (rank >= 0 && rank < 3) trophy_tex[i] = trophy_artwork(tier, rank);
            if (rank >= 0 && rank < 6) badge_tex[i] = indexed_artwork("ui.rank_badge.", rank);
            has_override |= (trophy_tex[i] != 0 || badge_tex[i] != 0);
        }
        if (has_override && !hd && !pipeline_.prepare_rgba_layers()) {
            trophy_tex = {};
            badge_tex = {};
            has_override = false;
        }
        if (!hd && !captions && !has_override) {
            pipeline_.draw_overlay_buffer(to_pixel_rect(fit_rect_centered(canvas, 320, sh)),
                                          misc_overlay_tex_, layer, 320, sh, 3);
            return;
        }
        const bool rebuild_text = !captions && has_override;
        const bool draw_bitmap_panels = !hd || (!captions && !has_override);
        menu_scratch_.assign(layer.size(), 0);
        const bool high = ctx.primary_surface.width != 320;
        gfx::Renderer2D renderer;
        const bool can_sprites = (captions || has_override) && menu_sprite_layer(renderer, ctx, menu_scratch_);
        std::array<ui::MenuBandRow, 5> rows{};
        rows[0] = title(0, 0, draw_bitmap_panels);
        // Match the localized width of the two split-screen championship totals.
        constexpr const char* units[] = {" PTS", " PUNKT.", " PTS", " PTS", " PObNG", " POINTS"};
        std::vector<ui::MenuSprite> trophy_sprites;
        std::vector<ui::MenuSprite> badge_sprites;
        bool has_indexed_badge_after_rgba_trophy = false;
        for (int i : {0, 1}) {
            const int driver = i ? 1 - top : top;
            const int rank = w.championship_place(driver) - 1;
            if (trophy_tex[i] != 0 && rank >= 0 && rank < 6 && badge_tex[i] == 0)
                has_indexed_badge_after_rgba_trophy = true;
        }
        gfx::Renderer2D badge_renderer;
        if (has_indexed_badge_after_rgba_trophy) {
            badge_scratch_.assign(layer.size(), 0);
            has_indexed_badge_after_rgba_trophy = menu_sprite_layer(badge_renderer, ctx, badge_scratch_);
        }
        if (rebuild_text && can_sprites) {
            const i32 tw = measure(labels.title);
            draw_text_readonly(ctx.fonts, ctx.sprites, renderer, labels.title, w.hud_fonts[4],
                               160 - tw / 2, 13, 0);
        }
        for (int i : {0, 1}) {
            const int driver = i ? 1 - top : top;
            const auto points = std::to_string(res.scores[driver] + w.points(driver)) + units[lang];
            const int mid = sh / 2 + (i ? sh / 8 : -sh / 8);
            const int y = mid + (i ? 7 : -23);
            const int width = measure(points);
            rows[1 + i * 2] = panel(100, y, 45, 100, y, draw_bitmap_panels);
            rows[2 + i * 2] = panel(175, y, width, 175, y, draw_bitmap_panels);
            if (captions && std::size_t(driver) < w.players.size()) {
                captions->lines.push_back({135, y + 12, lft_red_lite,
                                           initials(w.players[driver].driver_name), true});
                captions->lines.push_back({188 + width / 2, y + 12, lft_red_lite, points, true});
            } else if (rebuild_text && can_sprites && std::size_t(driver) < w.players.size()) {
                const auto name = initials(w.players[driver].driver_name);
                const i32 nw = measure(name);
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, name, w.hud_fonts[4],
                                   100 + 13 + 45 / 2 - nw / 2, y + 12, 0);
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, points, w.hud_fonts[4],
                                   175 + 13, y + 12, 0);
            }
        }
        if (rebuild_text && hd) strip_band_fill(menu_scratch_, 0xFD);
        if (can_sprites) {
            const auto tm = trophy_metrics(tier);
            const f32 tscale = high ? 1.0f : 0.5f;
            for (int i : {0, 1}) {
                const int driver = i ? 1 - top : top;
                const int rank = w.championship_place(driver) - 1;
                const int mid = sh / 2 + (i ? sh / 8 : -sh / 8);
                const int y = mid + (i ? 7 : -23);
                const auto& art = *w.raster.result_sprites;
                if (rank >= 0 && rank < 3) {
                    const f32 ty = static_cast<f32>(mid + (i ? 25 : -13));
                    if (trophy_tex[i]) {
                        trophy_sprites.push_back({trophy_tex[i],
                                                  40.0f - static_cast<f32>(tm.origin_x) * tscale,
                                                  ty - static_cast<f32>(tm.origin_y) * tscale,
                                                  static_cast<f32>(tm.width) * tscale,
                                                  static_cast<f32>(tm.height) * tscale, 0});
                    } else {
                        const gfx::SpriteTransform scale{tscale, 0};
                        renderer.draw_sprite(art, w.raster.trophies[rank],
                                             {40 * 256, static_cast<i32>(ty) * 256}, &scale);
                    }
                }
                if (rank >= 0 && rank < 6) {
                    if (badge_tex[i]) {
                        badge_sprites.push_back({badge_tex[i], 70.0f, static_cast<f32>(y + 8),
                                                 29.0f, 24.0f, 0});
                    } else if (has_indexed_badge_after_rgba_trophy) {
                        badge_renderer.draw_sprite(art, w.raster.badges[rank],
                                                   {70 * 256, (y + 8) * 256});
                    } else {
                        renderer.draw_sprite(art, w.raster.badges[rank], {70 * 256, (y + 8) * 256});
                    }
                }
            }
        }
        if (!captions && !has_override) keep_foreground(menu_scratch_, layer);
        else if (captions && labels.prompt)
            captions->lines.push_back({160, sh - (high ? 16 : 10), high ? lft_small : lft_mini,
                                       labels.prompt, true});
        const ui::MenuBandGroup group{rows};
        if (!has_indexed_badge_after_rgba_trophy) {
            std::vector<ui::MenuSprite> all_sprites = std::move(trophy_sprites);
            all_sprites.insert(all_sprites.end(), badge_sprites.begin(), badge_sprites.end());
            present(menu_scratch_, 320, sh, {&group, 1}, all_sprites);
        } else {
            const auto dst = fit_rect_centered(canvas, 320, sh);
            if (hd) {
                auto frame = *hd;
                frame.canvas = to_pixel_rect(dst);
                frame.width = 320;
                frame.height = sh;
                frame.groups = {&group, 1};
                const auto& lut = ctx.world.raster.panel_lookup;
                auto shade_layer = [&](std::span<u8> buf) {
                    bool ink = !buf.empty();
                    if (lut.size() == 65536) {
                        ink = false;
                        for (u8& px : buf) {
                            if (!px) continue;
                            px = lut[std::size_t(px) << 8];
                            ink |= px != 0;
                        }
                    }
                    return ink;
                };
                const bool base_ink = shade_layer(menu_scratch_);
                const bool badge_ink = shade_layer(badge_scratch_);
                frame.foreground = [&] {
                    if (base_ink)
                        menus_->render_indexed_text(pipeline_, menu_scratch_, 320, sh, frame.canvas,
                                                    frame.fb_w, frame.fb_h, frame.target_fbo);
                    if (!trophy_sprites.empty())
                        menus_->render_premultiplied_sprites(frame, trophy_sprites);
                    if (badge_ink)
                        menus_->render_indexed_text(pipeline_, badge_scratch_, 320, sh, frame.canvas,
                                                    frame.fb_w, frame.fb_h, frame.target_fbo);
                    if (!badge_sprites.empty())
                        menus_->render_premultiplied_sprites(frame, badge_sprites);
                    if (captions && !captions->lines.empty()) menus_->render_text(frame, captions->lines);
                };
                menus_->render_layers(frame);
            } else {
                pipeline_.draw_overlay_buffer(to_pixel_rect(dst), misc_overlay_tex_, menu_scratch_,
                                              320, sh, 3);
                defer_indexed_sprites(dst, 320, sh, trophy_sprites);
                pipeline_.draw_overlay_buffer(to_pixel_rect(dst), misc_overlay_tex_, badge_scratch_,
                                              320, sh, 3);
                defer_indexed_sprites(dst, 320, sh, badge_sprites);
                if (captions) {
                    captions->dst = dst;
                    captions->width = 320;
                    captions->height = sh;
                }
            }
        }
        return;
    }

    if (res.page == 7 && res.award_tier >= 0) {
        overlay_scratch_.assign(640 * 480, 0);
        gfx::Renderer2D renderer;
        if (renderer.configure(overlay_scratch_.data(), 640, 640, 480, 8) &&
            renderer.set_clip(0, 0, 640, 480)) {
            renderer.set_render_lookup(id_lut_.data());
            const i32 place = w.championship_place(0);
            std::vector<ui::MenuSprite> sprites;
            if (place >= 1 && place <= 3) {
                GLuint trophy_tex = trophy_artwork(res.award_tier, place - 1);
                if (trophy_tex && !hd && !pipeline_.prepare_rgba_layers()) trophy_tex = 0;
                if (trophy_tex) {
                    const auto tm = trophy_metrics(res.award_tier);
                    sprites.push_back({trophy_tex, static_cast<f32>(320 - 108 - tm.origin_x),
                                       static_cast<f32>(192 - tm.origin_y),
                                       static_cast<f32>(tm.width), static_cast<f32>(tm.height), 0});
                } else if (w.raster.result_sprites) {
                    renderer.draw_sprite(*w.raster.result_sprites, w.raster.trophies[place - 1],
                                         {(320 - 108) * 256, static_cast<i32>(480 * 102.4)});
                }
            }
            for (const auto& l : w.award_lines(640, 480)) {
                if (captions)
                    captions->lines.push_back({l.x < 0 ? 320 : l.x, l.y, lft_small, l.text, l.x < 0});
                else
                    draw_text_readonly(ctx.fonts, ctx.sprites, renderer, l.text, w.hud_fonts[l.slot],
                                       l.x < 0 ? 320 : l.x, l.y, l.x < 0 ? 1 : 0);
            }
            const i32 font = w.hud_fonts[8];
            const std::string_view prompt = labels.prompt ? labels.prompt : "";
            if (!prompt.empty()) {
                if (captions)
                    captions->lines.push_back({320, 460, lft_small, labels.prompt, true});
                else
                    draw_text_readonly(ctx.fonts, ctx.sprites, renderer, prompt, font, 320, 460, 1);
            }
            present(overlay_scratch_, 640, 480, {}, sprites);
        }
        return;
    }

    if (res.page == 7 && !w.qualified()) {
        const i32 credits = ctx.game.championship_credits;
        if (credits <= 0 && res.exit == RaceWorldState::Results::none && !w.timing.trial_limit) {
            overlay_scratch_.assign(320 * 200, 0);
            gfx::Renderer2D renderer;
            if (w.raster.result_sprites &&
                renderer.configure(overlay_scratch_.data(), 320, 320, 200, 8) &&
                renderer.set_clip(0, 0, 320, 200)) {
                renderer.set_render_lookup(id_lut_.data());
                const i32 y =
                    static_cast<i32>((std::sin(res.reject_phase) * 200.0 * 0.6 - 51.0) * 256.0);
                GLuint go_tex = artwork("ui.game_over");
                if (go_tex && !hd && !pipeline_.prepare_rgba_layers()) go_tex = 0;
                std::vector<ui::MenuSprite> sprites;
                if (go_tex) {
                    sprites.push_back({go_tex, 84.0f, static_cast<f32>(y) / 256.0f, 153.0f, 50.0f, 0});
                } else {
                    renderer.draw_sprite(*w.raster.result_sprites, w.raster.game_over,
                                         {(160 - 76) * 256, y});
                }
                present(overlay_scratch_, 320, 200, {}, sprites);
            }
        } else if (ctx.menu_graphics.panel_layer.size() >= 320 * 200) {
            const auto slice =
                std::span<const u8>(ctx.menu_graphics.panel_layer).subspan(30 * 320, 140 * 320);
            GLuint credit_tex = credits > 0 ? artwork("ui.credit_icon") : 0;
            if (credit_tex && !hd && !pipeline_.prepare_rgba_layers()) credit_tex = 0;
            if (!hd && !captions && !credit_tex) {
                pipeline_.draw_overlay_buffer(to_pixel_rect(fit_rect_centered(canvas, 320, 140)),
                                              misc_overlay_tex_, slice, 320, 140, 3);
                return;
            }
            // The core exposes this dialog only as a finished tile layer.
            constexpr const char* reason[6][2] = {
                {"SORRY, YOU MUST REACH THIRD", "PLACE OR BETTER TO PROCEED."},
                {"SIE MhSSEN MINDESTENS DEN DRITTEN", "PLATZ ERREICHEN UM WEITERZUKOMMEN."},
                {"CI DISPIACE, DEVI ARRIVARE ALMENO", "TERZO PER POTER CONTINUARE."},
                {"LO SIENTO, DEBES OBTENER LA TERCERA", "PLAZA O UNA MEJOR PARA CONTINUAR"},
                {"TYVbRR, DU MaSTE Na TREDJE PLATS", "ELLER BbTTRE FcR ATT Fa FORTSbTTA"},
                {"DESOLE, VOUS DEVEZ ARRIVER AU", "MOINS TROISIEME POUR CONTINUER"}};
            constexpr const char* choices[6][2] = {
                {"RETRY", "QUIT"},       {"NOCHMAL", "BEENDEN"},     {"RIPROVA", "ESCI"},
                {"REINTENTAR", "SALIR"}, {"NYTT FcRScK", "AVSLUTA"}, {"REESSAYER", "QUITTER"}};
            std::array<gfx::MenuPanel, 2> tiles{};
            std::array<ui::MenuBandRow, 2> rows{};
            for (int i : {0, 1}) {
                const int width = measure(choices[lang][i]);
                tiles[i] = {50, i, width, 50, 0};
                rows[i] = {50, i, width, 50, false};
                if (captions) {
                    captions->lines.push_back({160, 10 + 15 * i, lft_small, reason[lang][i], true});
                    captions->lines.push_back({64, 62 + 19 * i,
                                               i == res.selection ? lft_red_lite : lft_red_dark,
                                               choices[lang][i]});
                }
            }
            menu_scratch_.assign(slice.size(), 0);
            const bool draw_bitmap_panels = !hd || (!captions && !credit_tex);
            if (draw_bitmap_panels) gfx::draw_menu_panels(menu_scratch_, 320, atlas, tiles);
            std::vector<ui::MenuSprite> sprites;
            if (!captions && !credit_tex) {
                keep_foreground(menu_scratch_, slice);
            } else {
                gfx::Renderer2D renderer;
                const bool can_draw = menu_sprite_layer(renderer, ctx, menu_scratch_);
                if (!captions && can_draw) {
                    for (int i : {0, 1}) {
                        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, choices[lang][i],
                                           w.hud_fonts[i == res.selection ? 4 : 3], 64,
                                           62 + 19 * i, 0);
                    }
                    if (hd) strip_band_fill(menu_scratch_, 0xFD);
                    for (int i : {0, 1}) {
                        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, reason[lang][i],
                                           w.hud_fonts[8], 160, 10 + 15 * i, 1);
                    }
                }
                if (credit_tex) {
                    for (int i = 0; i < credits; ++i) {
                        sprites.push_back({credit_tex, static_cast<f32>(tiles[0].width + 90 + 25 * i),
                                           58.0f, 28.0f, 25.0f, 0});
                    }
                } else if (can_draw) {
                    for (int i = 0; i < credits; ++i)
                        renderer.draw_sprite(*w.raster.result_sprites, w.raster.credit,
                                             {(tiles[0].width + 90 + 25 * i) * 256, 58 * 256});
                }
            }
            const ui::MenuBandGroup group{rows};
            present(menu_scratch_, 320, 140, {&group, 1}, sprites);
        }
        return;
    }

    if (!res.visible || w.raster.result_layer.size() < 320 * 480) return;
    const bool points = (res.page != 1), total = (res.page == 5);
    const bool pursue = (w.settings.game_mode == 3);
    const auto& ghost = w.replay.opponent;
    const bool rival = (w.racers.size() == 1 && !ghost.records.empty());

    // Match each occupied rank to its driver once. Championship scores are
    // indexed by sorted rank, while track points and times belong to drivers.
    std::array<int, 6> drivers{};
    if (w.racers.size() > drivers.size()) return;
    RdBoardTotals totals{};
    if (total) {
        std::array<i32, 6> places{};
        for (std::size_t i = 0; i < w.racers.size(); ++i) places[i] = w.racers[i].finish_position;
        rd_board_totals(&totals, int(w.racers.size()), places.data(), res.scores.data());
    }
    unsigned row_mask = 0;
    for (std::size_t i = 0; i < w.racers.size(); ++i) {
        const auto& r = w.racers[i];
        if (!r.has_quit_or_finished || r.finish_position <= 0 || r.finish_position > 6) continue;
        int rank = r.finish_position - 1;
        if (rival && !total) {
            rank = ghost.centiseconds * 0.01 <= r.race_time_snapshot;
            drivers[1 - rank] = -1; // Ghost replay.
            row_mask |= 1u << (1 - rank);
        }
        drivers[rank] = total ? totals.ranked_players[rank] : int(i);
        row_mask |= 1u << rank;
    }
    if (rival) row_mask &= rd_ghost_rows(ghost.centiseconds, w.timing.seconds);

    const i32 position = pursue ? 5 - res.revealed : res.revealed;
    std::array<GLuint, 6> row_badge_tex{};
    std::array<GLuint, 6> row_car_tex{};
    bool has_board_override = false;
    if (res.page <= 5 && res.reveal_width >= 0 && res.reveal_width <= 319) {
        for (int i = 0; i < 6; ++i) {
            if (!(row_mask & (1u << i))) continue;
            const bool partial = i == position;
            const bool complete = pursue ? i > position : i < position;
            if (!complete && !(partial && res.reveal_width > 0)) continue;
            row_badge_tex[i] = indexed_artwork("ui.rank_badge.", i);
            const int driver = drivers[i];
            const bool replay = driver == -1;
            if (replay || (std::size_t(driver) < w.players.size() &&
                           std::size_t(driver) < w.racers.size())) {
                const int car = replay ? 11 : w.players[driver].car_model_id;
                if (car >= 0 && car < 12) row_car_tex[i] = indexed_artwork("ui.lobby_car.", car);
            }
            has_board_override |= (row_badge_tex[i] != 0 || row_car_tex[i] != 0);
        }
        if (has_board_override && !hd && !pipeline_.prepare_rgba_layers()) {
            row_badge_tex = {};
            row_car_tex = {};
            has_board_override = false;
        }
    }

    const u8* layer = w.raster.result_layer.data();
    std::array<ui::MenuBandRow, 13> rows{}; // Title plus six names and six scores.
    std::array<ui::MenuBandGroup, 7> groups{};
    std::size_t used = 0;
    std::vector<ui::MenuSprite> board_sprites;
    if ((hd || captions || has_board_override) && res.page <= 5 && res.reveal_width >= 0 &&
        res.reveal_width <= 319) {
        const bool rebuild_text = !captions && has_board_override;
        const bool draw_bitmap_panels = !hd || (!captions && !has_board_override);
        menu_scratch_.assign(320 * 480, 0);
        gfx::Renderer2D renderer;
        const bool can_sprites = (captions || has_board_override) &&
                                 menu_sprite_layer(renderer, ctx, menu_scratch_);
        rows[0] = title(160, -8, draw_bitmap_panels);
        if (captions && labels.prompt)
            captions->lines.push_back({320, 464, lft_small, labels.prompt, true});
        if (rebuild_text && can_sprites) {
            draw_text_readonly(ctx.fonts, ctx.sprites, renderer, labels.title, w.hud_fonts[4],
                               160, 13, 1);
        }
        groups[0] = {{rows.data(), 1}};
        used = 1;
        const auto layout = rd_board_layout(points, pursue);
        for (int i = 0; i < 6; ++i) {
            if (!(row_mask & (1u << i))) continue;
            const bool partial = i == position;
            const bool complete = pursue ? i > position : i < position;
            if (!complete && !(partial && res.reveal_width > 0)) continue;
            const int y = 40 + i * 60;
            const int dst_y = 61 + i * 40; // Source y=33 maps to y=54 in the 640x480 board.
            auto* row = rows.data() + 1 + i * 2;
            row[0] = panel(layout.name_x, y, layout.name_width, 160 + layout.name_x, dst_y,
                           draw_bitmap_panels);
            if (layout.score_width) {
                row[1] = panel(layout.score_x, y, layout.score_width, 160 + layout.score_x, dst_y,
                               draw_bitmap_panels);
            }
            const int clip = partial ? 160 + res.reveal_width : 0;
            groups[used++] = {{row, layout.score_width ? 2u : 1u}, clip};
            if (!captions && !has_board_override) continue;
            const int driver = drivers[i];
            const bool replay = driver == -1;
            if (!replay && (std::size_t(driver) >= w.players.size() ||
                            std::size_t(driver) >= w.racers.size())) continue;
            const auto name = replay ? initials(ghost.name) : initials(w.players[driver].driver_name);
            const int name_x = pursue ? 173 : points ? 147 : 113;
            if (captions) {
                captions->lines.push_back({160 + name_x, dst_y + 12, lft_red_lite, name, true, clip});
            } else if (rebuild_text && can_sprites) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, name, w.hud_fonts[4],
                                   name_x, y + 12, 1);
            }
            if (!pursue) {
                std::string value;
                if (replay) value = RacerState::clock_text(ghost.centiseconds * .01);
                else if (total) value = std::to_string(totals.score_work[i + 1]);
                else if (points) value = std::to_string(w.points(driver));
                else value = RacerState::clock_text(w.racers[driver].race_time_snapshot);
                const int val_x = points ? 207 : 206;
                if (captions) {
                    captions->lines.push_back({160 + val_x, dst_y + 12, lft_red_lite, value, true, clip});
                } else if (rebuild_text && can_sprites) {
                    draw_text_readonly(ctx.fonts, ctx.sprites, renderer, value, w.hud_fonts[4],
                                       val_x, y + 12, 1);
                }
            }
        }
        if (rebuild_text && hd) strip_band_fill(menu_scratch_, 0xFD);
        if (rebuild_text && can_sprites && labels.prompt && *labels.prompt) {
            draw_text_readonly(ctx.fonts, ctx.sprites, renderer, labels.prompt, w.hud_fonts[7],
                               160, 412, 1);
            if (renderer.configure(menu_scratch_.data(), 640, 640, 240, 8) &&
                renderer.set_clip(0, 0, 640, 240)) {
                draw_text_readonly(ctx.fonts, ctx.sprites, renderer, labels.prompt, w.hud_fonts[8],
                                   320, 211, 1);
                renderer.configure(menu_scratch_.data(), 320, 320, 480, 8);
                renderer.set_clip(0, 0, 320, 480);
            }
        }
        if (can_sprites) {
            for (int i = 0; i < 6; ++i) {
                if (!(row_mask & (1u << i))) continue;
                const bool partial = i == position;
                const bool complete = pursue ? i > position : i < position;
                if (!complete && !(partial && res.reveal_width > 0)) continue;
                const int y = 40 + i * 60;
                const int dst_y = 61 + i * 40;
                const int clip = partial ? 160 + res.reveal_width : 0;
                if (row_badge_tex[i]) {
                    board_sprites.push_back({row_badge_tex[i], static_cast<f32>(160 + layout.badge),
                                             static_cast<f32>(dst_y + 8), 29.0f, 24.0f, clip});
                } else {
                    renderer.draw_sprite(*w.raster.result_sprites, w.raster.badges[i],
                                         {layout.badge * 256, (y + 8) * 256});
                }
                const int driver = drivers[i];
                const bool replay = driver == -1;
                if (!replay && (std::size_t(driver) >= w.players.size() ||
                                std::size_t(driver) >= w.racers.size())) continue;
                const int car = replay ? 11 : w.players[driver].car_model_id;
                if (car >= 0 && car < 12) {
                    const int left = pursue ? 59 : points ? 34 : 1;
                    const int right = pursue ? 211 : points ? 235 : 269;
                    const int cx = (i % 2) ? right : left;
                    if (row_car_tex[i]) {
                        board_sprites.push_back({row_car_tex[i], static_cast<f32>(160 + cx),
                                                 static_cast<f32>(dst_y - 3), 51.0f, 44.0f, clip});
                    } else {
                        renderer.draw_sprite(*w.raster.result_sprites, w.raster.result_cars[car],
                                             {cx * 256, (y - 3) * 256});
                    }
                }
            }
        }
        if (!captions && !has_board_override) keep_foreground(menu_scratch_, w.raster.result_layer);
        layer = menu_scratch_.data();
    }
    overlay_scratch_.assign(640 * 480, 0);
    rd_results_blit(layer, overlay_scratch_.data(), id_lut_.data(), 640, 480, res.page,
                    w.settings.game_mode, row_mask, position, res.reveal_width);
    present(overlay_scratch_, 640, 480, std::span(groups).first(used), board_sprites);
}

void GlRaceRenderer::draw_corners_overlay(EngineContext& ctx, const RectI& canvas,
                                          HudScale hud_scale_setting) {
    if (!corners_cached_) {
        gfx::Renderer2D renderer;
        for (int i = 0; i < 4; ++i) {
            overlay_scratch_.assign(20 * 20, 0);
            if (!renderer.configure(overlay_scratch_.data(), 20, 20, 20, 8) ||
                !renderer.set_clip(0, 0, 20, 20)) {
                continue;
            }
            renderer.set_render_lookup(id_lut_.data());
            renderer.draw_sprite(ctx.sprites, ctx.menu_graphics.corners[i], {0, 0});
            pipeline_.upload_overlay_slot(corner_tex_[i], overlay_scratch_, 20, 20);
        }
        corners_cached_ = true;
    }
    const i32 S = compute_hud_scale(canvas.h, hud_scale_setting);
    const i32 sz = 20 * S;
    for (int i = 0; i < 4; ++i) {
        const RectI dst = {
            (i & 1) ? (canvas.x + canvas.w - sz) : canvas.x,
            (i & 2) ? (canvas.y + canvas.h - sz) : canvas.y,
            sz,
            sz,
        };
        pipeline_.draw_overlay_slot(to_pixel_rect(dst), corner_tex_[i], 3);
    }
}

void GlRaceRenderer::draw_pause_overlay(EngineContext& ctx, const RectI& canvas,
                                        const ui::MenuLayers* hd, MenuCaptions* captions) {
    if (!ctx.platform.race_paused) return;
    const auto& scratch = ctx.world.pause.scratch;
    if (scratch.size() < PAUSE_BYTES) return;
    const u8* layer = scratch.data() + PAUSE_OFFSET;

    i32 top_row = 100, bot_row = -1;
    for (i32 y = 0; y < 100; ++y) {
        const u8* row = layer + y * 320;
        for (i32 x = 0; x < 320; ++x) {
            if (row[x] != 0) {
                if (y < top_row) top_row = y;
                bot_row = y;
                break;
            }
        }
    }
    if (bot_row < top_row) {
        top_row = 0;
        bot_row = 99;
    }
    const i32 h = bot_row - top_row + 1;
    const i32 scale = std::clamp(std::min(canvas.w / 360, canvas.h / 220), 1, 6);
    const i32 dw = 320 * scale;
    const i32 dh = h * scale;
    const RectI dst = {canvas.x + (canvas.w - dw) / 2, canvas.y + (canvas.h - dh) / 2, dw, dh};
    const GLuint credit_tex = artwork("ui.credit_icon");
    std::vector<ui::MenuSprite> pause_sprites;
    const RectI full = {dst.x, dst.y - top_row * scale, dw, 100 * scale};
    if (hd || captions || credit_tex != 0) {
        // The same read-only layout adapter as Engine::draw_pause handles the six
        // languages, confirmations, disabled entries, CD track value and credits.
        const auto& w = ctx.world;
        const auto& surface = ctx.primary_surface;
        auto fonts = std::cref(ctx.fonts);
        auto measure = [](void* user, const char* text, int slot) {
            const auto& f = static_cast<decltype(fonts)*>(user)->get();
            return label_width(f, text, f.system_fonts[slot]);
        };
        PauseInput input{surface.width, surface.height, int(std::min(5u, w.settings.language_id)),
                         w.settings.game_mode, w.settings.multiplayer_mode, w.timing.trial_ticks,
                         ctx.game.is_attract_demo_mode, w.results.page, ctx.game.championship_credits,
                         w.pause.selection, w.pause.prompt, w.settings.cd_track_mode, ctx.cd.race_track,
                         &fonts, measure};
        PauseLayout layout{};
        menu_scratch_.resize(PAUSE_BYTES);
        if (!rd_pause_layout(&input, &layout, menu_scratch_.data())) return;
        const bool replace_credit =
            credit_tex != 0 && layout.icons_used > 0 && (hd != nullptr || pipeline_.prepare_rgba_layers());
        if (hd || captions || replace_credit) {
            auto mask = std::span(menu_scratch_).subspan(PAUSE_OFFSET);
            std::array<gfx::MenuPanel, 5> tiles{};
            std::array<ui::MenuBandRow, 5> rows{};
            for (int i = 0; i < layout.panels_used; ++i) {
                const auto& p = layout.panels[i];
                tiles[i] = {p.x, p.cell, p.width, p.offset, p.alternate};
                rows[i] = {p.x, p.cell, p.width, p.offset, bool(p.alternate)};
            }
            const auto panels = std::span(tiles).first(layout.panels_used);
            const auto& atlas = ctx.menu_graphics.panel_tiles;
            const bool draw_bitmap_panels = !hd || (!captions && !replace_credit);
            if (draw_bitmap_panels) {
                gfx::draw_menu_panels(mask, 320, atlas, panels.first(layout.first_batch));
                gfx::draw_menu_panels(mask, 320, atlas, panels.subspan(layout.first_batch));
            }
            if (captions) {
                using enum ui::UiFontId;
                constexpr ui::UiFontId slots[] = {lft_red_dark, lft_red_lite, lft_blue_dark,
                                                   lft_blue_lite, lft_red_grey};
                for (int i = 0; i < layout.labels_used; ++i) {
                    const auto& l = layout.labels[i];
                    captions->lines.push_back({l.x, l.y, slots[l.font], l.text, l.alignment == 1});
                }
                if (!replace_credit) {
                    gfx::Renderer2D renderer;
                    if (layout.icons_used && menu_sprite_layer(renderer, ctx, mask)) {
                        for (int i = 0; i < layout.icons_used; ++i) {
                            const auto& icon = layout.icons[i];
                            renderer.draw_sprite(*w.raster.result_sprites, w.raster.credit, {icon.x, icon.y});
                        }
                    }
                }
            } else if (replace_credit) {
                gfx::Renderer2D renderer;
                if (menu_sprite_layer(renderer, ctx, mask)) {
                    for (int i = 0; i < layout.labels_used; ++i) {
                        const auto& l = layout.labels[i];
                        if (l.font == 2 || l.font == 3) continue;
                        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, l.text,
                                           ctx.fonts.system_fonts[l.font], l.x, l.y, l.alignment);
                    }
                    if (hd) strip_band_fill(mask, 0xFD);
                    for (int i = 0; i < layout.labels_used; ++i) {
                        const auto& l = layout.labels[i];
                        if (l.font != 2 && l.font != 3) continue;
                        draw_text_readonly(ctx.fonts, ctx.sprites, renderer, l.text,
                                           ctx.fonts.system_fonts[l.font], l.x, l.y, l.alignment);
                    }
                    if (hd) strip_band_fill(mask, 0xBC);
                }
            } else {
                keep_foreground(mask, {layer, mask.size()});
            }
            if (replace_credit) {
                for (int i = 0; i < layout.icons_used; ++i) {
                    const auto& icon = layout.icons[i];
                    pause_sprites.push_back({credit_tex, static_cast<f32>(icon.x) / 256.0f,
                                             static_cast<f32>(icon.y) / 256.0f, 28.0f, 25.0f, 0});
                }
            }
            if (hd) {
                const ui::MenuBandGroup group{std::span(rows).first(layout.panels_used)};
                auto frame = *hd;
                frame.canvas = to_pixel_rect(full);
                frame.width = 320;
                frame.height = 100;
                frame.groups = {&group, 1};
                draw_menu_foreground(ctx, frame, mask, captions, pause_sprites);
                return;
            }
            if (captions) {
                captions->dst = full;
                captions->width = 320;
                captions->height = 100;
                // Pause can cover a live Results board. Defer its bitmap panels too
                // in that case, so the board labels cannot print over them.
                if (w.results.page) {
                    captions->foreground = mask;
                    captions->sprites = std::move(pause_sprites);
                    return;
                }
            }
            layer = mask.data();
        }
    }
    pipeline_.draw_overlay_buffer(to_pixel_rect(dst), misc_overlay_tex_,
                                  std::span<const u8>(layer + top_row * 320, h * 320), 320, h, 3);
    if (!pause_sprites.empty()) defer_indexed_sprites(full, 320, 100, pause_sprites, &dst);
}

void GlRaceRenderer::render_race(EngineContext& ctx, int fb_w, int fb_h, const EnhancedConfig& cfg,
                                 const InterpolationState* interp, f64 alpha,
                                 const RaceRenderTarget& target) {
    if (!pipeline_.gl() || fb_w <= 0 || fb_h <= 0) return;

    const u64 t_render_start = SDL_GetTicksNS();
    last_stats_ = RaceRenderStats{};
    pipeline_.reset_counters();

    const auto& w = ctx.world;
    const bool split = (w.settings.game_splitscreen != 0) && !w.timing.merged_view &&
                       w.racers.size() >= 2 && w.cameras.size() >= 2;
    const auto layout = compute_viewport_layout(fb_w, fb_h, cfg, split);

    if (!pipeline_.begin_frame(layout.render_w, layout.render_h)) return;
    last_stats_.render_w = pipeline_.width();
    last_stats_.render_h = pipeline_.height();
    last_stats_.view_count = layout.view_count;
    last_stats_.hud_scale = compute_hud_scale(layout.canvas.h, cfg.hud_scale);
    last_stats_.scale_x = layout.scale_x;
    last_stats_.scale_y = layout.scale_y;
    last_stats_.depth_bias = layout.depth_bias;
    last_stats_.seam_radius =
        (cfg.repair_track_seams && layout.view_count > 0 && layout.views[0].h > 0)
            ? std::clamp<i32>(static_cast<i32>(std::lround(layout.views[0].h / 240.0)), 2, 8)
            : 0;
    last_stats_.stitch_enabled = cfg.repair_track_seams;
    if (cfg.repair_track_seams) {
        seam_stitcher_.ensure_built(ctx);
        last_stats_.stitch_tris_cached = static_cast<u32>(seam_stitcher_.triangles().size());
    }

    const u64 t_sync_start = SDL_GetTicksNS();
    const bool use_3dfx = target.glide.effects_enabled && ensure_tfx_race_textures(ctx);
    last_frame_3dfx_ = use_3dfx;
    const auto& active_sheets = use_3dfx ? tfx_race_textures_ : ctx.lisa.textures;
    pipeline_.sync_sheets(active_sheets);
    pipeline_.sync_palette(ctx.primary_surface.palette);
    const auto& r = w.raster;
    pipeline_.sync_luts({r.table, r.shade, r.transparency, r.panel_lookup});
    pipeline_.set_glide_state({use_3dfx, target.glide.bilinear_filter});
    if (cfg.hd_textures && artwork_enabled_ && shared_textures_ && !shared_textures_->empty()) {
        std::array<f32, 3> env_scale{1.0f, 1.0f, 1.0f};
        std::array<f32, 3> env_bias{0.0f, 0.0f, 0.0f};
        if (shared_textures_->build_race_bindings(ctx, active_sheets, pipeline_, hd_page_bindings_,
                                                  env_scale, env_bias, use_3dfx)) {
            pipeline_.set_hd_pages(hd_page_bindings_, env_scale, env_bias);
        }
    }
    last_stats_.sync_ms = static_cast<f64>(SDL_GetTicksNS() - t_sync_start) * 1e-6;

    for (i32 v = 0; v < layout.view_count; ++v) {
        const RectI& vp = layout.views[v];
        pipeline_.set_viewport_top_down(to_pixel_rect(vp), true);
        render_scene_viewport(ctx, static_cast<std::size_t>(v), vp, layout.scale_x, layout.scale_y,
                              layout.depth_bias, interp, alpha, cfg.repair_track_seams, use_3dfx,
                              v == 0 ? target.camera_override : nullptr);
    }

    // Seal enclosed 1..R px T-junction cracks across all viewports via zero-blit ping-pong
    if (cfg.repair_track_seams) {
        const u64 t_seam_start = SDL_GetTicksNS();
        std::array<rd::ui::PixelRect, 2> seam_vps{};
        for (i32 v = 0; v < layout.view_count && v < 2; ++v) {
            seam_vps[static_cast<std::size_t>(v)] = to_pixel_rect(layout.views[v]);
        }
        pipeline_.run_seam_seal_pass(
            std::span<const rd::ui::PixelRect>(seam_vps.data(),
                                               static_cast<std::size_t>(std::clamp(layout.view_count, 0, 2))));
        last_stats_.seam_ms += static_cast<f64>(SDL_GetTicksNS() - t_seam_start) * 1e-6;
    }

    if (target.draw_hud) {
        for (i32 v = 0; v < layout.view_count; ++v) {
            const RectI& vp = layout.views[v];
            const u64 t_hud_vp = SDL_GetTicksNS();
            draw_hud_viewport(ctx, static_cast<std::size_t>(v), vp, cfg.hud_scale, interp, alpha);
            last_stats_.hud_overlay_ms += static_cast<f64>(SDL_GetTicksNS() - t_hud_vp) * 1e-6;
        }
    }

    pipeline_.disable_scissor();

    const bool hd_fonts = cfg.use_hd_fonts() && menus_->has_beveled_fonts();
    MenuCaptions results, pause;
    // Keep the core layer order on either side of the indexed resolve. Pause is
    // always on top, including while the countdown iris is still closed.
    auto draw_race_menus = [&](const RectI& canvas, const ui::MenuLayers* hd) {
        const bool use_interp = interp && interp->ready();
        const f64 cd = use_interp ? interp->interpolated_countdown(alpha) : w.timing.countdown;
        const auto box = to_pixel_rect(canvas);
        auto wave = [&](f32 progress) {
            if (hd) {
                auto frame = *hd;
                frame.wave_canvas = box;
                frame.waves = {&progress, 1};
                menus_->render_layers(frame);
            } else {
                pipeline_.draw_wave_overlay(box, progress);
            }
        };
        if (cd >= 0.0 && cd < 100.0) wave(static_cast<f32>(cd));
        const bool fading = w.results_fading();
        if (w.results.page && !fading)
            draw_results_overlay(ctx, canvas, hd, hd_fonts ? &results : nullptr);
        if ((!w.settings.screen_size || w.results.page) &&
            (!w.settings.game_splitscreen || w.timing.merged_view)) {
            if (hd) {
                auto frame = *hd;
                frame.corners = box;
                frame.corner_radius_limit = 20.0f * last_stats_.hud_scale * box.h / layout.canvas.h;
                menus_->render_layers(frame);
            } else {
                draw_corners_overlay(ctx, canvas, cfg.hud_scale);
            }
        }
        if (fading) {
            wave(static_cast<f32>(use_interp ? interp->interpolated_results_fade(alpha)
                                             : w.results.fade));
        }
        draw_pause_overlay(ctx, canvas, hd, hd_fonts ? &pause : nullptr);
    };

    if (target.draw_hud) {
        const u64 t_ov_start = SDL_GetTicksNS();
        draw_notices(ctx, layout, cfg.hud_scale);
        if (!cfg.procedural_chrome) draw_race_menus(layout.canvas, nullptr);
        last_stats_.hud_overlay_ms += static_cast<f64>(SDL_GetTicksNS() - t_ov_start) * 1e-6;
    }

    // Resolve RG8UI palette indices -> RGBA8 target FBO (with black pillarbox/divider)
    const u64 t_res_start = SDL_GetTicksNS();
    rd::ui::GlIndexedPipeline::ResolveParams res{};
    res.dst_w = fb_w;
    res.dst_h = fb_h;
    res.canvas = to_pixel_rect(layout.canvas);
    res.divider_x0 = (layout.view_count == 2 && layout.divider_w > 0) ? layout.divider_x : 0;
    res.divider_x1 =
        (layout.view_count == 2 && layout.divider_w > 0) ? (layout.divider_x + layout.divider_w) : 0;
    res.cover_crop = false;
    res.target_fbo = target.target_fbo;
    res.clear_target = true;
    pipeline_.resolve(res);

    const u64 resolved = SDL_GetTicksNS();
    if (target.draw_hud && (cfg.procedural_chrome || hd_fonts)) {
        ui::MenuLayers frame{.fb_w = fb_w, .fb_h = fb_h, .target_fbo = target.target_fbo,
                             .text_mode = ui::TextMode::race};
        if (cfg.procedural_chrome) {
            draw_race_menus(resolved_canvas(layout, fb_w, fb_h), &frame);
        } else {
            // Bitmap panels and sprites used the indexed palette blend. Map
            // just their captions through the same fit to the final target.
            for (const MenuCaptions* text : {&results, &pause}) {
                if (text->lines.empty() && text->sprites.empty()) continue;
                auto region = layout;
                region.canvas = text->dst;
                frame.canvas = to_pixel_rect(resolved_canvas(region, fb_w, fb_h));
                frame.width = text->width;
                frame.height = text->height;
                if (text->foreground.empty()) {
                    if (!text->sprites.empty())
                        menus_->render_premultiplied_sprites(frame, text->sprites);
                    if (!text->lines.empty()) menus_->render_text(frame, text->lines);
                } else {
                    draw_menu_foreground(ctx, frame, text->foreground, text);
                }
            }
        }
        last_stats_.hud_overlay_ms += static_cast<f64>(SDL_GetTicksNS() - resolved) * 1e-6;
    }
    const u64 t_render_end = SDL_GetTicksNS();
    last_stats_.resolve_ms = static_cast<f64>(resolved - t_res_start) * 1e-6;
    last_stats_.total_ms = static_cast<f64>(t_render_end - t_render_start) * 1e-6;

    const auto& c = pipeline_.counters();
    last_stats_.opaque_tris = c.opaque_tris;
    last_stats_.blend_tris = c.blend_tris;
    last_stats_.draw_calls = c.draw_calls;
    last_stats_.blend_batches = c.blend_batches;
    last_stats_.texture_barriers = c.texture_barriers;
    last_stats_.snapshot_blits = c.snapshot_blits;
    last_stats_.snapshot_mpix = c.snapshot_mpix;
    last_stats_.sheet_uploads = c.sheet_uploads;
    last_stats_.lut_uploads = c.lut_uploads;
    last_stats_.overlay_uploads = c.overlay_uploads;
}

} // namespace rd::enhanced
