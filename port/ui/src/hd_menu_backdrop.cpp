#include <rd/ui/hd_menu_backdrop.hpp>

#include <rd/assets/tfx_patch.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/ui/glide_materials.hpp>
#include <rd/core/foundation/chunk_reader.hpp>
#include <rd/core/gfx/lisa/lisa_packets.h>
#include <rd/core/gfx/menu_script.h>
#include <rd/core/gfx/menu_widgets.h>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace rd::ui {
namespace {

const char* kProcVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
out vec2 vUv;
void main() {
    vUv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kProcFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform vec2 uResolution;
uniform float uTime;
out vec4 FragColor;

void main() {
    vec2 uv = vUv;
    float aspect = uResolution.x / max(1.0, uResolution.y);
    vec2 p = vec2((uv.x - 0.5) * aspect, uv.y - 0.5);

    // Dark metallic slate gradient
    vec3 topCol = vec3(0.05, 0.07, 0.11);
    vec3 midCol = vec3(0.11, 0.13, 0.19);
    vec3 botCol = vec3(0.04, 0.04, 0.07);
    vec3 col = mix(botCol, topCol, smoothstep(0.0, 1.0, uv.y));
    float horizon = 0.42;
    float hDist = abs(uv.y - horizon);
    col += vec3(0.42, 0.07, 0.06) * exp(-hDist * 10.0) * 0.75;
    col += vec3(0.95, 0.72, 0.16) * exp(-hDist * 28.0) * 0.35;

    // Perspective racing grid below horizon
    if (uv.y < horizon) {
        float depth = 1.0 / max(0.025, horizon - uv.y);
        float gx = p.x * depth * 0.9;
        float gz = depth * 0.65 - uTime * 2.8;
        float lx = abs(fract(gx + 0.5) - 0.5);
        float lz = abs(fract(gz + 0.5) - 0.5);
        float gridX = 1.0 - smoothstep(0.015, 0.055, lx);
        float gridZ = 1.0 - smoothstep(0.015, 0.055, lz);
        float grid = max(gridX, gridZ);
        float fade = smoothstep(0.0, 0.32, horizon - uv.y) * exp(-depth * 0.08);
        vec3 gridCol = mix(vec3(0.75, 0.14, 0.12), vec3(1.0, 0.80, 0.22), 0.35 + 0.35 * sin(uTime * 1.2 + gx * 0.5));
        col += gridCol * grid * fade * 0.65;
    } else {
        // Subtle metallic diagonal scan sheen above horizon
        float sweep = sin((p.x * 3.0 + p.y * 5.0) - uTime * 0.9) * 0.5 + 0.5;
        col = mix(col, midCol, 0.25 * sweep);
    }

    // Gentle vignette
    float vig = 1.0 - dot(p * vec2(0.55, 0.9), p * vec2(0.55, 0.9));
    col *= clamp(vig, 0.45, 1.0);
    FragColor = vec4(col, 1.0);
}
)GLSL";

} // namespace

HdMenuBackdrop::~HdMenuBackdrop() {
    shutdown_gl();
}

bool HdMenuBackdrop::init_gl(const GlApi& api, std::string* error) {
    shutdown_gl();
    gl_ = &api;

    proc_prog_ = link_gl_program(api, kProcVert, kProcFrag, error);
    if (!proc_prog_) {
        gl_ = nullptr;
        return false;
    }
    proc_u_res_ = api.GetUniformLocation(proc_prog_, "uResolution");
    proc_u_time_ = api.GetUniformLocation(proc_prog_, "uTime");

    static constexpr f32 kQuad[12] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f,  1.0f,
    };

    api.GenVertexArrays(1, &proc_vao_);
    api.GenBuffers(1, &proc_vbo_);
    api.BindVertexArray(proc_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, proc_vbo_);
    api.BufferData(GL_ARRAY_BUFFER, sizeof(kQuad), kQuad, GL_STATIC_DRAW);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(f32), nullptr);
    api.BindVertexArray(0);
    return true;
}

