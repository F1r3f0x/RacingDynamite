#include <rd/enhanced/hd_in_game_menu_renderer.hpp>

#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include <rd/core/gfx/lisa/lisa_scene.h>
#include <rd/core/gfx/lisa/object_matrix.h>
#include <rd/core/gfx/menu_panel.hpp>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/enhanced/enhanced_proxies.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/lut_blend.hpp>
#include <rd/ui/glide_materials.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <functional>
#include <utility>

namespace rd::enhanced {
namespace {

i32 measure_lft_320(const formats::LftFont* lft, std::string_view text) noexcept {
    if (!lft) return 0;
    i32 width = 0;
    for (char c : text) {
        const unsigned char ch = static_cast<unsigned char>(c);
        if (ch == ' ') {
            width += static_cast<i32>(static_cast<f64>(lft->height) * 0.35);
        } else if (ch >= 33) {
            const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
            if (g.present) {
                width += g.width + 1;
            }
        }
    }
    return width;
}

void blit_lft_string(std::span<u8> dst, i32 dst_w, i32 dst_h, i32 x, i32 y,
                     const formats::LftFont* lft, std::string_view text, bool centered,
                     u8 band_fill = 0) noexcept {
    if (!lft || text.empty() || dst_w <= 0 || dst_h <= 0) return;
    if (dst.size() < static_cast<std::size_t>(dst_w) * static_cast<std::size_t>(dst_h)) return;
    i32 cursor_x = centered ? (x - measure_lft_320(lft, text) / 2) : x;
    for (char c : text) {
        const unsigned char ch = static_cast<unsigned char>(c);
        if (ch == ' ') {
            cursor_x += static_cast<i32>(static_cast<f64>(lft->height) * 0.35);
            continue;
        }
        if (ch < 33) continue;
        const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
        if (!g.present) continue;
        if (g.width > 0 && g.height > 0 &&
            g.pixels.size() >= static_cast<std::size_t>(g.width) * static_cast<std::size_t>(g.height)) {
            for (i32 gy = 0; gy < g.height; ++gy) {
                const i32 dy = y + gy;
                if (dy < 0 || dy >= dst_h) continue;
                const u8* src_row = g.pixels.data() + static_cast<std::size_t>(gy) * g.width;
                u8* dst_row = dst.data() + static_cast<std::size_t>(dy) * dst_w;
                for (i32 gx = 0; gx < g.width; ++gx) {
                    const i32 dx = cursor_x + gx;
                    if (dx < 0 || dx >= dst_w) continue;
                    const u8 px = src_row[gx];
                    if (px != 0 && px != band_fill) dst_row[dx] = px;
                }
            }
        }
        cursor_x += g.width + 1;
    }
}

bool extract_sprite(const gfx::SpriteAtlas& sprites, gfx::SpriteHandleId handle,
                    std::vector<u8>& out, i32& out_w, i32& out_h, f32& out_ox, f32& out_oy,
                    bool metrics_only) {
    const auto* rec = sprites.get_handle(handle);
    if (!rec) return false;
    const auto img = sprites.get_image(rec->image_id);
    if (img.width <= 0 || img.height <= 0) return false;
    out_w = img.width;
    out_h = img.height;
    out_ox = static_cast<f32>(rec->origin_x) / 256.0f;
    out_oy = static_cast<f32>(rec->origin_y) / 256.0f;
    if (metrics_only) return true;
    out.resize(static_cast<std::size_t>(out_w) * static_cast<std::size_t>(out_h));
    if (img.atlas_page) {
        for (i32 y = 0; y < out_h; ++y) {
            const u8* src =
                img.atlas_page + static_cast<std::size_t>(img.atlas_v + y) * 256u + img.atlas_u;
            std::memcpy(out.data() + static_cast<std::size_t>(y) * out_w, src,
                        static_cast<std::size_t>(out_w));
        }
        return true;
    }
    if (img.standalone_pixels.empty() || img.stride < out_w) return false;
    if (img.standalone_pixels.size() <
        static_cast<std::size_t>(out_h - 1) * static_cast<std::size_t>(img.stride) +
            static_cast<std::size_t>(out_w)) {
        return false;
    }
    for (i32 y = 0; y < out_h; ++y) {
        const u8* src =
            img.standalone_pixels.data() + static_cast<std::size_t>(y) * img.stride;
        std::memcpy(out.data() + static_cast<std::size_t>(y) * out_w, src,
                    static_cast<std::size_t>(out_w));
    }
    return true;
}

i32 polygon_vertex_count(u8 op) noexcept {
    switch (op) {
    case 1:
    case 2:
    case 7:
    case 8:
        return 1;
    case 11:
    case 12:
    case 13:
        return 2;
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
        return 3;
    default:
        return 0;
    }
}

} // namespace

HdInGameMenuRenderer::~HdInGameMenuRenderer() {
    shutdown();
}

bool HdInGameMenuRenderer::init(const rd::ui::GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    if (!pipeline_.init(api, error) || !backdrop_.init_gl(api, error) ||
        !band_compositor_.init(pipeline_)) {
        shutdown();
        return false;
    }
    own_artwork_.init(api);
    pipeline_.init_overlay_slot(sprite_slot_);
    pipeline_.init_overlay_slot(text_slot_);

    return true;
}

bool HdInGameMenuRenderer::load_assets(hal::IFileSystem& files, std::string* error) {
    assets_loaded_ = false;
    if (!menu_assets_.load(files, error)) return false;
    std::string bg_err;
    backdrop_.load_assets(files, &bg_err);
    band_compositor_.invalidate_asset_cache();
    assets_loaded_ = true;
    return true;
}

GLuint HdInGameMenuRenderer::artwork(std::string_view id) const noexcept {
    if (!artwork_enabled_) return 0;
    if (const GLuint own = own_artwork_.find(id)) return own;
    return shared_artwork_ ? shared_artwork_->find(id) : 0;
}

GLuint HdInGameMenuRenderer::indexed_artwork(std::string_view prefix, i32 index) const {
    if (!artwork_enabled_) return 0;
    if (const GLuint own = own_artwork_.find_indexed(prefix, index)) return own;
    return shared_artwork_ ? shared_artwork_->find_indexed(prefix, index) : 0;
}

void HdInGameMenuRenderer::set_artwork_enabled(bool enabled) noexcept {
    artwork_enabled_ = enabled;
    band_compositor_.set_logo_texture(artwork("ui.logo"));
}

void HdInGameMenuRenderer::set_artwork_store(const GlArtworkStore* store) noexcept {
    shared_artwork_ = store;
    band_compositor_.set_logo_texture(artwork("ui.logo"));
}

void HdInGameMenuRenderer::set_texture_store(const GlTexturePageStore* store) noexcept {
    shared_textures_ = store;
}

void HdInGameMenuRenderer::set_artwork_override(std::string_view id,
                                               const rd::assets::RgbaImage* image) {
    if (!gl_) return;
    own_artwork_.set(id, image);
    if (id == "ui.logo") band_compositor_.set_logo_texture(artwork(id));
}

void HdInGameMenuRenderer::shutdown() {
    if (gl_) {
        band_compositor_.set_logo_texture(0);
        own_artwork_.shutdown();
        shared_artwork_ = nullptr;
        artwork_enabled_ = true;
        if (loading_overlay_tex_) {
            gl_->DeleteTextures(1, &loading_overlay_tex_);
            loading_overlay_tex_ = 0;
        }
        pipeline_.delete_overlay_slot(text_slot_);
        pipeline_.delete_overlay_slot(sprite_slot_);
        band_compositor_.shutdown(pipeline_);
        backdrop_.shutdown_gl();
        pipeline_.shutdown();
        gl_ = nullptr;
    }
    cached_loading_track_ = -1;
    cached_loading_pic_.clear();
    loading_pixels_.clear();
    loading_rgba_.clear();
    backdrop_.unload_assets();
    menu_assets_.clear();
    assets_loaded_ = false;
    sprite_scratch_.clear();
    text_layer_.clear();
}

bool HdInGameMenuRenderer::can_render_hd(const EngineContext& ctx) noexcept {
    if (ctx.game.menu_state != 1 || ctx.game.in_race != 0 || ctx.intro.elapsed != 0.0) {
        return false;
    }
    if (!ctx.menu_graphics.ready) return false;
    return rd_menu_layers(ctx.menu.active_page, ctx.intro.elapsed) != 0;
}

bool HdInGameMenuRenderer::can_toggle_graphics(const EngineContext& ctx) noexcept {
    return can_render_hd(ctx) && ctx.menu.active_page != 24;
}

void HdInGameMenuRenderer::draw_menu_sprite_mapped(const EngineContext& ctx, const RdMenuSprite& sp,
                                                   const rd::ui::PixelRect& ui_canvas,
                                                   f32 canvas_w, f32 canvas_h, f32 dst_x, f32 dst_y,
                                                   f32 scale_x, f32 scale_y, GLuint replacement) {
    if (!sp.handle) return;
    if (replacement && !pipeline_.prepare_rgba_layers()) replacement = 0;
    i32 sw = 0, sh = 0;
    f32 ox = 0.0f, oy = 0.0f;
    if (!extract_sprite(ctx.sprites, sp.handle, sprite_scratch_, sw, sh, ox, oy, replacement != 0))
        return;

    const f32 sx = static_cast<f32>(ui_canvas.w) / canvas_w;
    const f32 sy = static_cast<f32>(ui_canvas.h) / canvas_h;
    const f32 cx = static_cast<f32>(ui_canvas.x) + dst_x * sx;
    const f32 cy = static_cast<f32>(ui_canvas.y) + dst_y * sy;
    const rd::ui::PixelRect dst{
        static_cast<i32>(std::lround(cx - ox * scale_x * sx)),
        static_cast<i32>(std::lround(cy - oy * scale_y * sy)),
        std::max<i32>(1, static_cast<i32>(std::lround(static_cast<f32>(sw) * scale_x * sx))),
        std::max<i32>(1, static_cast<i32>(std::lround(static_cast<f32>(sh) * scale_y * sy))),
    };
    if (replacement) {
        pipeline_.defer_rgba_layer(replacement, dst);
    } else {
        pipeline_.upload_overlay_slot(sprite_slot_, sprite_scratch_, sw, sh);
        pipeline_.draw_overlay_slot(dst, sprite_slot_, 3);
    }
}

void HdInGameMenuRenderer::draw_raw_sprite_mapped(std::span<const u8> sheet, i32 width, i32 height,
                                                  i32 stride, f32 origin_x, f32 origin_y,
                                                  f32 center_x, f32 center_y, f32 scale_x,
                                                  f32 scale_y, f32 angle, f32 canvas_w,
                                                  f32 canvas_h, const rd::ui::PixelRect& ui_canvas,
                                                  GLuint replacement) {
    if (width <= 0 || height <= 0 || stride < width) return;
    if (sheet.size() < static_cast<std::size_t>(height - 1) * static_cast<std::size_t>(stride) +
                           static_cast<std::size_t>(width)) {
        return;
    }
    const f32 sx = static_cast<f32>(ui_canvas.w) / canvas_w;
    const f32 sy = static_cast<f32>(ui_canvas.h) / canvas_h;
    const f32 cx = static_cast<f32>(ui_canvas.x) + center_x * sx;
    const f32 cy = static_cast<f32>(ui_canvas.y) + center_y * sy;
    const f32 c = std::cos(angle);
    const f32 s = std::sin(angle);
    const f32 lx[4] = {-origin_x * scale_x, (static_cast<f32>(width) - origin_x) * scale_x,
                       (static_cast<f32>(width) - origin_x) * scale_x, -origin_x * scale_x};
    const f32 ly[4] = {-origin_y * scale_y, -origin_y * scale_y,
                       (static_cast<f32>(height) - origin_y) * scale_y,
                       (static_cast<f32>(height) - origin_y) * scale_y};
    std::array<f32, 8> screen_xy{};
    for (int i = 0; i < 4; ++i) {
        const f32 rx = lx[i] * c - ly[i] * s;
        const f32 ry = lx[i] * s + ly[i] * c;
        screen_xy[static_cast<std::size_t>(i * 2)] = cx + rx * sx;
        screen_xy[static_cast<std::size_t>(i * 2 + 1)] = cy + ry * sy;
    }
    if (replacement && pipeline_.prepare_rgba_layers()) {
        pipeline_.defer_rgba_quad(replacement, ui_canvas, screen_xy);
        return;
    }

    if (stride != width) {
        sprite_scratch_.resize(static_cast<std::size_t>(width) * height);
        for (i32 y = 0; y < height; ++y) {
            std::memcpy(sprite_scratch_.data() + static_cast<std::size_t>(y) * width,
                        sheet.data() + static_cast<std::size_t>(y) * stride, width);
        }
        sheet = sprite_scratch_;
    }
    pipeline_.upload_overlay_slot(sprite_slot_, sheet, width, height);
    pipeline_.draw_overlay_quad_transformed(ui_canvas, sprite_slot_, screen_xy, 3);
}

void HdInGameMenuRenderer::render_menu_cars_3d_mapped(const EngineContext& ctx,
                                                      const rd::ui::PixelRect& ui_canvas,
                                                      f64 sx_map, f64 sy_map, f64 x_off, f64 y_off,
                                                      f64 canvas_w, f64 canvas_h) {
    const auto& g = ctx.menu_graphics;
    if (!g.models || g.models->pass_count <= 0) return;
    const auto& models = *g.models;

    const std::span<const u8> menu_tab =
        g.shade.size() >= 65536u ? std::span<const u8>(g.shade) : menu_assets_.menu_tab();
    pipeline_.sync_sheets(models.scene.textures);
    pipeline_.sync_luts({menu_tab, menu_tab, models.transparency, menu_tab});
    pipeline_.set_glide_state({glide_frame_opts_.effects_enabled, glide_frame_opts_.bilinear_filter});
    if (hd_textures_frame_enabled_ && artwork_enabled_ && shared_textures_ &&
        !shared_textures_->empty()) {
        if (shared_textures_->build_menucar_bindings(models.scene.textures, g.palette, pipeline_,
                                                     hd_page_bindings_)) {
            pipeline_.set_hd_pages(hd_page_bindings_);
        } else {
            pipeline_.clear_hd_pages();
        }
    } else {
        pipeline_.clear_hd_pages();
    }

    const i32 sheet_base = pipeline_.sheet_base_byte(0);
    const bool has_sheet = pipeline_.has_sheet(0);

    pipeline_.set_viewport_top_down(ui_canvas, true);

    for (int pass_i = 0; pass_i < models.pass_count; ++pass_i) {
        const RdPreviewCar& pass = models.passes[static_cast<std::size_t>(pass_i)];
        const auto& car = models.car(pass.model);
        if (!car.object || car.object.value >= models.scene.spatial_objects.size()) continue;
        const auto& mesh = models.scene.spatial_objects[car.object.value].binding.mesh;
        if (mesh.empty()) continue;

        i32 dummy_angle = 0;
        f64 cam_y = 0.0, cam_z = 0.0;
        (void)rd_preview_pose(&pass, &dummy_angle, &cam_y, &cam_z);

        gfx::LisaCamera cam = models.scene.camera;
        cam.position[0] = 1000.0;
        cam.position[1] = cam_y;
        cam.position[2] = cam_z;
        rd_camera_orientation(cam.rotation.data(), cam.position.data(), cam.target_position.data(),
                              cam.target_roll);

        const f64 proj_sx =
            (cam.projection_scale_x > 0 ? static_cast<f64>(cam.projection_scale_x) : 220.0) *
            sx_map * (static_cast<f64>(ui_canvas.w) / canvas_w);
        const f64 proj_sy =
            (cam.projection_scale_y > 0 ? static_cast<f64>(cam.projection_scale_y) : 183.333333) *
            sy_map * (static_cast<f64>(ui_canvas.h) / canvas_h);
        const f64 depth_bias = cam.depth_bias > 0 ? static_cast<f64>(cam.depth_bias) : 10.0;
        const CameraBasis basis =
            build_camera_basis(cam, ui_canvas.w, ui_canvas.h, proj_sx, proj_sy, depth_bias);

        const f64 mapped_x = x_off + static_cast<f64>(pass.x) * sx_map;
        const f64 mapped_y = y_off + static_cast<f64>(pass.y) * sy_map;
        const f32 shift_x = static_cast<f32>((mapped_x - canvas_w * 0.5) / (canvas_w * 0.5));
        const f32 shift_y = static_cast<f32>(-(mapped_y - canvas_h * 0.5) / (canvas_h * 0.5));

        BinaryReader reader(mesh);
        u32 vcount = 0, pcount = 0;
        if (!reader.read_u32_le(vcount) || !reader.read_u32_le(pcount) ||
            vcount > reader.remaining() / 12u) {
            continue;
        }

        const std::array<u16, 3> param_u16 = {
            static_cast<u16>(car.parameter[0]),
            static_cast<u16>(car.parameter[1]),
            static_cast<u16>(car.parameter[2]),
        };
        const auto om = build_object_matrix(basis, param_u16, models.scene.sine);
        const auto& vm = basis.view_mat;
        const f64 rx = static_cast<f64>(car.position[0]) - basis.cam_pos[0];
        const f64 ry = static_cast<f64>(car.position[1]) - basis.cam_pos[1];
        const f64 rz = static_cast<f64>(car.position[2]) - basis.cam_pos[2];
        const f64 bx = vm[0] * rx + vm[1] * ry + vm[2] * rz;
        const f64 by = vm[3] * rx + vm[4] * ry + vm[5] * rz;
        const f64 bz = vm[6] * rx + vm[7] * ry + vm[8] * rz;

        proj_verts_.resize(vcount);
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

        bucket_heads_.fill(-1);
        bucket_items_.clear();
        u32 next_gid = 1;

        auto make_vert = [&](const ProjectedVertex& pv, f32 u, f32 v, i32 mode, i32 lut_id,
                             i32 byte_off, i32 flags) -> rd::ui::IndexedVertex {
            const ClipPos cp = to_clip_space(basis, pv);
            return {cp.x + shift_x * cp.w, cp.y + shift_y * cp.w, cp.z, cp.w, u, v, mode, lut_id,
                    byte_off, flags};
        };

        auto push_tri = [&](i32 depth, const rd::ui::IndexedVertex& a,
                            const rd::ui::IndexedVertex& b, const rd::ui::IndexedVertex& c,
                            u32 gid) {
            const i32 bi = std::clamp<i32>(depth, 0, kNumBuckets - 1);
            const i32 idx = static_cast<i32>(bucket_items_.size());
            bucket_items_.push_back({bucket_heads_[static_cast<std::size_t>(bi)], a, b, c, gid});
            bucket_heads_[static_cast<std::size_t>(bi)] = idx;
        };

        for (u32 pi = 0; pi < pcount; ++pi) {
            u32 header = 0;
            if (!reader.read_u32_le(header)) break;
            const u8 op = static_cast<u8>(header);
            const i32 nverts = polygon_vertex_count(op);
            if (nverts == 0) break;

            u32 vi[3]{};
            bool ok = true;
            for (i32 j = 0; j < nverts; ++j) {
                if (!reader.read_u32_le(vi[j]) || vi[j] >= vcount) {
                    ok = false;
                    break;
                }
            }
            if (!ok) break;

            if (op == 1 || op == 2) {
                u32 payload = 0;
                if (!reader.read_u32_le(payload)) break;
            } else if (op == 11 || op == 12 || op == 13) {
                const i32 pw = (op == 13) ? 3 : 1;
                for (i32 j = 0; j < pw; ++j) {
                    u32 dummy = 0;
                    if (!reader.read_u32_le(dummy)) ok = false;
                }
                if (!ok) break;
            } else if (op == 7 || op == 8) {
                for (int j = 0; j < 7; ++j) {
                    u32 dummy = 0;
                    if (!reader.read_u32_le(dummy)) ok = false;
                }
                if (!ok) break;
            } else if (op == 15 || op == 16 || op == 20) {
                u32 payload = 0;
                if (!reader.read_u32_le(payload)) break;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 dsum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (dsum <= basis.min_depth * 3.0 || !is_front_facing(basis, p0, p1, p2)) continue;
                const i32 d = static_cast<i32>(dsum) >> 4;
                const bool blend = (op == 20);
                i32 mode = blend ? 5 : 1;
                i32 lut_id = blend ? 1 : 0;
                f32 u = blend ? static_cast<f32>(payload & 255u) : 0.0f;
                f32 v = blend ? 0.0f : static_cast<f32>(payload & 255u);
                i32 flags = 1;
                if (blend && glide_frame_opts_.effects_enabled) {
                    i32 argb = 0;
                    if (rd::ui::glide_shadow_translucent_color(static_cast<u8>(payload & 255u),
                                                               g.palette, argb)) {
                        mode = 9;
                        lut_id = argb;
                        u = 0.0f;
                        v = 0.0f;
                        flags = 2;
                    }
                }
                const u32 gid = blend ? next_gid++ : 0u;
                push_tri(d, make_vert(p0, u, v, mode, lut_id, 0, flags),
                         make_vert(p1, u, v, mode, lut_id, 0, flags),
                         make_vert(p2, u, v, mode, lut_id, 0, flags), gid);
            } else {
                i32 uv[6]{};
                u32 page_offset = 0;
                for (int j = 0; j < 6; ++j) {
                    if (!reader.read_i32_le(uv[j])) ok = false;
                }
                if (!ok || !reader.read_u32_le(page_offset)) break;
                if (!has_sheet) continue;
                const auto& p0 = proj_verts_[vi[0]];
                const auto& p1 = proj_verts_[vi[1]];
                const auto& p2 = proj_verts_[vi[2]];
                const f64 dsum = p0.depth_lisa + p1.depth_lisa + p2.depth_lisa;
                if (dsum <= basis.min_depth * 3.0 || !is_front_facing(basis, p0, p1, p2)) continue;
                const i32 d = static_cast<i32>(dsum) >> 4;
                const bool opaque = (op == 17 || op == 21);
                const bool cutout = (op == 18 || op == 22);
                const i32 mode = opaque ? 2 : (cutout ? 3 : 4);
                const i32 lut_id = 2; // transparency table
                const i32 byte_off = sheet_base + static_cast<i32>(page_offset);
                const u32 gid = (mode >= 4) ? next_gid++ : 0u;
                push_tri(d, make_vert(p0, uv[0] / 256.0f, uv[1] / 256.0f, mode, lut_id, byte_off, 1),
                         make_vert(p1, uv[2] / 256.0f, uv[3] / 256.0f, mode, lut_id, byte_off, 1),
                         make_vert(p2, uv[4] / 256.0f, uv[5] / 256.0f, mode, lut_id, byte_off, 1),
                         gid);
            }
        }

        if (!bucket_items_.empty()) {
            pipeline_.set_viewport_top_down(ui_canvas, true);
            pipeline_.begin_painter_batch(ui_canvas, bucket_items_.size());
            for (i32 b = kNumBuckets - 1; b >= 0; --b) {
                for (i32 idx = bucket_heads_[static_cast<std::size_t>(b)]; idx >= 0;
                     idx = bucket_items_[static_cast<std::size_t>(idx)].next) {
                    const auto& t = bucket_items_[static_cast<std::size_t>(idx)];
                    pipeline_.submit_painter_tri(t.v0, t.v1, t.v2, t.group_id);
                }
            }
            pipeline_.end_painter_batch();
        }
    }
    pipeline_.disable_scissor();
}

void HdInGameMenuRenderer::draw_track_preview_480(const EngineContext& ctx,
                                                  const rd::ui::PixelRect& ui_canvas) {
    if (!gl_ || !assets_loaded_) return;
    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 slot = m.motion.track ? m.preview_slot : m.selected_item;
    const auto art = rd_menu_image(1, slot);
    if (art.width <= 0 ||
        art.offset + static_cast<std::size_t>(art.stride) * art.height > g.tracks.size()) {
        return;
    }
    const auto req = rd_menu_preview_sprite(g.preview, 1, m.preview_timer());
    const f32 anim_scale = req.transformed ? req.scale : 1.0f;
    if (anim_scale <= 0.001f) return;
    const f32 ang = req.transformed ? req.angle : 0.0f;
    draw_raw_sprite_mapped(std::span<const u8>(g.tracks).subspan(art.offset), art.width, art.height,
                           art.stride, static_cast<f32>(art.origin_x) / 256.0f,
                           static_cast<f32>(art.origin_y) / 256.0f, 370.0f, 194.0f,
                           1.35f * anim_scale, 1.62f * anim_scale, ang, 480.0f, 360.0f, ui_canvas,
                           indexed_artwork("ui.track_card.", slot));
}

void HdInGameMenuRenderer::draw_car_select_480(const EngineContext& ctx,
                                               const rd::ui::PixelRect& ui_canvas,
                                               std::vector<rd::ui::MenuText>* hd_labels) {
    if (!gl_ || !assets_loaded_) return;
    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 page = m.active_page;
    if (page != 16 && page != 17) return;

    const i32 slot_idx = m.motion.car ? m.preview_slot : m.values[page][0];
    const i32 car_id = m.car_map[static_cast<std::size_t>(std::clamp(slot_idx, 0, 10))];
    const auto art = rd_menu_image(0, car_id);
    const auto req = rd_menu_preview_sprite(g.preview, 0, m.preview_timer());
    // The car card shrinks to zero at the midpoint of a selection change.
    const f32 scale = req.transformed ? req.scale : 1.0f;
    if (scale > 0.001f && art.width > 0 &&
        art.offset + static_cast<std::size_t>(art.stride) * art.height <= g.cars.size()) {
        auto card = std::span<const u8>(g.cars).subspan(art.offset, art.stride * art.height);
        constexpr f32 cx = 240.0f, cy = 134.0f;
        const f32 sx = 1.45f * scale, sy = 1.74f * scale;
        const f32 ox = art.origin_x / 256.0f, oy = art.origin_y / 256.0f;
        // Replacement banners carry their own labels and gauges.
        GLuint banner = indexed_artwork("ui.car_banner.", car_id);
        if (banner && !pipeline_.prepare_rgba_layers()) banner = 0;
        if (!banner && hd_labels && art.width == 186 && art.height == 61 && art.stride == art.width) {
            // All eleven BILAR.PIC cards contain these four English labels. Sample
            // the clear column between the text and meters to preserve each row's
            // background color. Only the private copy loses the bitmap lettering.
            constexpr struct {
                const char* label;
                int x, y;
            } stats[] = {{"ACC", 31, 7}, {"TURBO", 16, 18}, {"SPEED", 16, 29}, {"GRIP", 28, 40}};
            constexpr int right = 56, height = 10;
            sprite_scratch_.assign(card.begin(), card.end());
            for (const auto& stat : stats) {
                for (int y = stat.y; y < stat.y + height; ++y) {
                    auto* row = sprite_scratch_.data() + y * art.stride;
                    std::fill(row + stat.x, row + right, row[58]);
                }
                rd::ui::MenuText label{0, 0, rd::ui::UiFontId::lft_red_lite, stat.label};
                // Keep the right edge beside the gauges and center the text in its row.
                const f32 w = (right - stat.x) * rd::ui::kHdMenuFontScale;
                const f32 h = height * rd::ui::kHdMenuFontScale;
                label.fit = {cx + (right - w - ox) * sx, cy + (stat.y + (height - h) * 0.5f - oy) * sy,
                             w * sx, h * sy};
                hd_labels->push_back(std::move(label));
            }
            card = sprite_scratch_;
        }
        draw_raw_sprite_mapped(card, art.width, art.height, art.stride, ox, oy, cx, cy, sx, sy,
                               req.angle, 480.0f, 360.0f, ui_canvas, banner);
    }

    draw_menu_sprite_mapped(ctx, rd_menu_sprite(g.selection, 32, 122), ui_canvas, 480.0f, 360.0f,
                            55.0f, 196.0f, 1.45f, 1.74f, artwork("ui.car_select_frame"));
    render_menu_cars_3d_mapped(ctx, ui_canvas, 1.45, 1.74, 55.0 - 32.0 * 1.45, 196.0 - 122.0 * 1.74,
                               480.0, 360.0);

    // Restore MENU.TAB LUT slots and viewport so subsequent bands/captions/corners composite cleanly.
    const std::span<const u8> menu_tab =
        g.shade.size() >= 65536u ? std::span<const u8>(g.shade) : menu_assets_.menu_tab();
    pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
    pipeline_.disable_scissor();
}

void HdInGameMenuRenderer::draw_lobby_showcase_480(const EngineContext& ctx,
                                                   const rd::ui::PixelRect& ui_canvas,
                                                   std::vector<rd::ui::MenuText>* hd_names) {
    if (!gl_ || !assets_loaded_) return;
    const auto& g = ctx.menu_graphics;
    const auto& settings = ctx.menu.saved_settings();
    const i32 num_r = std::clamp<i32>(settings.num_racers, 0, 8);
    auto is_human = [](i32 t) { return t == 0 || t == 2; };
    int human_count = 0;
    for (i32 i = 0; i < num_r; ++i) {
        if (is_human(settings.driver_types[static_cast<std::size_t>(i)])) ++human_count;
    }

    if (!hd_names) text_layer_.assign(480u * 360u, 0u);
    const auto* small_lft = menu_assets_.lft_font(rd::ui::UiFontId::lft_small);
    bool drew_name = false;
    int slot = 0;
    for (i32 i = 0; i < num_r; ++i) {
        if (!is_human(settings.driver_types[static_cast<std::size_t>(i)])) continue;
        const u32 car = static_cast<u32>(settings.player_car_ids[static_cast<std::size_t>(i)]);
        int lx = 0, ly = 0;
        rd_lobby_position(human_count, slot++, &lx, &ly);
        const f32 x_480 = 240.0f + static_cast<f32>(lx - 160) * 1.45f;
        const f32 y_480 = 184.0f + static_cast<f32>(ly - 105) * 1.74f;
        if (car < g.lobby_cars.size()) {
            draw_menu_sprite_mapped(ctx, rd_menu_sprite(g.lobby_cars[car], lx, ly), ui_canvas,
                                    480.0f, 360.0f, x_480, y_480, 1.45f, 1.74f,
                                    indexed_artwork("ui.lobby_car.", static_cast<i32>(car)));
        }
        const auto& name_arr =
            (i == 0) ? settings.player1_custom_name
                     : settings.driver_names[static_cast<std::size_t>(i - 1)];
        const auto nul = std::find(name_arr.begin(), name_arr.end(), '\0');
        const std::string_view name_sv(name_arr.data(),
                                       static_cast<std::size_t>(nul - name_arr.begin()));
        if (name_sv.empty()) continue;
        const auto x = static_cast<i32>(std::lround(x_480));
        const auto y = static_cast<i32>(std::lround(y_480 + 38.0f));
        if (hd_names) {
            hd_names->push_back({x, y, rd::ui::UiFontId::lft_small, std::string(name_sv), true});
        } else if (small_lft) {
            blit_lft_string(text_layer_, 480, 360, x, y, small_lft, name_sv, true);
            drew_name = true;
        }
    }
    if (drew_name) {
        pipeline_.draw_overlay_buffer(ui_canvas, text_slot_, text_layer_, 480, 360, 3);
    }
}

bool HdInGameMenuRenderer::render(GlUiRenderer& ui, EnhancedInGameMenu& menu,
                                  const EngineContext& ctx, i32 fb_w, i32 fb_h,
                                  const EnhancedConfig& cfg, f64 dt_seconds, GLuint target_fbo,
                                  f64 time_seconds, rd::ui::GlideRenderOptions glide) {
    if (!gl_ || !assets_loaded_ || !can_render_hd(ctx) || fb_w <= 0 || fb_h <= 0) {
        return false;
    }

    glide_frame_opts_ = glide;
    const auto aspect = cfg.menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3
                            ? rd::ui::BackdropAspect::aspect_4_3
                            : rd::ui::BackdropAspect::cover;
    const f64 dt = std::clamp(dt_seconds, 0.0, 0.1);
    ui.set_procedural_chrome(cfg.procedural_chrome);
    ui.set_hd_fonts(cfg.use_hd_fonts());
    auto& renderer = ui.menu_renderer();
    const bool hd_fonts = cfg.use_hd_fonts() && renderer.has_beveled_fonts();
    hd_textures_frame_enabled_ = cfg.hd_textures;
    std::vector<rd::ui::HdPageBinding> bg_hd_pages;
    if (cfg.hd_textures && artwork_enabled_ && shared_textures_ && !shared_textures_->empty() &&
        backdrop_.assets_loaded()) {
        const auto& bg_textures = (glide.effects_enabled && backdrop_.has_tfx_textures())
                                      ? backdrop_.tfx_textures()
                                      : backdrop_.textures();
        pipeline_.sync_sheets(bg_textures);
        (void)shared_textures_->build_menu_bg_bindings(bg_textures, backdrop_.textures(),
                                                       backdrop_.palette(), pipeline_, bg_hd_pages);
    }
    // Pages 0..23 use the same controller for rendering and hit testing.
    if (menu.sync(ctx)) {
        backdrop_.advance(dt);
        std::vector<rd::ui::MenuText> labels;
        auto* hd_labels = hd_fonts && (menu.is_lobby_page() || menu.is_car_select_page())
                              ? &labels : nullptr;
        std::function<void(rd::ui::GlIndexedPipeline&, const rd::ui::PixelRect&)> before, after;
        if (menu.is_car_select_page()) {
            before = [&](auto&, const auto& canvas) { draw_car_select_480(ctx, canvas, hd_labels); };
        } else if (menu.is_track_select_page()) {
            after = [&](auto&, const auto& canvas) { draw_track_preview_480(ctx, canvas); };
        } else if (menu.is_lobby_page()) {
            after = [&](auto&, const auto& canvas) { draw_lobby_showcase_480(ctx, canvas, hd_labels); };
        }
        return ui.draw_in_game_menu_screen(pipeline_, backdrop_, band_compositor_, fb_w, fb_h,
                                           menu, aspect, target_fbo, time_seconds,
                                           std::move(before), std::move(after), hd_labels,
                                           bg_hd_pages, glide);
    }

    // The flags and credits retain retail positions on the centered 320x200 safe area.
    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 lang = std::clamp<i32>(m.values[24][0], 0, 5);
    RdCredits credits{};
    const bool idle = rd_menu_credits(&credits, m.idle_time, lang) != 0;
    if (!idle && m.active_page != 24) return false;
    const i32 layers = rd_menu_layers(m.active_page, ctx.intro.elapsed);
    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
    const rd::ui::PixelRect ui_canvas{(fb_w - unit * 4) / 2, (fb_h - unit * 3) / 2,
                                      unit * 4, unit * 3};
    const auto backdrop_canvas = backdrop_.compute_canvas(fb_w, fb_h, aspect);
    if (!(layers & RD_MENU_BLACK)) backdrop_.advance(dt);
    if ((layers & RD_MENU_BLACK) ||
        !backdrop_.render_indexed(pipeline_, fb_w, fb_h, aspect, bg_hd_pages, glide)) {
        if (!pipeline_.begin_frame(fb_w, fb_h)) return false;
        const auto menu_tab = g.shade.size() >= 65536u ? std::span<const u8>(g.shade)
                                                        : menu_assets_.menu_tab();
        pipeline_.sync_palette(g.palette);
        pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
        pipeline_.clear_viewport(0, 0);
    }
    auto draw_sprite = [&](const RdMenuSprite& sp, GLuint replacement) {
        draw_menu_sprite_mapped(ctx, sp, ui_canvas, 320.0f, 200.0f, sp.x / 256.0f, sp.y / 256.0f,
                                1.0f, 1.0f, replacement);
    };
    if (layers & RD_MENU_LOGO) draw_sprite(rd_menu_sprite(g.logo, 75, 2), artwork("ui.logo"));
    if (idle) {
        if (credits.sprite >= 1 && credits.sprite <= 2) {
            draw_sprite(rd_menu_sprite(g.credit_logos[credits.sprite - 1], 160, 125),
                        indexed_artwork("ui.credit_logo.", credits.sprite - 1));
        }
    } else {
        RdMenuSprite flags[4]{};
        rd_menu_flags(flags, g.flags.data(), lang);
        for (const auto& flag : flags) {
            // The game selects the bright or dim sprite and skips unused languages.
            const auto it = std::find(g.flags.begin(), g.flags.end(), flag.handle);
            const i32 index = static_cast<i32>(it - g.flags.begin());
            draw_sprite(flag, indexed_artwork("ui.flag.", index));
        }
    }

    std::array<rd::ui::MenuBandRow, 4> credit_rows{}; // Heading and up to three names.
    std::size_t row_count = 0;
    const rd::ui::MenuLayers text_frame{
        .fb_w = fb_w, .fb_h = fb_h, .target_fbo = target_fbo,
        .canvas = ui_canvas, .width = 320, .height = 200};
    std::vector<rd::ui::MenuText> captions;
    auto reset_text = [&] {
        if (hd_fonts) captions.clear();
        else text_layer_.assign(320u * 200u, 0u);
    };
    auto add_text = [&](i32 x, i32 y, rd::ui::UiFontId font, const char* text, bool centered,
                        u8 fill = 0) {
        if (hd_fonts) {
            captions.push_back({x, y, font, text, centered});
        } else {
            blit_lft_string(text_layer_, 320, 200, x, y, menu_assets_.lft_font(font), text,
                            centered, fill);
        }
    };
    reset_text();
    auto add_credit = [&](const char* text, i32 y, bool blue) {
        if (!text || !*text) return;
        const auto font = blue ? rd::ui::UiFontId::lft_blue_lite : rd::ui::UiFontId::lft_red_lite;
        const i32 width = measure_lft_320(menu_assets_.lft_font(font), text);
        const i32 x = blue ? 296 - width : 24;
        credit_rows[row_count++] = {x - 13, y / 19, width, y % 19 - 12, blue};
        // The source glyphs include the solid fill of the bitmap bands.
        const u8 fill = cfg.procedural_chrome ? (blue ? 0xBC : 0xFD) : 0;
        add_text(x, y, font, text, false, fill);
    };
    if (idle) {
        add_credit(credits.heading, 74, false);
        for (int i = 0; i < 3; ++i) add_credit(credits.names[i], 123 + i * 19, true);
    }
    const auto panels = std::span<const rd::ui::MenuBandRow>(credit_rows).first(row_count);
    if (const char* prompt = idle ? credits.prompt : "SELECT YOUR LANGUAGE") {
        add_text(160, 191, rd::ui::UiFontId::lft_mini, prompt, true);
    }

    GLuint indexed_wave = 0;
    auto draw_text = [&] {
        if (hd_fonts) {
            renderer.render_text(text_frame, captions, indexed_wave);
        } else if (cfg.procedural_chrome) {
            renderer.render_indexed_text(pipeline_, text_layer_, 320, 200, ui_canvas,
                                         fb_w, fb_h, target_fbo);
        } else {
            pipeline_.draw_overlay_buffer(ui_canvas, text_slot_, text_layer_, 320, 200, 3);
        }
    };
    auto draw_notices = [&] {
        i32 count = 0;
        for (int i = 0; i < 10; ++i) {
            if (m.notices.timeout[i] <= 0.0 || !m.notices.text[i][0]) continue;
            if (!count) reset_text();
            add_text(160, 6 + count * 16, rd::ui::UiFontId::lft_red_dark, m.notices.text[i], true);
            ++count;
        }
        if (count) draw_text();
    };

    std::array<f32, 2> waves{};
    std::size_t wave_count = 0;
    if (m.opening_timer > 0.0) {
        waves[wave_count++] = static_cast<f32>(rd_menu_opening_progress(m.opening_timer));
    }
    if (m.pending_callback > 0 && m.pending_callback <= 2) {
        const auto timer = m.transition_timers[static_cast<std::size_t>(m.pending_callback - 1)];
        waves[wave_count++] =
            static_cast<f32>(std::max(0.0, (28.8 - timer) * 1.7361111111111112 - 10.0));
    }
    const auto active_waves = std::span<const f32>(waves).first(wave_count);
    const rd::ui::PixelRect corner_box =
        aspect == rd::ui::BackdropAspect::cover ? rd::ui::PixelRect{0, 0, fb_w, fb_h} : ui_canvas;
    const rd::ui::GlIndexedPipeline::ResolveParams resolve{
        .dst_w = fb_w, .dst_h = fb_h, .canvas = backdrop_canvas, .target_fbo = target_fbo};
    auto frame = text_frame;
    const rd::ui::MenuBandGroup group{panels};
    if (cfg.procedural_chrome) {
        frame.groups = {&group, 1};
        frame.corners = corner_box;
    } else {
        if (!panels.empty()) {
            band_compositor_.composite_bands(pipeline_, menu_assets_, ui_canvas, 320, 200, panels, 3);
        }
        if (!hd_fonts) draw_text();
        if (layers & RD_MENU_CORNERS) {
            const i32 scale = std::max<i32>(1, static_cast<i32>(std::lround(fb_h / 240.0)));
            band_compositor_.composite_corners(pipeline_, menu_assets_, corner_box, scale, 3);
        }
        for (const f32 progress : active_waves) {
            indexed_wave = pipeline_.draw_wave_overlay(backdrop_canvas, progress, hd_fonts);
        }
        if (!hd_fonts) draw_notices();
        pipeline_.resolve(resolve);
        if (hd_fonts) {
            draw_text();
            indexed_wave = 0;
            draw_notices();
        }
        return true;
    }
    pipeline_.resolve(resolve);
    frame.foreground = draw_text;
    frame.wave_canvas = backdrop_canvas;
    frame.waves = active_waves;
    frame.notices = draw_notices;
    renderer.render_layers(frame);
    return true;
}

bool HdInGameMenuRenderer::render_loading(GlUiRenderer& ui, const EngineContext& ctx,
                                          const CapturedFrame& frame, i32 fb_w, i32 fb_h,
                                          const EnhancedConfig& cfg, GLuint target_fbo) {
    if (!gl_ || !assets_loaded_ || !artwork_enabled_ || fb_w <= 0 || fb_h <= 0) return false;
    const bool active_loading =
        (ctx.game.race_load_stage >= 2 && !ctx.world.loading.top.empty()) ||
        (ctx.game.in_race != 0 && !ctx.world.timing.active &&
         ctx.world.settings.multiplayer_mode >= 3);
    if (!active_loading || frame.width != 320 || frame.height != 200 ||
        frame.pixels.size() < 64000u || ctx.world.track.index < 0 || ctx.world.track.index >= 7 ||
        ctx.world.raster.panel_lookup.size() != 65536u ||
        ctx.menu_graphics.panel_layer.size() < 64000u) {
        return false;
    }

    const i32 track_idx = ctx.world.track.index;
    const GLuint bg_tex = indexed_artwork("loading.track.", track_idx);
    const GLuint emblem_tex = artwork("ui.loading_emblem");
    if (!bg_tex && !emblem_tex) return false;

    constexpr std::array<const char*, 7> kTrackDirs = {
        "CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN"};
    constexpr std::array<const char*, 7> kTrackNames = {
        "MOOSEJAW FALLS", "GOLD RUSH", "SNAKE ISLAND", "LOST RUINS",
        "YODEL PEAKS",    "CAPE THOR", "TOKYO BULLET"};

    auto ensure_clean_pic = [&]() -> bool {
        if (cached_loading_track_ == track_idx && cached_loading_pic_.size() == 64000u) return true;
        cached_loading_track_ = -1;
        cached_loading_pic_.clear();
        if (!ctx.services.vfs) return false;
        const std::string tname = kTrackDirs[static_cast<std::size_t>(track_idx)];
        std::vector<u8> bytes;
        formats::PicImage pic;
        if (!ctx.services.vfs->read_file("LEVELS/" + tname + "/" + tname + ".PIC", bytes) ||
            !formats::load_pic_image(bytes, pic) || pic.width != 320 || pic.height != 200) {
            return false;
        }
        cached_loading_pic_ = std::move(pic.pixels);
        cached_loading_track_ = track_idx;
        return true;
    };

    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
    const rd::ui::PixelRect canvas{(fb_w - unit * 4) / 2, (fb_h - unit * 3) / 2,
                                   unit * 4, unit * 3};
    const rd::ui::MenuLayers menu_frame{
        .fb_w = fb_w, .fb_h = fb_h, .target_fbo = target_fbo,
        .canvas = canvas, .width = 320, .height = 200};

    if (!bg_tex) {
        if (!ensure_clean_pic()) return false;
        loading_pixels_.assign(frame.pixels.begin(), frame.pixels.begin() + 64000u);
        for (i32 y = 1; y < 59; ++y) {
            std::memcpy(loading_pixels_.data() + static_cast<std::size_t>(y) * 320u + 44u,
                        cached_loading_pic_.data() + static_cast<std::size_t>(y) * 320u + 44u, 61u);
        }
        ui.draw_indexed_4_3(fb_w, fb_h, 320, 200, loading_pixels_, frame.palette, 0,
                            cfg.menu_filter, target_fbo);
        const rd::ui::MenuSprite emblem{emblem_tex, 44.0f, 1.0f, 61.0f, 58.0f, 0};
        ui.menu_renderer().render_premultiplied_sprites(menu_frame, {&emblem, 1});
        return true;
    }

    const u8* top_pixels = nullptr;
    if (ctx.world.loading.top.size() >= formats::kPicHeaderSize + 27u * 320u) {
        top_pixels = ctx.world.loading.top.data() + formats::kPicHeaderSize;
    } else if (ensure_clean_pic()) {
        top_pixels = cached_loading_pic_.data();
    }

    const auto& panel_layer = ctx.menu_graphics.panel_layer;
    const auto& shade = ctx.world.raster.panel_lookup;
    i32 split = 106;
    if (top_pixels) {
        for (i32 x = 106; x < 295; ++x) {
            i32 blue_votes = 0, red_votes = 0;
            for (i32 y = 4; y < 27; ++y) {
                const u8 bg = top_pixels[static_cast<std::size_t>(y) * 320u + x];
                const u8 b_src = panel_layer[static_cast<std::size_t>(y + 46) * 320u + x];
                const u8 r_src = panel_layer[static_cast<std::size_t>(y + 96) * 320u + x];
                const u8 b_px = shade[(static_cast<std::size_t>(b_src) << 8) | bg];
                const u8 r_px = shade[(static_cast<std::size_t>(r_src) << 8) | bg];
                if (b_px == r_px) continue;
                const u8 actual = frame.pixels[static_cast<std::size_t>(y) * 320u + x];
                if (actual == b_px) ++blue_votes;
                else if (actual == r_px) ++red_votes;
            }
            if (blue_votes > red_votes) split = x + 1;
        }
    } else if (ctx.game.race_load_stage == 0) {
        split = 320;
    } else {
        const i32 pct = (ctx.game.race_load_stage == 2) ? 30 : 70;
        const i32 lw = ctx.world.loading.label_width > 0 ? ctx.world.loading.label_width : 60;
        split = std::clamp<i32>(106 + static_cast<i32>((lw + 20) * pct * 0.0119), 106, 320);
    }

    loading_pixels_.assign(64000u, 0u);
    for (int c = 0; c < 4; ++c) {
        const auto& sp = menu_assets_.corners()[static_cast<std::size_t>(c)];
        if (sp.width != 20 || sp.height != 20 || sp.pixels.size() < 400u) continue;
        const i32 dx = (c & 1) ? 300 : 0;
        const i32 dy = (c & 2) ? 180 : 0;
        for (i32 y = 0; y < 20; ++y) {
            for (i32 x = 0; x < 20; ++x) {
                const u8 px = sp.pixels[static_cast<std::size_t>(y) * 20u + x];
                if (px != 0) loading_pixels_[static_cast<std::size_t>(dy + y) * 320u + dx + x] = px;
            }
        }
    }

    const auto* red_lft = menu_assets_.lft_font(rd::ui::UiFontId::lft_red_lite);
    const std::string_view track_label = kTrackNames[static_cast<std::size_t>(track_idx)];
    const i32 track_width = measure_lft_320(red_lft, track_label);
    const gfx::MenuPanel track_panel{106, 0, track_width, 18, false};
    if (!ctx.menu_graphics.panel_tiles.empty()) {
        gfx::draw_menu_panels(loading_pixels_, 320, ctx.menu_graphics.panel_tiles, {&track_panel, 1});
    }
    blit_lft_string(loading_pixels_, 320, 200, 119, 30, red_lft, track_label, false);

    for (i32 y = 0; y < 27; ++y) {
        std::memset(loading_pixels_.data() + static_cast<std::size_t>(y) * 320u + 104u, 0, 191u);
    }
    for (i32 y = 4; y < 29; ++y) {
        for (i32 x = 0; x < 320; ++x) {
            const i32 src_row = (x < split) ? (y + 46) : (y + 96);
            const u8 px = panel_layer[static_cast<std::size_t>(src_row) * 320u + x];
            if (px != 0) loading_pixels_[static_cast<std::size_t>(y) * 320u + x] = px;
        }
    }

    if (!emblem_tex && ctx.menu_graphics.system_picture.size() >= formats::kPicHeaderSize + 256u * 412u) {
        const u8* emblem = ctx.menu_graphics.system_picture.data() + 0xc1e7;
        for (i32 y = 0; y < 58; ++y) {
            for (i32 x = 0; x < 61; ++x) {
                const u8 px = emblem[static_cast<std::size_t>(y) * 256u + x];
                if (px != 0) loading_pixels_[static_cast<std::size_t>(1 + y) * 320u + 44u + x] = px;
            }
        }
    }

    std::array<LutBlendEntry, 256> lut{};
    fit_lut_blend_table(shade, frame.palette, lut);
    loading_rgba_.resize(64000u * 4u);
    for (std::size_t i = 0; i < 64000u; ++i) {
        const auto& e = lut[loading_pixels_[i]];
        loading_rgba_[i * 4u + 0u] = static_cast<u8>(std::clamp<i32>(static_cast<i32>(std::lround(e.add_r * 255.0f)), 0, 255));
        loading_rgba_[i * 4u + 1u] = static_cast<u8>(std::clamp<i32>(static_cast<i32>(std::lround(e.add_g * 255.0f)), 0, 255));
        loading_rgba_[i * 4u + 2u] = static_cast<u8>(std::clamp<i32>(static_cast<i32>(std::lround(e.add_b * 255.0f)), 0, 255));
        loading_rgba_[i * 4u + 3u] = static_cast<u8>(std::clamp<i32>(static_cast<i32>(std::lround((1.0f - e.mul) * 255.0f)), 0, 255));
    }

    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_->ActiveTexture(GL_TEXTURE0);
    if (!loading_overlay_tex_) {
        gl_->GenTextures(1, &loading_overlay_tex_);
        gl_->BindTexture(GL_TEXTURE_2D, loading_overlay_tex_);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 320, 200, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                        loading_rgba_.data());
    } else {
        gl_->BindTexture(GL_TEXTURE_2D, loading_overlay_tex_);
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 200, GL_RGBA, GL_UNSIGNED_BYTE,
                           loading_rgba_.data());
    }
    const GLint filter = (cfg.menu_filter == MenuFilter::linear) ? GL_LINEAR : GL_NEAREST;
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    gl_->BindTexture(GL_TEXTURE_2D, 0);

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);

    std::array<rd::ui::MenuSprite, 3> sprites{};
    std::size_t count = 0;
    sprites[count++] = {bg_tex, 0.0f, 0.0f, 320.0f, 200.0f, 0};
    sprites[count++] = {loading_overlay_tex_, 0.0f, 0.0f, 320.0f, 200.0f, 0};
    if (emblem_tex) sprites[count++] = {emblem_tex, 44.0f, 1.0f, 61.0f, 58.0f, 0};
    ui.menu_renderer().render_premultiplied_sprites(menu_frame, std::span(sprites).first(count));
    return true;
}

