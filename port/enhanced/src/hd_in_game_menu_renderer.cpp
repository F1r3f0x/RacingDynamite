#include <rd/enhanced/hd_in_game_menu_renderer.hpp>

#include <rd/core/foundation/chunk_reader.hpp>
#include <rd/core/gfx/lisa/lisa_scene.h>
#include <rd/core/gfx/lisa/object_matrix.h>
#include <rd/core/gfx/menu_records.h>
#include <rd/core/gfx/menu_widgets.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace rd::enhanced {
namespace {

const char* kTextVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aIsRgba;
uniform vec2 uScreen;
out vec2 vUv;
out vec4 vColor;
out float vIsRgba;
void main() {
    vec2 ndc = vec2((aPos.x / uScreen.x) * 2.0 - 1.0, 1.0 - (aPos.y / uScreen.y) * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
    vIsRgba = aIsRgba;
}
)GLSL";

const char* kTextFrag = R"GLSL(#version 330 core
in vec2 vUv;
in vec4 vColor;
in float vIsRgba;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    vec4 t = texture(uTex, vUv);
    if (vIsRgba > 0.5) {
        if (t.a <= 0.01) discard;
        FragColor = t * vColor;
    } else {
        FragColor = vec4(vColor.rgb, vColor.a * t.r);
    }
}
)GLSL";

rd::ui::UiFontId system_slot_to_ui_font(int slot) noexcept {
    static constexpr std::array<rd::ui::UiFontId, 8> kMap = {{
        rd::ui::UiFontId::lft_red_dark,  // 0: RED_DARK
        rd::ui::UiFontId::lft_red_lite,  // 1: RED_LITE
        rd::ui::UiFontId::lft_blue_dark, // 2: BLUEDARK
        rd::ui::UiFontId::lft_blue_lite, // 3: BLUELITE
        rd::ui::UiFontId::lft_red_grey,  // 4: RED_GREY
        rd::ui::UiFontId::lft_blue_grey, // 5: BLUEGREY
        rd::ui::UiFontId::lft_mini,      // 6: MINI
        rd::ui::UiFontId::lft_small,     // 7: SMALL
    }};
    if (slot >= 0 && slot < 8) return kMap[static_cast<std::size_t>(slot)];
    return rd::ui::UiFontId::lft_red_lite;
}

rd::ui::UiFontId engine_font_id_to_ui_font(const EngineContext& ctx, int engine_font_id) noexcept {
    for (int i = 0; i < 8; ++i) {
        if (ctx.fonts.system_fonts[static_cast<std::size_t>(i)] == engine_font_id) {
            return system_slot_to_ui_font(i);
        }
    }
    return rd::ui::UiFontId::lft_red_lite;
}

bool extract_sprite(const gfx::SpriteAtlas& sprites, gfx::SpriteHandleId handle,
                    std::vector<u8>& out, i32& out_w, i32& out_h, f32& out_ox, f32& out_oy) {
    const auto* rec = sprites.get_handle(handle);
    if (!rec) return false;
    const auto img = sprites.get_image(rec->image_id);
    if (img.width <= 0 || img.height <= 0) return false;
    out_w = img.width;
    out_h = img.height;
    out_ox = static_cast<f32>(rec->origin_x) / 256.0f;
    out_oy = static_cast<f32>(rec->origin_y) / 256.0f;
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
    pipeline_.init_overlay_slot(sprite_slot_);

    font_atlas_.init_cpu(nullptr);
    if (!font_atlas_.init_gl(api, error)) {
        shutdown();
        return false;
    }

    text_prog_ = rd::ui::link_gl_program(api, kTextVert, kTextFrag, error);
    if (!text_prog_) {
        shutdown();
        return false;
    }
    text_u_screen_ = api.GetUniformLocation(text_prog_, "uScreen");
    text_u_tex_ = api.GetUniformLocation(text_prog_, "uTex");

    api.GenVertexArrays(1, &text_vao_);
    api.GenBuffers(1, &text_vbo_);
    api.BindVertexArray(text_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, text_vbo_);
    api.BufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STREAM_DRAW);
    const GLsizei stride = static_cast<GLsizei>(sizeof(TextVert));
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(TextVert, x)));
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(TextVert, u)));
    api.EnableVertexAttribArray(2);
    api.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(TextVert, r)));
    api.EnableVertexAttribArray(3);
    api.VertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride,
                            reinterpret_cast<const void*>(offsetof(TextVert, is_rgba)));
    api.BindVertexArray(0);
    api.BindBuffer(GL_ARRAY_BUFFER, 0);

    return true;
}