void HdMenuBackdrop::shutdown_gl() {
    if (!gl_) return;
    if (proc_vbo_) gl_->DeleteBuffers(1, &proc_vbo_);
    if (proc_vao_) gl_->DeleteVertexArrays(1, &proc_vao_);
    if (proc_prog_) gl_->DeleteProgram(proc_prog_);
    proc_vbo_ = proc_vao_ = proc_prog_ = 0;
    proc_u_res_ = proc_u_time_ = -1;
    gl_ = nullptr;
}

void HdMenuBackdrop::unload_assets() {
    clear_tfx_patch();
    assets_loaded_ = false;
    pfm_data_.clear();
    menu_tab_.clear();
    canada_shd_.clear();
    transparent_.clear();
    textures_.sheets.clear();
    sequences_.clear();
    frames_.clear();
    triangles_.clear();
    quads_.clear();
    coordinates_.clear();
    prims_.clear();
    sequence_ = 0;
    offset_ = 0;
    phase_ = 0.0;
    current_frame_ = 0;
}

bool HdMenuBackdrop::load_assets(hal::IFileSystem& files, std::string* error) {
    unload_assets();

    auto fail = [&](std::string_view what) -> bool {
        unload_assets();
        if (error) *error = "HdMenuBackdrop failed loading: " + std::string(what);
        return false;
    };

    const std::string root = "BALTAZAR/DATA/";
    std::vector<u8> bytes;
    if (!files.read_file(root + "DEFAULT.PSQ", bytes) ||
        !formats::load_psq_file(bytes, sequences_) || sequences_.empty()) {
        return fail(root + "DEFAULT.PSQ");
    }
    if (!files.read_file(root + "TEST.PFM", pfm_data_) || pfm_data_.empty()) {
        return fail(root + "TEST.PFM");
    }

    // Pad each .TEX bank separately with rd_script_page_count and load each 64 KB page
    // into its own sheet slot (matching MenuBackdrop::load in port/core/src/menu/backdrop.cpp).
    u32 slot = 0;
    for (const char* name :
         {"CANADA", "CARS", "DIVSPR", "LIGHT", "SMOKE", "DARKSMOK", "BOOM", "EXSMOKE"}) {
        const std::string path = root + "TEXTURES/" + name + ".TEX";
        if (!files.read_file(path, bytes) || bytes.empty()) return fail(path);
        const u32 pages = rd_script_page_count(static_cast<i32>(
            std::min<std::size_t>(bytes.size(), 0x7fffffffu)));
        bytes.resize(static_cast<std::size_t>(pages) * 65536u, 0);
        for (std::size_t i = 0; i < bytes.size(); i += 65536u) {
            if (!textures_.generate_mipmaps(slot++, std::span<const u8>(bytes).subspan(i, 65536u),
                                            0)) {
                return fail(path);
            }
        }
    }

    if (!files.read_file(root + "MENU.COL", bytes) || !formats::load_col_palette(bytes, palette_)) {
        return fail(root + "MENU.COL");
    }
    if (!files.read_file(root + "MENU.TAB", menu_tab_) || menu_tab_.size() != 65536u) {
        return fail(root + "MENU.TAB");
    }
    if (!files.read_file("LEVELS/CANADA/CANADA.SHD", canada_shd_) || canada_shd_.size() != 65536u) {
        return fail("LEVELS/CANADA/CANADA.SHD");
    }
    transparent_.resize(65536u);
    rd_script_blend(transparent_.data());

    BinaryReader input(pfm_data_);
    std::span<const u8> points;
    i32 command_bytes = 0;
    i32 point_bytes = 0;
    for (;;) {
        u32 tag = 0, length = 0;
        if (!input.read_u32_le(tag) || !input.read_u32_le(length) || input.remaining() < length) {
            return fail("TEST.PFM chunk header");
        }
        const auto body = std::span<const u8>(pfm_data_).subspan(input.tell(), length);
        input.skip(length);
        if (tag == 0x7878696cu) break; // lixx
        switch (tag) {
        case 0x3130696cu: // li01
            if (length % 4u != 0u) return fail("TEST.PFM li01");
            rd_script_size_b(&point_bytes, length);
            points = body;
            break;
        case 0x3030696cu: // li00
            rd_script_size_a(&command_bytes, length);
            frames_.push_back({points, body});
            break;
        case 0x3230696cu: // li02
            if (length % 16u != 0u) return fail("TEST.PFM li02");
            triangles_.resize((length / 16u) * 7u);
            rd_script_triangles(body.data(), length / 16u, triangles_.data());
            break;
        case 0x3330696cu: // li03
            if (length % 16u != 0u) return fail("TEST.PFM li03");
            quads_.resize((length / 16u) * 8u);
            rd_script_quads(body.data(), length / 16u, quads_.data());
            break;
        default:
            return fail("TEST.PFM unknown chunk");
        }
    }

    for (const auto& s : sequences_) {
        if (s.start_frame < 0 || s.frame_count <= 0 ||
            static_cast<std::size_t>(s.start_frame) + static_cast<std::size_t>(s.frame_count) >
                frames_.size()) {
            return fail("DEFAULT.PSQ sequence bounds");
        }
    }

    prims_.reserve(static_cast<std::size_t>(std::max(1, command_bytes)) / 16u + 64u);
    coordinates_.reserve(static_cast<std::size_t>(std::max(1, point_bytes)) / sizeof(u32));

    sequence_ = 0;
    offset_ = 0;
    phase_ = 0.0;
    const u32 first_frame = static_cast<u32>(sequences_[0].start_frame);
    if (!decode_frame(first_frame)) {
        return fail("TEST.PFM initial frame decode");
    }
    current_frame_ = first_frame;
    assets_loaded_ = true;
    return true;
}