bool HdInGameMenuRenderer::render_classic_3dfx(const EngineContext& ctx, i32 fb_w, i32 fb_h,
                                               f64 dt_seconds, GLuint target_fbo) {
    if (!gl_ || !assets_loaded_ || !can_render_hd(ctx) || fb_w <= 0 || fb_h <= 0) {
        return false;
    }

    constexpr i32 kW = 640, kH = 480;
    const rd::ui::PixelRect canvas{0, 0, kW, kH};
    glide_frame_opts_ = {true, true};
    hd_textures_frame_enabled_ = false;

    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 lang = std::clamp<i32>(m.values[24][0], 0, 5);
    const i32 layers = rd_menu_layers(m.active_page, ctx.intro.elapsed);
    RdCredits credits{};
    const bool idle = rd_menu_credits(&credits, m.idle_time, lang) != 0;
    const f64 dt = std::clamp(dt_seconds, 0.0, 0.1);
    const std::span<const u8> menu_tab =
        g.shade.size() >= 65536u ? std::span<const u8>(g.shade) : menu_assets_.menu_tab();

    if (!(layers & RD_MENU_BLACK)) backdrop_.advance(dt);
    if ((layers & RD_MENU_BLACK) ||
        !backdrop_.render_indexed(pipeline_, kW, kH, rd::ui::BackdropAspect::aspect_4_3, {},
                                  {true, true})) {
        if (!pipeline_.begin_frame(kW, kH)) return false;
        pipeline_.sync_palette(g.palette);
        pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
        pipeline_.set_glide_state({true, true});
        pipeline_.set_viewport_top_down(canvas, false);
        pipeline_.clear_viewport(0, 0);
    }

    auto draw_sprite = [&](const RdMenuSprite& sp) {
        draw_menu_sprite_mapped(ctx, sp, canvas, 320.0f, 200.0f, sp.x / 256.0f, sp.y / 256.0f,
                                1.0f, 1.0f, 0);
    };

    if (layers & RD_MENU_LOGO) draw_sprite(rd_menu_sprite(g.logo, 75, 2));
    if (idle && credits.sprite >= 1 && credits.sprite <= 2) {
        draw_sprite(rd_menu_sprite(g.credit_logos[credits.sprite - 1], 160, 125));
    }

    if (!idle && m.active_page == 24) {
        RdMenuSprite flags[4]{};
        rd_menu_flags(flags, g.flags.data(), lang);
        for (const auto& flag : flags) draw_sprite(flag);
        text_layer_.assign(320u * 200u, 0u);
        blit_lft_string(text_layer_, 320, 200, 160, 191,
                        menu_assets_.lft_font(rd::ui::UiFontId::lft_mini), "SELECT YOUR LANGUAGE",
                        true);
        pipeline_.draw_overlay_buffer(canvas, text_slot_, text_layer_, 320, 200, 3);
    } else if (!idle && (m.active_page == 16 || m.active_page == 17)) {
        const i32 slot_idx = m.motion.car ? m.preview_slot : m.values[m.active_page][0];
        const i32 car_id = m.car_map[static_cast<std::size_t>(std::clamp(slot_idx, 0, 10))];
        const auto art = rd_menu_image(0, car_id);
        const auto req = rd_menu_preview_sprite(g.preview, 0, m.preview_timer());
        const f32 scale = req.transformed ? req.scale : 1.0f;
        if (scale > 0.001f && art.width > 0 &&
            art.offset + static_cast<std::size_t>(art.stride) * art.height <= g.cars.size()) {
            const auto card =
                std::span<const u8>(g.cars).subspan(art.offset,
                                                    static_cast<std::size_t>(art.stride) * art.height);
            draw_raw_sprite_mapped(card, art.width, art.height, art.stride, art.origin_x / 256.0f,
                                   art.origin_y / 256.0f, req.x / 256.0f, req.y / 256.0f, scale,
                                   scale, req.transformed ? req.angle : 0.0f, 320.0f, 200.0f,
                                   canvas, 0);
        }
        draw_sprite(rd_menu_sprite(g.selection, 32, 122));
        render_menu_cars_3d_mapped(ctx, canvas, 1.0, 1.0, 0.0, 0.0, 320.0, 200.0);
        pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
        pipeline_.disable_scissor();
        if (m.selections[23] == 1 && !m.selections[20]) {
            if (const char* msg = rd_menu_message(lang, 5 + 17 - m.active_page)) {
                text_layer_.assign(320u * 200u, 0u);
                blit_lft_string(text_layer_, 320, 200, 160, 192,
                                menu_assets_.lft_font(rd::ui::UiFontId::lft_mini), msg, true);
                pipeline_.draw_overlay_buffer(canvas, text_slot_, text_layer_, 320, 200, 3);
            }
        }
    }

    if ((idle || (m.active_page != 24 && m.active_page != 16 && m.active_page != 17)) &&
        g.panel_layer.size() >= 64000u && g.panel_rect[3] > g.panel_rect[1] &&
        g.panel_rect[2] > g.panel_rect[0]) {
        const i32 x0 = std::clamp<i32>(g.panel_rect[0], 0, 320);
        const i32 y0 = std::clamp<i32>(g.panel_rect[1], 0, 200);
        const i32 x1 = std::clamp<i32>(g.panel_rect[2], x0, 320);
        const i32 y1 = std::clamp<i32>(g.panel_rect[3], y0, 200);
        text_layer_.assign(64000u, 0u);
        const std::size_t row_w = static_cast<std::size_t>(x1 - x0);
        if (row_w > 0) {
            for (i32 y = y0; y < y1; ++y) {
                const std::size_t off = static_cast<std::size_t>(y) * 320u + static_cast<std::size_t>(x0);
                std::memcpy(text_layer_.data() + off, g.panel_layer.data() + off, row_w);
            }
        }
        pipeline_.draw_overlay_buffer(canvas, text_slot_, text_layer_, 320, 200, 3);
    }

    if (!idle && m.active_page == 15) {
        const i32 slot = m.motion.track ? m.preview_slot : m.selected_item;
        const auto art = rd_menu_image(1, slot);
        const auto req = rd_menu_preview_sprite(g.preview, 1, m.preview_timer());
        const f32 scale = req.transformed ? req.scale : 1.0f;
        if (scale > 0.001f && art.width > 0 &&
            art.offset + static_cast<std::size_t>(art.stride) * art.height <= g.tracks.size()) {
            const auto card =
                std::span<const u8>(g.tracks).subspan(art.offset,
                                                      static_cast<std::size_t>(art.stride) * art.height);
            draw_raw_sprite_mapped(card, art.width, art.height, art.stride, art.origin_x / 256.0f,
                                   art.origin_y / 256.0f, req.x / 256.0f, req.y / 256.0f, scale,
                                   scale, req.transformed ? req.angle : 0.0f, 320.0f, 200.0f,
                                   canvas, 0);
        }
    }

    if (layers & RD_MENU_CORNERS) {
        for (int i = 0; i < 4; ++i) {
            draw_sprite(rd_menu_sprite(g.corners[i], (i & 1) ? 300 : 0, (i & 2) ? 180 : 0));
        }
    }

    if (m.opening_timer > 0.0) {
        pipeline_.draw_wave_overlay(
            canvas, static_cast<f32>(rd_menu_opening_progress(m.opening_timer)), false);
    }
    if (m.pending_callback > 0 && m.pending_callback <= 2) {
        const auto timer = m.transition_timers[static_cast<std::size_t>(m.pending_callback - 1)];
        const f32 progress =
            static_cast<f32>(std::max(0.0, (28.8 - timer) * 1.7361111111111112 - 10.0));
        pipeline_.draw_wave_overlay(canvas, progress, false);
    }

    i32 notice_count = 0;
    for (int i = 0; i < 10; ++i) {
        if (m.notices.timeout[i] <= 0.0 || !m.notices.text[i][0]) continue;
        if (notice_count == 0) text_layer_.assign(320u * 200u, 0u);
        blit_lft_string(text_layer_, 320, 200, 160, 6 + notice_count * 16,
                        menu_assets_.lft_font(rd::ui::UiFontId::lft_red_dark), m.notices.text[i],
                        true);
        ++notice_count;
    }
    if (notice_count > 0) {
        pipeline_.draw_overlay_buffer(canvas, text_slot_, text_layer_, 320, 200, 3);
    }

    pipeline_.resolve({.dst_w = fb_w, .dst_h = fb_h, .canvas = canvas, .target_fbo = target_fbo,
                       .clear_target = true});
    return true;
}

} // namespace rd::enhanced