bool HdInGameMenuRenderer::load_assets(hal::IFileSystem& files, std::string* error) {
    assets_loaded_ = false;
    if (!menu_assets_.load(files, error)) return false;
    std::string bg_err;
    backdrop_.load_assets(files, &bg_err);
    font_atlas_.set_menu_assets(&menu_assets_);
    font_atlas_.sync_gpu();
    band_compositor_.invalidate_asset_cache();
    assets_loaded_ = true;
    return true;
}

void HdInGameMenuRenderer::shutdown() {
    if (gl_) {
        if (text_prog_) gl_->DeleteProgram(text_prog_);
        if (text_vbo_) gl_->DeleteBuffers(1, &text_vbo_);
        if (text_vao_) gl_->DeleteVertexArrays(1, &text_vao_);
        text_prog_ = text_vbo_ = text_vao_ = 0;
        pipeline_.delete_overlay_slot(sprite_slot_);
        band_compositor_.shutdown(pipeline_);
        backdrop_.shutdown_gl();
        font_atlas_.shutdown();
        pipeline_.shutdown();
        gl_ = nullptr;
    }
    backdrop_.unload_assets();
    menu_assets_.clear();
    assets_loaded_ = false;
    sprite_scratch_.clear();
    text_verts_.clear();
    glyph_scratch_.clear();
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

void HdInGameMenuRenderer::draw_menu_sprite(const EngineContext& ctx, const RdMenuSprite& sp,
                                            const rd::ui::PixelRect& ui_canvas, i32 lut_row) {
    if (!sp.handle) return;
    i32 sw = 0, sh = 0;
    f32 ox = 0.0f, oy = 0.0f;
    if (!extract_sprite(ctx.sprites, sp.handle, sprite_scratch_, sw, sh, ox, oy)) return;

    pipeline_.upload_overlay_slot(sprite_slot_, sprite_scratch_, sw, sh);
    const f32 sx = static_cast<f32>(ui_canvas.w) / 320.0f;
    const f32 sy = static_cast<f32>(ui_canvas.h) / 200.0f;
    const f32 cx = static_cast<f32>(ui_canvas.x) + (static_cast<f32>(sp.x) / 256.0f) * sx;
    const f32 cy = static_cast<f32>(ui_canvas.y) + (static_cast<f32>(sp.y) / 256.0f) * sy;

    if (!sp.transformed) {
        const rd::ui::PixelRect dst{
            static_cast<i32>(std::lround(cx - ox * sx)),
            static_cast<i32>(std::lround(cy - oy * sy)),
            std::max<i32>(1, static_cast<i32>(std::lround(static_cast<f32>(sw) * sx))),
            std::max<i32>(1, static_cast<i32>(std::lround(static_cast<f32>(sh) * sy))),
        };
        pipeline_.draw_overlay_slot(dst, sprite_slot_, lut_row);
        return;
    }

    const f32 sc = sp.scale > 0.001f ? sp.scale : 1.0f;
    const f32 c = std::cos(sp.angle);
    const f32 s = std::sin(sp.angle);
    const f32 lx[4] = {-ox * sc, (static_cast<f32>(sw) - ox) * sc,
                       (static_cast<f32>(sw) - ox) * sc, -ox * sc};
    const f32 ly[4] = {-oy * sc, -oy * sc, (static_cast<f32>(sh) - oy) * sc,
                       (static_cast<f32>(sh) - oy) * sc};
    std::array<f32, 8> screen_xy{};
    for (int i = 0; i < 4; ++i) {
        const f32 rx = lx[i] * c - ly[i] * s;
        const f32 ry = lx[i] * s + ly[i] * c;
        screen_xy[static_cast<std::size_t>(i * 2)] = cx + rx * sx;
        screen_xy[static_cast<std::size_t>(i * 2 + 1)] = cy + ry * sy;
    }
    pipeline_.draw_overlay_quad_transformed(ui_canvas, sprite_slot_, screen_xy, lut_row);
}

void HdInGameMenuRenderer::draw_raw_sprite_transformed(std::span<const u8> sheet, i32 width,
                                                       i32 height, i32 stride, f32 origin_x,
                                                       f32 origin_y, const RdMenuSprite& sp,
                                                       const rd::ui::PixelRect& ui_canvas,
                                                       i32 lut_row) {
    if (width <= 0 || height <= 0 || stride < width) return;
    if (sheet.size() < static_cast<std::size_t>(height - 1) * static_cast<std::size_t>(stride) +
                           static_cast<std::size_t>(width)) {
        return;
    }
    sprite_scratch_.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    for (i32 y = 0; y < height; ++y) {
        std::memcpy(sprite_scratch_.data() + static_cast<std::size_t>(y) * width,
                    sheet.data() + static_cast<std::size_t>(y) * stride,
                    static_cast<std::size_t>(width));
    }
    pipeline_.upload_overlay_slot(sprite_slot_, sprite_scratch_, width, height);

    const f32 sx = static_cast<f32>(ui_canvas.w) / 320.0f;
    const f32 sy = static_cast<f32>(ui_canvas.h) / 200.0f;
    const f32 cx = static_cast<f32>(ui_canvas.x) + (static_cast<f32>(sp.x) / 256.0f) * sx;
    const f32 cy = static_cast<f32>(ui_canvas.y) + (static_cast<f32>(sp.y) / 256.0f) * sy;
    const f32 sc = sp.transformed ? (sp.scale > 0.001f ? sp.scale : 1.0f) : 1.0f;
    const f32 c = sp.transformed ? std::cos(sp.angle) : 1.0f;
    const f32 s = sp.transformed ? std::sin(sp.angle) : 0.0f;
    const f32 lx[4] = {-origin_x * sc, (static_cast<f32>(width) - origin_x) * sc,
                       (static_cast<f32>(width) - origin_x) * sc, -origin_x * sc};
    const f32 ly[4] = {-origin_y * sc, -origin_y * sc, (static_cast<f32>(height) - origin_y) * sc,
                       (static_cast<f32>(height) - origin_y) * sc};
    std::array<f32, 8> screen_xy{};
    for (int i = 0; i < 4; ++i) {
        const f32 rx = lx[i] * c - ly[i] * s;
        const f32 ry = lx[i] * s + ly[i] * c;
        screen_xy[static_cast<std::size_t>(i * 2)] = cx + rx * sx;
        screen_xy[static_cast<std::size_t>(i * 2 + 1)] = cy + ry * sy;
    }
    pipeline_.draw_overlay_quad_transformed(ui_canvas, sprite_slot_, screen_xy, lut_row);
}

void HdInGameMenuRenderer::render_menu_cars_3d(const EngineContext& ctx,
                                               const rd::ui::PixelRect& ui_canvas) {
    const auto& g = ctx.menu_graphics;
    if (!g.models || g.models->pass_count <= 0) return;
    const auto& models = *g.models;

    const std::span<const u8> menu_tab =
        g.shade.size() >= 65536u ? std::span<const u8>(g.shade) : menu_assets_.menu_tab();
    pipeline_.sync_sheets(models.scene.textures);
    pipeline_.sync_luts({menu_tab, menu_tab, models.transparency, menu_tab});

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
            (static_cast<f64>(ui_canvas.w) / 320.0);
        const f64 proj_sy =
            (cam.projection_scale_y > 0 ? static_cast<f64>(cam.projection_scale_y) : 183.333333) *
            (static_cast<f64>(ui_canvas.h) / 200.0);
        const f64 depth_bias = cam.depth_bias > 0 ? static_cast<f64>(cam.depth_bias) : 10.0;
        const CameraBasis basis =
            build_camera_basis(cam, ui_canvas.w, ui_canvas.h, proj_sx, proj_sy, depth_bias);

        const f32 shift_x = static_cast<f32>((static_cast<f64>(pass.x) - 160.0) / 160.0);
        const f32 shift_y = static_cast<f32>(-(static_cast<f64>(pass.y) - 100.0) / 100.0);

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
                const i32 mode = blend ? 5 : 1;
                const i32 lut_id = blend ? 1 : 0;
                const f32 u = blend ? static_cast<f32>(payload & 255u) : 0.0f;
                const f32 v = blend ? 0.0f : static_cast<f32>(payload & 255u);
                const u32 gid = blend ? next_gid++ : 0u;
                push_tri(d, make_vert(p0, u, v, mode, lut_id, 0, 1),
                         make_vert(p1, u, v, mode, lut_id, 0, 1),
                         make_vert(p2, u, v, mode, lut_id, 0, 1), gid);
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

void HdInGameMenuRenderer::render_text_pass(i32 fb_w, i32 fb_h, GLuint target_fbo) {
    if (!gl_ || !text_prog_ || text_verts_.empty() || fb_w <= 0 || fb_h <= 0) {
        if (gl_) {
            gl_->Disable(GL_SCISSOR_TEST);
            gl_->Disable(GL_BLEND);
            gl_->BindVertexArray(0);
            gl_->BindTexture(GL_TEXTURE_2D, 0);
            gl_->ActiveTexture(GL_TEXTURE0);
            gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
        }
        return;
    }

    font_atlas_.sync_gpu();

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->UseProgram(text_prog_);
    gl_->Uniform2f(text_u_screen_, static_cast<f32>(fb_w), static_cast<f32>(fb_h));
    gl_->Uniform1i(text_u_tex_, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindVertexArray(text_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, text_vbo_);

    // Submit contiguous runs sharing the same texture (typically 1 draw call for all .LFT text).
    // We store only LFT atlas text here (all 9 .LFT fonts share font_atlas_.lft_texture()).
    gl_->BindTexture(GL_TEXTURE_2D, font_atlas_.lft_texture());
    gl_->BufferData(GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(text_verts_.size() * sizeof(TextVert)),
                    text_verts_.data(), GL_STREAM_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(text_verts_.size()));

    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_BLEND);
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool HdInGameMenuRenderer::render(const EngineContext& ctx, i32 fb_w, i32 fb_h,
                                  const EnhancedConfig& cfg, f64 dt_seconds, GLuint target_fbo) {
    if (!gl_ || !assets_loaded_ || !can_render_hd(ctx) || fb_w <= 0 || fb_h <= 0) {
        return false;
    }

    const auto& m = ctx.menu;
    const auto& g = ctx.menu_graphics;
    const i32 page = m.active_page;
    const i32 lang = std::clamp<i32>(m.values[24][0], 0, 5);
    const i32 layers = rd_menu_layers(page, ctx.intro.elapsed);
    const auto aspect = (cfg.menu_backdrop_aspect == MenuBackdropAspect::aspect_4_3)
                            ? rd::ui::BackdropAspect::aspect_4_3
                            : rd::ui::BackdropAspect::cover;

    // Centered 4:3 safe area for menu chrome, panels, sprites, and 3D cars.
    const i32 unit = std::max<i32>(1, std::min(fb_w / 4, fb_h / 3));
    const i32 ui_w = unit * 4;
    const i32 ui_h = unit * 3;
    const rd::ui::PixelRect ui_canvas{(fb_w - ui_w) / 2, (fb_h - ui_h) / 2, ui_w, ui_h};
    const rd::ui::PixelRect backdrop_canvas = backdrop_.compute_canvas(fb_w, fb_h, aspect);

    const std::span<const u8> menu_tab =
        g.shade.size() >= 65536u ? std::span<const u8>(g.shade) : menu_assets_.menu_tab();

    // 1. Background (RD_MENU_BLACK or native-res TEST.PFM moving backdrop)
    if (layers & RD_MENU_BLACK) {
        if (!pipeline_.begin_frame(fb_w, fb_h)) return false;
        pipeline_.sync_palette(g.palette);
        pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
        pipeline_.set_viewport_top_down({0, 0, fb_w, fb_h}, false);
        pipeline_.clear_viewport(0, 0);
    } else {
        backdrop_.advance(std::clamp(dt_seconds, 0.0, 0.1));
        if (!backdrop_.render_indexed(pipeline_, fb_w, fb_h, aspect)) {
            if (!pipeline_.begin_frame(fb_w, fb_h)) return false;
            pipeline_.sync_palette(g.palette);
            pipeline_.sync_luts({menu_tab, menu_tab, menu_tab, menu_tab});
            pipeline_.set_viewport_top_down({0, 0, fb_w, fb_h}, false);
            pipeline_.clear_viewport(0, 0);
        }
    }

    // 2. IGN_LOGO.PIC
    if (layers & RD_MENU_LOGO) {
        draw_menu_sprite(ctx, rd_menu_sprite(g.logo, 75, 2), ui_canvas, 3);
    }

    // Helper: measure text width in 320x200 pixels read-only via UiFontAtlas (.LFT parity).
    auto measure_320 = [&](rd::ui::UiFontId fid, std::string_view text) -> i32 {
        const auto* lft = menu_assets_.lft_font(fid);
        const u16 px = lft && lft->spacing > 0 ? lft->spacing : 15;
        const Clay_Dimensions d = font_atlas_.measure_text(fid, px, 0, 0, text, true);
        return static_cast<i32>(std::lround(d.width));
    };

    struct CaptionItem {
        i32 x = 0;
        i32 y = 0;
        rd::ui::UiFontId font = rd::ui::UiFontId::lft_red_lite;
        std::string text;
        bool centered = false;
    };
    std::vector<CaptionItem> captions;
    std::vector<rd::ui::MenuBandRow> panels;

    auto add_caption = [&](i32 x, i32 y, int sys_font_slot, std::string_view text) {
        if (text.empty()) return;
        const rd::ui::UiFontId fid = system_slot_to_ui_font(sys_font_slot);
        const i32 width = measure_320(fid, text);
        if (x < 0) x = 160 - width / 2;
        if (sys_font_slot != 6 && (page != 21 || y < 77)) {
            panels.push_back({x - 13, y / 19, width, y % 19 - 12, sys_font_slot >= 2});
        }
        captions.push_back({x, y, fid, std::string(text), false});
    };

    RdCredits credits{};
    const bool idle = rd_menu_credits(&credits, m.idle_time, lang) != 0;
    const auto& settings = m.saved_settings();

    // 3. Page-specific sprites BEFORE panels
    if (idle && credits.sprite >= 1 && credits.sprite <= 2) {
        draw_menu_sprite(
            ctx, rd_menu_sprite(g.credit_logos[static_cast<std::size_t>(credits.sprite - 1)], 160, 125),
            ui_canvas, 3);
    }

    if (idle) {
        if (credits.heading) add_caption(24, 74, 1, credits.heading);
        for (int i = 0; i < 3; ++i) {
            if (const char* name = credits.names[i]) {
                const i32 w = measure_320(rd::ui::UiFontId::lft_blue_lite, name);
                panels.push_back({283 - w, (123 + i * 19) / 19, w, 123 % 19 - 12, true});
                captions.push_back(
                    {296 - w, 123 + i * 19, rd::ui::UiFontId::lft_blue_lite, name, false});
            }
        }
        if (credits.prompt) {
            const i32 w = measure_320(rd::ui::UiFontId::lft_mini, credits.prompt);
            captions.push_back({160 - w / 2, 191, rd::ui::UiFontId::lft_mini, credits.prompt, false});
        }
    } else if (page == 24) {
        RdMenuSprite flags[4]{};
        rd_menu_flags(flags, g.flags.data(), lang);
        for (const auto& fl : flags) draw_menu_sprite(ctx, fl, ui_canvas, 3);
        add_caption(-1, 191, 6, "SELECT YOUR LANGUAGE");
    } else if (page == 16 || page == 17) {
        const i32 slot_idx = m.motion.car ? m.preview_slot : m.values[page][0];
        const i32 car_id = m.car_map[static_cast<std::size_t>(std::clamp(slot_idx, 0, 10))];
        const auto art = rd_menu_image(0, car_id);
        if (art.width > 0 && art.offset + static_cast<std::size_t>(art.stride) * art.height <= g.cars.size()) {
            const auto req = rd_menu_preview_sprite(g.preview, 0, m.preview_timer());
            draw_raw_sprite_transformed(
                std::span<const u8>(g.cars).subspan(art.offset), art.width, art.height, art.stride,
                static_cast<f32>(art.origin_x) / 256.0f, static_cast<f32>(art.origin_y) / 256.0f,
                req, ui_canvas, 3);
        }
        draw_menu_sprite(ctx, rd_menu_sprite(g.selection, 32, 122), ui_canvas, 3);
        render_menu_cars_3d(ctx, ui_canvas);
        if (m.selections[23] == 1 && !m.selections[20]) {
            if (const char* msg = rd_menu_message(lang, 5 + 17 - page)) {
                add_caption(-1, 192, 6, msg);
            }
        }
    } else if (page == 19) {
        add_caption(65, 72, m.selected_item == 0 ? 1 : 0, "HOST");
        add_caption(65, 91, m.selected_item == 1 ? 1 : 0, "JOIN");
    } else if (page == 14) {
        const char* label = rd_menu_message(lang, 8);
        const i32 label_w = label ? measure_320(rd::ui::UiFontId::lft_red_lite, label) : 0;
        if (const char* title = rd_menu_message(lang, 7)) add_caption(-1, 10, 1, title);
        if (label) add_caption(24, 29, 0, label);
        if (const char* trk = rd_lobby_track(settings.track_index)) {
            add_caption(label_w + 51, 29, 2, trk);
        }
        const auto& session = m.session;
        if (!session.stage) {
            if (const char* st =
                    rd_menu_message(lang, session.mode == 4 ? 11 : (session.peers ? 10 : 12))) {
                add_caption(-1, 174, 1, st);
            }
        } else if (session.stage == 1 && session.mode == 4) {
            if (const char* st = rd_menu_message(lang, 12)) add_caption(-1, 174, 1, st);
        }
    } else if (page >= 3 && page <= 6) {
        const int first = page < 5 ? 30 : 40;
        const int count = page < 5 ? 4 : 5;
        for (int i = 0; i < count; ++i) {
            if (const char* msg = rd_menu_message(lang, first + i)) {
                add_caption(-1, 70 + i * 19, 3, msg);
            }
        }
    } else {
        RdWidgetPage input{};
        input.fonts = ctx.fonts.system_fonts.data();
        input.lookup = g.lookup.data();
        input.language = lang;
        input.page = page;
        input.selected = m.selected_item;
        input.courses = m.course_count();
        input.championship = m.championship_enabled;
        input.width = 320;
        input.height = 200;
        input.center = 1;
        input.time = static_cast<i32>(ctx.platform.last_frame_time_ms);
        input.editing = m.editing_name ? 1 : (m.binding_key ? 3 : 0);
        std::copy(m.values[static_cast<std::size_t>(page)].begin(),
                  m.values[static_cast<std::size_t>(page)].end(), input.values);
        if (page == 7 || page == 8) {
            std::copy(settings.key_bindings[static_cast<std::size_t>(page - 7)].begin(),
                      settings.key_bindings[static_cast<std::size_t>(page - 7)].end(), input.keys);
        }
        if (page == 12 || page == 13) {
            const auto& pname =
                (page == 12) ? settings.player1_custom_name : settings.player2_custom_name;
            std::copy(pname.begin(), pname.end(), input.name);
            std::copy(m.draft_name.begin(), m.draft_name.end(), input.draft);
        }
        RdWidgetLayer widgets{};
        if (rd_menu_widgets(&input, &widgets)) {
            for (int i = 0; i < widgets.count; ++i) {
                const auto& line = widgets.captions[i];
                const rd::ui::UiFontId p_fid = system_slot_to_ui_font(line.panel_font);
                const i32 pw = line.panel_text ? measure_320(p_fid, line.panel_text) : 0;
                panels.push_back(
                    {line.x - 13, line.y / 19, pw, line.y % 19 - 12, line.secondary != 0});
                if (line.text) {
                    captions.push_back({line.x, line.y, engine_font_id_to_ui_font(ctx, line.font),
                                        line.text, false});
                }
            }
        }
        if (page <= 2) {
            if (const char* msg = rd_menu_message(lang, 47 + page)) add_caption(-1, 70, 3, msg);
        }
        if (m.motion.conflict) {
            captions.clear();
            panels.clear();
            if (const char* msg = rd_menu_message(lang, 0)) add_caption(-1, 90, 1, msg);
        }
        if (page == 21) {
            const i32 trk = std::clamp<i32>(m.values[21][0], 0, 6);
            const i32 mode = std::clamp<i32>(m.values[21][1], 0, 1);
            const auto& scores = settings.track_records[static_cast<std::size_t>(trk)]
                                                       [static_cast<std::size_t>(mode)];
            RdRecordLayer records{};
            rd_record_layer(&records, reinterpret_cast<const char*>(&scores.names),
                            scores.times.data());
            for (const auto& p : records.panels) {
                panels.push_back({p.x, p.cell, p.width, p.offset, p.alternate != 0});
            }
            for (const auto& cap : records.captions) {
                if (cap.text[0] != '\0') {
                    captions.push_back(
                        {cap.x, cap.y, rd::ui::UiFontId::lft_blue_dark, cap.text, true});
                }
            }
        }
    }

    // 4. Composite MENUBKG.DAT stepped bands via MENU.TAB Layer 3
    if (!panels.empty()) {
        band_compositor_.composite_bands(pipeline_, menu_assets_, ui_canvas, 320, 200, panels, 3);
    }

    // 4b. Page 14 lobby cars & player names
    if (!idle && page == 14) {
        const i32 num_r = std::clamp<i32>(settings.num_racers, 0, 8);
        auto is_human = [](i32 t) { return t == 0 || t == 2; };
        int human_count = 0;
        for (i32 i = 0; i < num_r; ++i) {
            if (is_human(settings.driver_types[static_cast<std::size_t>(i)])) ++human_count;
        }
        int slot = 0;
        for (i32 i = 0; i < num_r; ++i) {
            if (!is_human(settings.driver_types[static_cast<std::size_t>(i)])) continue;
            const u32 car = static_cast<u32>(settings.player_car_ids[static_cast<std::size_t>(i)]);
            int lx = 0, ly = 0;
            rd_lobby_position(human_count, slot++, &lx, &ly);
            if (car < g.lobby_cars.size()) {
                draw_menu_sprite(ctx, rd_menu_sprite(g.lobby_cars[car], lx, ly), ui_canvas, 3);
            }
            const auto& name_arr =
                (i == 0) ? settings.player1_custom_name
                         : settings.driver_names[static_cast<std::size_t>(i - 1)];
            const auto nul = std::find(name_arr.begin(), name_arr.end(), '\0');
            const std::string_view name_sv(name_arr.data(),
                                           static_cast<std::size_t>(nul - name_arr.begin()));
            if (!name_sv.empty()) {
                captions.push_back({lx, ly + 22, rd::ui::UiFontId::lft_small, std::string(name_sv),
                                    true});
            }
        }
    }

    // 5. Page 15 Track Select banner AFTER panels
    if (!idle && page == 15) {
        const i32 slot = m.motion.track ? m.preview_slot : m.selected_item;
        const auto art = rd_menu_image(1, slot);
        if (art.width > 0 &&
            art.offset + static_cast<std::size_t>(art.stride) * art.height <= g.tracks.size()) {
            const auto req = rd_menu_preview_sprite(g.preview, 1, m.preview_timer());
            draw_raw_sprite_transformed(
                std::span<const u8>(g.tracks).subspan(art.offset), art.width, art.height,
                art.stride, static_cast<f32>(art.origin_x) / 256.0f,
                static_cast<f32>(art.origin_y) / 256.0f, req, ui_canvas, 3);
        }
    }

    // 6. N_SYSGFX.PIC 4 rounded corners
    if (layers & RD_MENU_CORNERS) {
        const rd::ui::PixelRect corner_box =
            (aspect == rd::ui::BackdropAspect::cover) ? rd::ui::PixelRect{0, 0, fb_w, fb_h}
                                                      : ui_canvas;
        const i32 cscale = std::max<i32>(1, static_cast<i32>(std::lround(fb_h / 240.0)));
        band_compositor_.composite_corners(pipeline_, menu_assets_, corner_box, cscale, 3);
    }

    // 7. Original Ignition circle/iris wave transition (opening / pending page transition)
    bool iris_closed = false;
    if (m.opening_timer > 0.0) {
        const f32 prog = static_cast<f32>(rd_menu_opening_progress(m.opening_timer));
        pipeline_.draw_wave_overlay(backdrop_canvas, prog);
        if (prog <= 0.0f) iris_closed = true;
    } else if (m.pending_callback > 0 && m.pending_callback <= 2) {
        const f32 prog = static_cast<f32>(std::max(
            0.0, (28.8 - m.transition_timers[static_cast<std::size_t>(m.pending_callback - 1)]) *
                         1.7361111111111112 -
                     10.0));
        pipeline_.draw_wave_overlay(backdrop_canvas, prog);
        if (prog <= 0.0f) iris_closed = true;
    }

    // 8. Resolve indexed buffer to target_fbo
    rd::ui::GlIndexedPipeline::ResolveParams rparams{};
    rparams.dst_w = fb_w;
    rparams.dst_h = fb_h;
    rparams.canvas = backdrop_canvas;
    rparams.target_fbo = target_fbo;
    rparams.clear_target = true;
    pipeline_.resolve(rparams);

    // 9. Crisp native-res .LFT text overlay pass (captions + read-only active menu notices)
    text_verts_.clear();
    const f32 sx = static_cast<f32>(ui_canvas.w) / 320.0f;
    const f32 sy = static_cast<f32>(ui_canvas.h) / 200.0f;

    auto emit_lft_string = [&](i32 x_320, i32 y_320, rd::ui::UiFontId fid, std::string_view sv,
                               bool centered) {
        if (sv.empty()) return;
        const auto* lft = menu_assets_.lft_font(fid);
        const u16 px = (lft && lft->spacing > 0) ? lft->spacing : 15;
        f32 draw_x = static_cast<f32>(x_320);
        if (centered) {
            const Clay_Dimensions dim = font_atlas_.measure_text(fid, px, 0, 0, sv, true);
            draw_x -= dim.width * 0.5f;
        }
        glyph_scratch_.clear();
        font_atlas_.layout_glyphs(fid, px, 0, draw_x, static_cast<f32>(y_320), sv, glyph_scratch_,
                                  true);
        for (const auto& q : glyph_scratch_) {
            if (!q.is_rgba || q.texture != font_atlas_.lft_texture()) continue;
            const f32 x0 = static_cast<f32>(ui_canvas.x) + q.x0 * sx;
            const f32 y0 = static_cast<f32>(ui_canvas.y) + q.y0 * sy;
            const f32 x1 = static_cast<f32>(ui_canvas.x) + q.x1 * sx;
            const f32 y1 = static_cast<f32>(ui_canvas.y) + q.y1 * sy;
            const TextVert v0{x0, y0, q.u0, q.v0, 1, 1, 1, 1, 1};
            const TextVert v1{x1, y0, q.u1, q.v0, 1, 1, 1, 1, 1};
            const TextVert v2{x1, y1, q.u1, q.v1, 1, 1, 1, 1, 1};
            const TextVert v3{x0, y1, q.u0, q.v1, 1, 1, 1, 1, 1};
            text_verts_.push_back(v0);
            text_verts_.push_back(v1);
            text_verts_.push_back(v2);
            text_verts_.push_back(v0);
            text_verts_.push_back(v2);
            text_verts_.push_back(v3);
        }
    };

    for (const auto& cap : captions) {
        emit_lft_string(cap.x, cap.y, cap.font, cap.text, cap.centered);
    }

    // Read-only active menu notices
    i32 notice_y = 6;
    for (int i = 0; i < 10; ++i) {
        if (m.notices.timeout[i] > 0.0 && m.notices.text[i][0] != '\0') {
            const std::string_view nsv(m.notices.text[i]);
            emit_lft_string(160, notice_y, rd::ui::UiFontId::lft_red_dark, nsv, true);
            notice_y += 16;
        }
    }

    if (!iris_closed) {
        render_text_pass(fb_w, fb_h, target_fbo);
    }
    return true;
}

} // namespace rd::enhanced