bool HdMenuBackdrop::apply_tfx_patch(const rd::assets::TfxPatchBundle& bundle) {
    if (!assets_loaded_ || !bundle.loaded) return false;
    gfx::LisaTextures composed;
    if (!rd::assets::compose_menu_tfx_textures(textures_, bundle, composed)) {
        return false;
    }
    tfx_textures_ = std::move(composed);
    has_tfx_textures_ = true;
    return true;
}

void HdMenuBackdrop::clear_tfx_patch() noexcept {
    has_tfx_textures_ = false;
    tfx_textures_.sheets.clear();
}

bool HdMenuBackdrop::decode_frame(u32 frame_idx) {
    if (frame_idx >= frames_.size()) return false;
    const FrameSlice& frame = frames_[frame_idx];
    prims_.clear();
    coordinates_.resize(frame.points.size() / 2u);
    rd_script_points(frame.points.data(), static_cast<u32>(coordinates_.size()),
                     coordinates_.data());

    auto submit = [](void* context, const RdScriptPacket* p) -> int {
        auto& self = *static_cast<HdMenuBackdrop*>(context);
        DecodedPrim prim{};
        prim.opcode = static_cast<u8>(p->opcode);
        prim.color = static_cast<u8>(p->color & 255u);
        prim.shading = static_cast<u16>(p->shading & 0xffffu);
        for (int i = 0; i < 6; ++i) {
            prim.xy[static_cast<std::size_t>(i)] = static_cast<i32>(p->xy[i]);
        }
        u32 table = p->lookup;
        if (p->opcode == 7u) {
            if (p->record >= self.quads_.size() / 8u) return 0;
            const u32* q = self.quads_.data() + static_cast<std::size_t>(p->record) * 8u;
            prim.half_u = static_cast<i32>(q[0]);
            prim.half_v = static_cast<i32>(q[1]);
            for (int i = 0; i < 4; ++i) {
                prim.uv[static_cast<std::size_t>(i)] = static_cast<i32>(q[2 + i]);
            }
            prim.sheet = static_cast<i32>(q[6]);
            table = q[7];
            prim.width = static_cast<i32>(p->width);
            prim.height = static_cast<i32>(p->height);
        } else if (p->opcode == 17u || p->opcode == 18u) {
            if (p->record >= self.triangles_.size() / 7u) return 0;
            const u32* t = self.triangles_.data() + static_cast<std::size_t>(p->record) * 7u;
            for (int i = 0; i < 6; ++i) {
                prim.uv[static_cast<std::size_t>(i)] = static_cast<i32>(t[i]);
            }
            prim.sheet = static_cast<i32>(t[6]);
        }
        if (p->opcode == 7u || p->opcode == 18u || p->opcode == 19u) {
            if (table > 1u) return 0;
            prim.table = static_cast<u8>(table);
        }
        self.prims_.push_back(prim);
        return 1;
    };

    return rd_script_build(frame.commands.data(), static_cast<u32>(frame.commands.size()),
                           coordinates_.data(), static_cast<u32>(frame.points.size() / 4u), this,
                           submit) != 0;
}

void HdMenuBackdrop::advance(f64 delta_seconds) {
    const f64 clamped = std::clamp(delta_seconds, 0.0, 0.25);
    proc_time_ += static_cast<f32>(clamped);
    if (!assets_loaded_ || sequences_.empty()) return;
    if (!rd_menu_advance_script(&phase_, clamped * 36.0)) return;
    const auto& s = sequences_[static_cast<std::size_t>(sequence_)];
    const u32 next_frame = rd_script_next(s.start_frame, s.frame_count,
                                          static_cast<i32>(sequences_.size()), &sequence_,
                                          &offset_);
    if (decode_frame(next_frame)) {
        current_frame_ = next_frame;
    }
}

PixelRect HdMenuBackdrop::compute_canvas(i32 fb_w, i32 fb_h, BackdropAspect aspect) const noexcept {
    if (fb_w <= 0 || fb_h <= 0) return {0, 0, 0, 0};
    if (aspect == BackdropAspect::cover) {
        return {0, 0, fb_w, fb_h};
    }
    const i32 unit = std::min(fb_w / 4, fb_h / 3);
    if (unit <= 0) return {0, 0, 0, 0};
    const i32 dw = unit * 4;
    const i32 dh = unit * 3;
    return {(fb_w - dw) / 2, (fb_h - dh) / 2, dw, dh};
}

bool HdMenuBackdrop::render_indexed(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h,
                                    BackdropAspect aspect,
                                    std::span<const HdPageBinding> hd_pages,
                                    GlideRenderOptions glide) {
    if (!assets_loaded_ || fb_w <= 0 || fb_h <= 0) return false;
    const PixelRect canvas = compute_canvas(fb_w, fb_h, aspect);
    if (canvas.w <= 0 || canvas.h <= 0) return false;

    const bool use_3dfx_effects = glide.effects_enabled && has_tfx_textures_;
    if (!pipeline.begin_frame(fb_w, fb_h)) return false;
    pipeline.sync_sheets(use_3dfx_effects ? tfx_textures_ : textures_);
    pipeline.sync_palette(palette_);
    pipeline.sync_luts({menu_tab_, canada_shd_, transparent_, menu_tab_});
    if (use_3dfx_effects || glide.bilinear_filter) {
        pipeline.set_glide_state({use_3dfx_effects, glide.bilinear_filter});
    }
    if (!hd_pages.empty()) {
        pipeline.set_hd_pages(hd_pages);
    }

    // Compute mapping from 8.8 fixed-point 320x200 space into viewport-local NDC.
    f64 ox = 0.0, oy = 0.0, vw = static_cast<f64>(canvas.w), vh = static_cast<f64>(canvas.h);
    f64 vp_w = static_cast<f64>(canvas.w);
    f64 vp_h = static_cast<f64>(canvas.h);
    PixelRect vp = canvas;
    bool use_scissor = true;

    if (aspect == BackdropAspect::cover) {
        vp = {0, 0, fb_w, fb_h};
        vp_w = static_cast<f64>(fb_w);
        vp_h = static_cast<f64>(fb_h);
        if (fb_w * 3 >= fb_h * 4) {
            vw = static_cast<f64>(fb_w);
            vh = vw * 0.75;
        } else {
            vh = static_cast<f64>(fb_h);
            vw = vh * (4.0 / 3.0);
        }
        ox = (vp_w - vw) * 0.5;
        oy = (vp_h - vh) * 0.5;
        use_scissor = false;
    }

    pipeline.set_viewport_top_down(vp, use_scissor);
    pipeline.clear_viewport(0, 0);

    const f64 inv_x = 1.0 / (320.0 * 256.0);
    const f64 inv_y = 1.0 / (200.0 * 256.0);
    auto to_px = [&](i32 x_fp8, i32 y_fp8) -> std::pair<f64, f64> {
        return {ox + static_cast<f64>(x_fp8) * inv_x * vw,
                oy + static_cast<f64>(y_fp8) * inv_y * vh};
    };
    auto make_vert_px = [&](f64 px, f64 py, f32 u, f32 v, i32 mode, i32 lut_id, i32 byte_off,
                            i32 flags) -> IndexedVertex {
        return {
            static_cast<f32>((px / vp_w) * 2.0 - 1.0),
            static_cast<f32>(1.0 - (py / vp_h) * 2.0),
            0.0f,
            1.0f,
            u,
            v,
            mode,
            lut_id,
            byte_off,
            flags,
        };
    };
    auto make_vert = [&](i32 x_fp8, i32 y_fp8, f32 u, f32 v, i32 mode, i32 lut_id, i32 byte_off,
                         i32 flags) -> IndexedVertex {
        const auto [px, py] = to_px(x_fp8, y_fp8);
        return make_vert_px(px, py, u, v, mode, lut_id, byte_off, flags);
    };

    const f64 line_half = std::clamp(vh / 800.0, 0.65, 3.0);
    u32 next_gid = 1;

    pipeline.begin_painter_batch(vp, prims_.size() * 2u);
    for (const auto& p : prims_) {
        switch (p.opcode) {
        case 7: {
            if (!pipeline.has_sheet(p.sheet)) continue;
            RdQuadCorner corners[6]{};
            rd_quad_triangles(p.xy[0], p.xy[1], p.half_u, p.half_v, p.uv.data(), p.width, 0, 0,
                              p.height, corners);
            const i32 byte_off = pipeline.sheet_base_byte(p.sheet);
            i32 mode = (p.table == 1u) ? 3 : 4;
            i32 lut_id = (p.table == 1u) ? 2 : 1;
            if (use_3dfx_effects) {
                const i32 uc = (p.uv[0] + p.uv[2]) / 2;
                const i32 vc = (p.uv[1] + p.uv[3]) / 2;
                const auto mat = classify_glide_menu_quad(p.sheet, uc, vc);
                switch (mat.kind) {
                case GlideBlendKind::additive: mode = 7; lut_id = mat.alpha; break;
                case GlideBlendKind::darken: mode = 8; lut_id = mat.alpha; break;
                case GlideBlendKind::translucent: mode = 6; lut_id = mat.alpha; break;
                case GlideBlendKind::cutout:
                case GlideBlendKind::opaque: mode = 3; lut_id = 2; break;
                default: mode = 6; lut_id = 0x7F; break;
                }
            }
            const u32 gid = (mode >= 4) ? next_gid++ : 0u;
            for (int base : {0, 3}) {
                const auto& c0 = corners[base + 0];
                const auto& c1 = corners[base + 1];
                const auto& c2 = corners[base + 2];
                pipeline.submit_painter_tri(
                    make_vert(static_cast<i32>(c0.x), static_cast<i32>(c0.y), c0.u / 256.0f,
                              c0.v / 256.0f, mode, lut_id, byte_off, 2),
                    make_vert(static_cast<i32>(c1.x), static_cast<i32>(c1.y), c1.u / 256.0f,
                              c1.v / 256.0f, mode, lut_id, byte_off, 2),
                    make_vert(static_cast<i32>(c2.x), static_cast<i32>(c2.y), c2.u / 256.0f,
                              c2.v / 256.0f, mode, lut_id, byte_off, 2),
                    gid);
            }
            break;
        }
        case 11: {
            const auto [ax, ay] = to_px(p.xy[0], p.xy[1]);
            const auto [bx, by] = to_px(p.xy[2], p.xy[3]);
            const f64 dx = bx - ax;
            const f64 dy = by - ay;
            const f64 len = std::hypot(dx, dy);
            if (len < 1e-4) continue;
            const f64 nx = (-dy / len) * line_half;
            const f64 ny = (dx / len) * line_half;
            const f32 shade_u = static_cast<f32>((p.shading >> 8) & 255u);
            const f32 col_v = static_cast<f32>(p.color);
            const IndexedVertex v0 = make_vert_px(ax + nx, ay + ny, shade_u, col_v, 1, 0, 0, 2);
            const IndexedVertex v1 = make_vert_px(bx + nx, by + ny, shade_u, col_v, 1, 0, 0, 2);
            const IndexedVertex v2 = make_vert_px(bx - nx, by - ny, shade_u, col_v, 1, 0, 0, 2);
            const IndexedVertex v3 = make_vert_px(ax - nx, ay - ny, shade_u, col_v, 1, 0, 0, 2);
            pipeline.submit_painter_tri(v0, v1, v2, 0);
            pipeline.submit_painter_tri(v0, v2, v3, 0);
            break;
        }
        case 15: {
            const f32 shade_u = static_cast<f32>((p.shading >> 8) & 255u);
            const f32 col_v = static_cast<f32>(p.color);
            pipeline.submit_painter_tri(
                make_vert(p.xy[0], p.xy[1], shade_u, col_v, 1, 0, 0, 1),
                make_vert(p.xy[2], p.xy[3], shade_u, col_v, 1, 0, 0, 1),
                make_vert(p.xy[4], p.xy[5], shade_u, col_v, 1, 0, 0, 1), 0);
            break;
        }
        case 17: {
            if (!pipeline.has_sheet(p.sheet)) continue;
            const i32 byte_off = pipeline.sheet_base_byte(p.sheet);
            i32 mode = 2;
            i32 lut_id = 0;
            i32 flags = 1;
            u32 gid = 0u;
            if (use_3dfx_effects) {
                const i32 uc = (p.uv[0] + p.uv[2] + p.uv[4]) / 3;
                const i32 vc = (p.uv[1] + p.uv[3] + p.uv[5]) / 3;
                const auto mat = classify_glide_menu_triangle(p.sheet, uc, vc, p.opcode, p.table);
                switch (mat.kind) {
                case GlideBlendKind::cutout: mode = 3; lut_id = 2; flags = 2; break;
                case GlideBlendKind::translucent: mode = 6; lut_id = mat.alpha; flags = 2; gid = next_gid++; break;
                case GlideBlendKind::additive: mode = 7; lut_id = mat.alpha; flags = 2; gid = next_gid++; break;
                default: mode = 2; lut_id = 0; flags = 1; break;
                }
            }
            pipeline.submit_painter_tri(
                make_vert(p.xy[0], p.xy[1], p.uv[0] / 256.0f, p.uv[1] / 256.0f, mode, lut_id,
                          byte_off, flags),
                make_vert(p.xy[2], p.xy[3], p.uv[2] / 256.0f, p.uv[3] / 256.0f, mode, lut_id,
                          byte_off, flags),
                make_vert(p.xy[4], p.xy[5], p.uv[4] / 256.0f, p.uv[5] / 256.0f, mode, lut_id,
                          byte_off, flags),
                gid);
            break;
        }
        case 18: {
            if (!pipeline.has_sheet(p.sheet)) continue;
            const i32 byte_off = pipeline.sheet_base_byte(p.sheet);
            i32 mode = (p.table == 1u) ? 3 : 4;
            i32 lut_id = (p.table == 1u) ? 2 : 1;
            i32 flags = 2;
            if (use_3dfx_effects) {
                const i32 uc = (p.uv[0] + p.uv[2] + p.uv[4]) / 3;
                const i32 vc = (p.uv[1] + p.uv[3] + p.uv[5]) / 3;
                const auto mat = classify_glide_menu_triangle(p.sheet, uc, vc, p.opcode, p.table);
                switch (mat.kind) {
                case GlideBlendKind::opaque: mode = 2; lut_id = 0; flags = 1; break;
                case GlideBlendKind::cutout: mode = 3; lut_id = 2; flags = 2; break;
                case GlideBlendKind::translucent: mode = 6; lut_id = mat.alpha; flags = 2; break;
                case GlideBlendKind::additive: mode = 7; lut_id = mat.alpha; flags = 2; break;
                default: break;
                }
            }
            const u32 gid = (mode >= 4) ? next_gid++ : 0u;
            pipeline.submit_painter_tri(
                make_vert(p.xy[0], p.xy[1], p.uv[0] / 256.0f, p.uv[1] / 256.0f, mode, lut_id,
                          byte_off, flags),
                make_vert(p.xy[2], p.xy[3], p.uv[2] / 256.0f, p.uv[3] / 256.0f, mode, lut_id,
                          byte_off, flags),
                make_vert(p.xy[4], p.xy[5], p.uv[4] / 256.0f, p.uv[5] / 256.0f, mode, lut_id,
                          byte_off, flags),
                gid);
            break;
        }
        case 19: {
            i32 mode = 5;
            i32 lut_id = (p.table == 0u) ? 1 : 2;
            const f32 col_u = static_cast<f32>(p.color);
            if (use_3dfx_effects) {
                i32 argb = 0;
                if (glide_shadow_translucent_color(p.color, palette_, argb)) {
                    mode = 9;
                    lut_id = argb;
                }
            }
            const u32 gid = next_gid++;
            pipeline.submit_painter_tri(
                make_vert(p.xy[0], p.xy[1], col_u, 0.0f, mode, lut_id, 0, 2),
                make_vert(p.xy[2], p.xy[3], col_u, 0.0f, mode, lut_id, 0, 2),
                make_vert(p.xy[4], p.xy[5], col_u, 0.0f, mode, lut_id, 0, 2), gid);
            break;
        }
        default:
            break;
        }
    }
    pipeline.end_painter_batch();
    pipeline.disable_scissor();
    return true;
}

void HdMenuBackdrop::resolve_backdrop(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h,
                                      BackdropAspect aspect, GLuint target_fbo) {
    GlIndexedPipeline::ResolveParams params{};
    params.dst_w = fb_w;
    params.dst_h = fb_h;
    params.canvas = compute_canvas(fb_w, fb_h, aspect);
    params.divider_x0 = 0;
    params.divider_x1 = 0;
    params.cover_crop = false;
    params.target_fbo = target_fbo;
    params.clear_target = true;
    pipeline.resolve(params);
}

void HdMenuBackdrop::render_procedural_fallback(i32 fb_w, i32 fb_h, GLuint target_fbo) {
    if (!gl_ || !proc_prog_ || fb_w <= 0 || fb_h <= 0) return;

    gl_->BindFramebuffer(GL_FRAMEBUFFER, target_fbo);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->Viewport(0, 0, fb_w, fb_h);

    gl_->UseProgram(proc_prog_);
    gl_->Uniform2f(proc_u_res_, static_cast<f32>(fb_w), static_cast<f32>(fb_h));
    gl_->Uniform1f(proc_u_time_, proc_time_);
    gl_->BindVertexArray(proc_vao_);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);

    gl_->BindVertexArray(0);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
}

void HdMenuBackdrop::render(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h, BackdropAspect aspect,
                            GLuint target_fbo) {
    if (assets_loaded_) {
        if (render_indexed(pipeline, fb_w, fb_h, aspect)) {
            resolve_backdrop(pipeline, fb_w, fb_h, aspect, target_fbo);
            return;
        }
    }
    render_procedural_fallback(fb_w, fb_h, target_fbo);
}

} // namespace rd::ui
