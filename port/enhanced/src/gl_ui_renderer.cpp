#include <rd/enhanced/gl_ui_renderer.hpp>

#include <rd/ui/widgets.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace rd::enhanced {
namespace {

// Standard compact 8x8 ASCII bitmap glyphs for 32..126 (used by F3 PerfOverlay sparkline).
constexpr std::array<std::array<u8, 8>, 95> kFont8x8 = {{
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // ' '
    {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00}, // '!'
    {0x36, 0x36, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00}, // '"'
    {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00}, // '#'
    {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00}, // '$'
    {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00}, // '%'
    {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00}, // '&'
    {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00}, // '\''
    {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00}, // '('
    {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00}, // ')'
    {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00}, // '*'
    {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00}, // '+'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // ','
    {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00}, // '-'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // '.'
    {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00}, // '/'
    {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00}, // '0'
    {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00}, // '1'
    {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00}, // '2'
    {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00}, // '3'
    {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00}, // '4'
    {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00}, // '5'
    {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00}, // '6'
    {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00}, // '7'
    {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00}, // '8'
    {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00}, // '9'
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // ':'
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // ';'
    {0x18, 0x0C, 0x06, 0x03, 0x06, 0x0C, 0x18, 0x00}, // '<'
    {0x00, 0x00, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00}, // '='
    {0x06, 0x0C, 0x18, 0x30, 0x18, 0x0C, 0x06, 0x00}, // '>'
    {0x1E, 0x33, 0x30, 0x18, 0x0C, 0x00, 0x0C, 0x00}, // '?'
    {0x3E, 0x63, 0x7B, 0x7B, 0x7B, 0x03, 0x1E, 0x00}, // '@'
    {0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00}, // 'A'
    {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00}, // 'B'
    {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00}, // 'C'
    {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00}, // 'D'
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00}, // 'E'
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00}, // 'F'
    {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00}, // 'G'
    {0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00}, // 'H'
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'I'
    {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00}, // 'J'
    {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00}, // 'K'
    {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00}, // 'L'
    {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00}, // 'M'
    {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00}, // 'N'
    {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00}, // 'O'
    {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00}, // 'P'
    {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00}, // 'Q'
    {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00}, // 'R'
    {0x1E, 0x33, 0x07, 0x0E, 0x38, 0x33, 0x1E, 0x00}, // 'S'
    {0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'T'
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00}, // 'U'
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // 'V'
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // 'W'
    {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00}, // 'X'
    {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00}, // 'Y'
    {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00}, // 'Z'
    {0x1E, 0x06, 0x06, 0x06, 0x06, 0x06, 0x1E, 0x00}, // '['
    {0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00}, // '\\'
    {0x1E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x1E, 0x00}, // ']'
    {0x08, 0x1C, 0x36, 0x63, 0x00, 0x00, 0x00, 0x00}, // '^'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}, // '_'
    {0x0C, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}, // '`'
    {0x00, 0x00, 0x1E, 0x30, 0x3E, 0x33, 0x6E, 0x00}, // 'a'
    {0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3B, 0x00}, // 'b'
    {0x00, 0x00, 0x1E, 0x33, 0x03, 0x33, 0x1E, 0x00}, // 'c'
    {0x38, 0x30, 0x30, 0x3E, 0x33, 0x33, 0x6E, 0x00}, // 'd'
    {0x00, 0x00, 0x1E, 0x33, 0x3F, 0x03, 0x1E, 0x00}, // 'e'
    {0x1C, 0x36, 0x06, 0x0F, 0x06, 0x06, 0x0F, 0x00}, // 'f'
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // 'g'
    {0x07, 0x06, 0x36, 0x6E, 0x66, 0x66, 0x67, 0x00}, // 'h'
    {0x0C, 0x00, 0x0E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'i'
    {0x30, 0x00, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E}, // 'j'
    {0x07, 0x06, 0x66, 0x36, 0x1E, 0x36, 0x67, 0x00}, // 'k'
    {0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'l'
    {0x00, 0x00, 0x33, 0x7F, 0x7F, 0x6B, 0x63, 0x00}, // 'm'
    {0x00, 0x00, 0x1F, 0x33, 0x33, 0x33, 0x33, 0x00}, // 'n'
    {0x00, 0x00, 0x1E, 0x33, 0x33, 0x33, 0x1E, 0x00}, // 'o'
    {0x00, 0x00, 0x3B, 0x66, 0x66, 0x3E, 0x06, 0x0F}, // 'p'
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x78}, // 'q'
    {0x00, 0x00, 0x3B, 0x6E, 0x66, 0x06, 0x0F, 0x00}, // 'r'
    {0x00, 0x00, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x00}, // 's'
    {0x08, 0x0C, 0x3E, 0x0C, 0x0C, 0x2C, 0x18, 0x00}, // 't'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x6E, 0x00}, // 'u'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // 'v'
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x7F, 0x36, 0x00}, // 'w'
    {0x00, 0x00, 0x63, 0x36, 0x1C, 0x36, 0x63, 0x00}, // 'x'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // 'y'
    {0x00, 0x00, 0x3F, 0x19, 0x0C, 0x26, 0x3F, 0x00}, // 'z'
    {0x38, 0x0C, 0x0C, 0x07, 0x0C, 0x0C, 0x38, 0x00}, // '{'
    {0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00}, // '|'
    {0x07, 0x0C, 0x0C, 0x38, 0x0C, 0x0C, 0x07, 0x00}, // '}'
    {0x6E, 0x3B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // '~'
}};

const char* kUiVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aUseTex;
uniform vec2 uScreen;
out vec2 vUv;
out vec4 vColor;
out float vUseTex;
void main() {
    vec2 ndc = (aPos / uScreen) * 2.0 - 1.0;
    gl_Position = vec4(ndc.x, -ndc.y, 0.0, 1.0);
    vUv = aUv;
    vColor = aColor;
    vUseTex = aUseTex;
}
)GLSL";

const char* kUiFrag = R"GLSL(#version 330 core
in vec2 vUv;
in vec4 vColor;
in float vUseTex;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    float alpha = (vUseTex > 0.5) ? texture(uTex, vUv).r : 1.0;
    FragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)GLSL";

bool point_in_box(const Clay_BoundingBox& bb, float mx, float my) noexcept {
    return bb.width > 0.0f && bb.height > 0.0f && mx >= bb.x && mx <= bb.x + bb.width &&
           my >= bb.y && my <= bb.y + bb.height;
}

} // namespace

GlUiRenderer::~GlUiRenderer() {
    shutdown();
}

void GlUiRenderer::shutdown() {
    clay_renderer_.shutdown();
    font_atlas_.shutdown();
    clay_.shutdown();
    blitter_.shutdown();
    menu_assets_ = nullptr;
    cached_settings_w_ = cached_settings_h_ = 0;
    cached_net_w_ = cached_net_h_ = 0;
    if (!gl_) return;
    if (font_tex_) gl_->DeleteTextures(1, &font_tex_);
    if (ui_vbo_) gl_->DeleteBuffers(1, &ui_vbo_);
    if (ui_vao_) gl_->DeleteVertexArrays(1, &ui_vao_);
    if (ui_prog_) gl_->DeleteProgram(ui_prog_);
    font_tex_ = ui_vbo_ = ui_vao_ = ui_prog_ = 0;
    gl_ = nullptr;
}

bool GlUiRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    if (!blitter_.init(api, error)) return false;
    if (!clay_renderer_.init(api, error)) return false;

    font_atlas_.init_cpu(menu_assets_);
    if (!font_atlas_.init_gl(api, error)) return false;

    if (!clay_.init(1280.0f, 720.0f)) {
        if (error) *error = "GlUiRenderer ClayContext::init failed";
        return false;
    }
    clay_.set_measure_text_fn(&rd::ui::UiFontAtlas::clay_measure_text, &font_atlas_);

    ui_prog_ = rd::ui::link_gl_program(api, kUiVert, kUiFrag, error);
    if (!ui_prog_) return false;
    ui_u_screen_ = api.GetUniformLocation(ui_prog_, "uScreen");
    ui_u_tex_ = api.GetUniformLocation(ui_prog_, "uTex");

    api.GenVertexArrays(1, &ui_vao_);
    api.GenBuffers(1, &ui_vbo_);
    api.BindVertexArray(ui_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, ui_vbo_);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, x)));
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, u)));
    api.EnableVertexAttribArray(2);
    api.VertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, r)));
    api.EnableVertexAttribArray(3);
    api.VertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            reinterpret_cast<const void*>(offsetof(Vertex, use_tex)));

    constexpr int kAtlasW = 128;
    constexpr int kAtlasH = 48;
    std::vector<u8> atlas(kAtlasW * kAtlasH, 0);
    for (int g = 0; g < 95; ++g) {
        const int col = g % 16;
        const int row = g / 16;
        for (int y = 0; y < 8; ++y) {
            const u8 bits = kFont8x8[g][y];
            for (int x = 0; x < 8; ++x) {
                const bool on = ((bits >> x) & 1u) != 0;
                atlas[(row * 8 + y) * kAtlasW + (col * 8 + x)] = on ? 255u : 0u;
            }
        }
    }
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    api.GenTextures(1, &font_tex_);
    api.ActiveTexture(GL_TEXTURE0);
    api.BindTexture(GL_TEXTURE_2D, font_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlasW, kAtlasH, 0, GL_RED, GL_UNSIGNED_BYTE,
                   atlas.data());

    api.BindVertexArray(0);
    api.BindTexture(GL_TEXTURE_2D, 0);
    return true;
}

void GlUiRenderer::set_menu_assets(const rd::ui::MenuAssetBundle* assets) {
    menu_assets_ = assets;
    font_atlas_.set_menu_assets(assets);
    clay_renderer_.invalidate_asset_cache();
}

void GlUiRenderer::draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height,
                                    std::span<const u8> pixels, const hal::Palette256& palette,
                                    u64 cache_key, MenuFilter filter, GLuint target_fbo) {
    const auto blit_filter =
        (filter == MenuFilter::linear) ? rd::ui::BlitFilter::linear : rd::ui::BlitFilter::nearest;
    blitter_.draw_indexed_4_3(fb_w, fb_h, width, height, pixels, palette, cache_key, blit_filter,
                              target_fbo);
}

void GlUiRenderer::draw_frame_4_3(int fb_w, int fb_h, const CapturedFrame& frame,
                                  MenuFilter filter, GLuint target_fbo) {
    draw_indexed_4_3(fb_w, fb_h, frame.width, frame.height, frame.pixels, frame.palette,
                     frame.generation, filter, target_fbo);
}

void GlUiRenderer::draw_settings_badge(int fb_w, int fb_h, bool gamepad_connected,
                                       bool show_graphics_hint, bool classic_graphics,
                                       std::string_view graphics_hint_label) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || !clay_.initialized()) return;

    const float s = std::clamp(std::min(fb_w / 1280.0f, fb_h / 720.0f), 0.85f, 2.2f);
    const u16 font_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(14.0f * s)), 12, 28));

    std::array<rd::ui::IgnitionHintItem, 2> items{};
    std::size_t count = 0;
    if (show_graphics_hint) {
        const std::string_view label =
            graphics_hint_label.empty()
                ? (classic_graphics ? std::string_view("Enhanced Graphics")
                                    : std::string_view("Original Graphics"))
                : graphics_hint_label;
        items[count++] = rd::ui::IgnitionHintItem{
            gamepad_connected ? "[F1 / R3]" : "[F1]",
            label,
            !classic_graphics,
        };
    }
    items[count++] = rd::ui::IgnitionHintItem{
        gamepad_connected ? "[F2 / Back]" : "[F2]",
        "Enhanced Settings",
        false,
    };

    clay_.make_current();
    clay_.set_dimensions(static_cast<float>(fb_w), static_cast<float>(fb_h));
    clay_.begin_layout();
    {
        rd::ui::IgnitionHintStackDesc desc{};
        desc.items = std::span<const rd::ui::IgnitionHintItem>(items.data(), count);
        desc.right_offset = 12.0f * s;
        desc.top_offset = 10.0f * s;
        desc.font_size = font_px;
        desc.align_bottom = true;
        rd::ui::ignition_hint_stack(clay_, desc);
    }
    Clay_RenderCommandArray cmds = clay_.end_layout();
    clay_renderer_.render_rgba_pass(cmds, font_atlas_, menu_assets_, static_cast<float>(fb_w),
                                    static_cast<float>(fb_h), fb_w, fb_h, false, 0);
}

void GlUiRenderer::draw_mode_toast(int fb_w, int fb_h, std::string_view text, bool classic_graphics,
                                   float alpha) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || text.empty() || alpha <= 0.0f || !clay_.initialized()) {
        return;
    }
    const float s = std::clamp(std::min(fb_w / 1280.0f, fb_h / 720.0f), 0.85f, 2.2f);
    const u16 font_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(16.0f * s)), 13, 30));

    clay_.make_current();
    clay_.set_dimensions(static_cast<float>(fb_w), static_cast<float>(fb_h));
    clay_.begin_layout();
    {
        rd::ui::IgnitionToastDesc desc{};
        desc.text = text;
        desc.classic_accent = classic_graphics;
        desc.alpha = std::clamp(alpha, 0.0f, 1.0f);
        desc.top_offset = 14.0f * s;
        desc.font_size = font_px;
        rd::ui::ignition_toast(clay_, desc);
    }
    Clay_RenderCommandArray cmds = clay_.end_layout();
    clay_renderer_.render_rgba_pass(cmds, font_atlas_, menu_assets_, static_cast<float>(fb_w),
                                    static_cast<float>(fb_h), fb_w, fb_h, false, 0);
}

Clay_RenderCommandArray GlUiRenderer::build_settings_layout(int fb_w, int fb_h,
                                                            const EnhancedSettingsMenu& menu,
                                                            std::string_view status_msg) const {
    const float lw = static_cast<float>(fb_w);
    const float lh = static_cast<float>(fb_h);
    const float s = std::clamp(std::min(lw / 760.0f, lh / 680.0f), 0.66f, 2.4f);
    const float panel_w = std::min(lw - 24.0f, 640.0f * s);
    const float row_h = std::floor(23.5f * s);
    const u16 row_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(13.5f * s)), 11, 26));
    const u16 title_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(20.0f * s)), 15, 40));
    const u16 sub_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(13.0f * s)), 11, 24));
    const u16 foot_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(12.0f * s)), 10, 22));

    clay_.make_current();
    clay_.set_dimensions(lw, lh);
    clay_.begin_layout();
    {
        Clay_ElementDeclaration backdrop{};
        backdrop.id = clay_.hash_id("SettingsBackdrop");
        backdrop.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
        backdrop.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
        backdrop.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
        backdrop.backgroundColor = Clay_Color{6.0f, 8.0f, 14.0f, 184.0f};
        rd::ui::ClayElementScope bd_scope(backdrop);

        rd::ui::IgnitionCardDesc card{};
        card.id = clay_.hash_id("SettingsCard");
        card.sizing = {rd::ui::sizing_fixed(panel_w), rd::ui::sizing_fit()};
        card.padding = rd::ui::padding_xy(static_cast<u16>(std::lround(16.0f * s)),
                                          static_cast<u16>(std::lround(12.0f * s)));
        card.child_gap = static_cast<u16>(std::max<int>(3, static_cast<int>(std::lround(4.0f * s))));
        card.accent_left_bar = true;
        card.accent_color = rd::ui::theme::kCrimson;
        card.tint = Clay_Color{255.0f, 255.0f, 255.0f, 244.0f};
        rd::ui::ignition_card(clay_, card, [&] {
            // Header
            Clay_TextElementConfig t_cfg{};
            t_cfg.textColor = rd::ui::theme::kGold;
            t_cfg.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
            t_cfg.fontSize = title_px;
            rd::ui::emit_text(clay_.intern_string("ENHANCED EDITION  //  SETTINGS"), t_cfg);

            Clay_TextElementConfig sub_cfg{};
            sub_cfg.textColor = rd::ui::theme::kTextMuted;
            sub_cfg.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
            sub_cfg.fontSize = sub_px;
            rd::ui::emit_text(
                clay_.intern_string("Live apply -> enhanced.json  |  Original: F1  Perf: F3"),
                sub_cfg);

            const int count = menu.row_count();
            const int action_start = static_cast<int>(SettingsRow::apply);
            for (int i = 0; i < count && i < action_start; ++i) {
                const Clay_ElementId rid = clay_.hash_id("enh_set_row", static_cast<u32>(i));
                const bool sel = (i == menu.selected_row());
                const bool enabled = menu.row_enabled(i);
                const std::string lbl = menu.row_label(i);
                const std::string val = menu.row_value(i);

                if (i == static_cast<int>(SettingsRow::custom_width) ||
                    i == static_cast<int>(SettingsRow::custom_height)) {
                    rd::ui::ignition_number_field(
                        clay_, {rid, lbl, val, sel, sel && menu.editing_number(), enabled, row_h,
                                row_px});
                } else if (menu.row_has_arrows(i)) {
                    rd::ui::ignition_cycler(
                        clay_, {rid, lbl, val, sel, enabled, false, false, row_h, row_px});
                } else {
                    rd::ui::ignition_band_button(
                        clay_, {rid, lbl, val, sel, enabled, false, false, row_h, row_px});
                }
            }

            // Bottom action buttons (Apply & Save, Reset Defaults, Back) in a horizontal bar
            {
                Clay_ElementDeclaration act_row{};
                act_row.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fit()};
                act_row.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
                act_row.layout.childGap = static_cast<u16>(std::lround(8.0f * s));
                act_row.layout.padding = Clay_Padding{0, 0, static_cast<u16>(std::lround(4.0f * s)), 0};
                rd::ui::ClayElementScope ar_scope(act_row);

                for (int i = action_start; i < count; ++i) {
                    const bool sel = (i == menu.selected_row());
                    const std::string lbl = menu.row_label(i);
                    Clay_ElementDeclaration btn{};
                    btn.id = clay_.hash_id("enh_set_row", static_cast<u32>(i));
                    btn.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fixed(row_h + 4.0f)};
                    btn.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
                    btn.cornerRadius = rd::ui::corner_radius_all(3.0f);
                    btn.backgroundColor = sel ? Clay_Color{184.0f, 36.0f, 36.0f, 240.0f}
                                              : Clay_Color{44.0f, 52.0f, 68.0f, 224.0f};
                    btn.border.color = sel ? rd::ui::theme::kGold : rd::ui::theme::kBorderIdle;
                    btn.border.width = sel ? Clay_BorderWidth{2, 2, 2, 2, 0}
                                           : Clay_BorderWidth{1, 1, 1, 1, 0};
                    rd::ui::ClayElementScope bs(btn);

                    Clay_TextElementConfig tc{};
                    tc.textColor = sel ? rd::ui::theme::kGold : rd::ui::theme::kTextBright;
                    tc.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
                    tc.fontSize = row_px;
                    tc.textAlignment = CLAY_TEXT_ALIGN_CENTER;
                    rd::ui::emit_text(clay_.intern_string(lbl), tc);
                }
            }

            if (!status_msg.empty()) {
                Clay_TextElementConfig st_cfg{};
                st_cfg.textColor = rd::ui::theme::kSuccess;
                st_cfg.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
                st_cfg.fontSize = sub_px;
                rd::ui::emit_text(clay_.intern_string(status_msg), st_cfg);
            }

            const std::array<rd::ui::IgnitionFooterHint, 4> footer = {{
                {"[UP/DN]", "Select"},
                {"[LT/RT]", "Change"},
                {"[ENTER]", "Edit/Apply"},
                {"[F2/ESC]", "Close"},
            }};
            rd::ui::ignition_footer_hints(clay_, footer, foot_px);
        });
    }
    Clay_RenderCommandArray cmds = clay_.end_layout();

    cached_settings_w_ = fb_w;
    cached_settings_h_ = fb_h;
    const int count = std::min<int>(menu.row_count(), static_cast<int>(settings_row_boxes_.size()));
    for (int i = 0; i < count; ++i) {
        const Clay_ElementId rid = clay_.hash_id("enh_set_row", static_cast<u32>(i));
        const Clay_ElementData ed = clay_.element_data(rid.id);
        settings_row_boxes_[static_cast<std::size_t>(i)] = ed.found ? ed.boundingBox : Clay_BoundingBox{};
    }
    return cmds;
}

void GlUiRenderer::draw_settings_overlay(int fb_w, int fb_h, const EnhancedSettingsMenu& menu,
                                         std::string_view status_msg) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || !clay_.initialized()) return;
    Clay_RenderCommandArray cmds = build_settings_layout(fb_w, fb_h, menu, status_msg);
    clay_renderer_.render_rgba_pass(cmds, font_atlas_, menu_assets_, static_cast<float>(fb_w),
                                    static_cast<float>(fb_h), fb_w, fb_h, false, 0);
}

int GlUiRenderer::hit_test_settings_row(int fb_w, int fb_h, float mx, float my,
                                        const EnhancedSettingsMenu& menu) const noexcept {
    if (fb_w <= 0 || fb_h <= 0 || !clay_.initialized()) return -1;
    if (cached_settings_w_ != fb_w || cached_settings_h_ != fb_h) {
        (void)build_settings_layout(fb_w, fb_h, menu, {});
    }
    const int count = std::min<int>(menu.row_count(), static_cast<int>(settings_row_boxes_.size()));
    for (int i = 0; i < count; ++i) {
        if (point_in_box(settings_row_boxes_[static_cast<std::size_t>(i)], mx, my)) {
            return i;
        }
    }
    return -1;
}

Clay_RenderCommandArray GlUiRenderer::build_network_layout(int fb_w, int fb_h,
                                                           const NetworkDialogState& dlg) const {
    const float lw = static_cast<float>(fb_w);
    const float lh = static_cast<float>(fb_h);
    const float s = std::clamp(std::min(lw / 760.0f, lh / 580.0f), 0.85f, 2.2f);
    const float panel_w = std::min(lw - 32.0f, 520.0f * s);
    const float row_h = std::floor(34.0f * s);
    const u16 title_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(22.0f * s)), 16, 40));
    const u16 body_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(15.0f * s)), 12, 26));
    const u16 foot_px = static_cast<u16>(std::clamp<int>(static_cast<int>(std::lround(12.0f * s)), 11, 22));

    clay_.make_current();
    clay_.set_dimensions(lw, lh);
    clay_.begin_layout();
    {
        Clay_ElementDeclaration backdrop{};
        backdrop.id = clay_.hash_id("NetBackdrop");
        backdrop.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_grow()};
        backdrop.layout.layoutDirection = CLAY_TOP_TO_BOTTOM;
        backdrop.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
        backdrop.backgroundColor = Clay_Color{6.0f, 8.0f, 14.0f, 192.0f};
        rd::ui::ClayElementScope bd_scope(backdrop);

        rd::ui::IgnitionCardDesc card{};
        card.id = clay_.hash_id("NetDialogCard");
        card.sizing = {rd::ui::sizing_fixed(panel_w), rd::ui::sizing_fit()};
        card.padding = rd::ui::padding_xy(static_cast<u16>(std::lround(18.0f * s)),
                                          static_cast<u16>(std::lround(16.0f * s)));
        card.child_gap = static_cast<u16>(std::lround(10.0f * s));
        card.accent_left_bar = true;
        card.accent_color = rd::ui::theme::kCrimson;
        card.tint = Clay_Color{255.0f, 255.0f, 255.0f, 246.0f};
        rd::ui::ignition_card(clay_, card, [&] {
            Clay_TextElementConfig t_cfg{};
            t_cfg.textColor = rd::ui::theme::kGold;
            t_cfg.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
            t_cfg.fontSize = title_px;
            rd::ui::emit_text(clay_.intern_string("NETWORK GAME  //  TCP"), t_cfg);

            // Row 0: Role (HOST / JOIN)
            rd::ui::ignition_toggle(
                clay_,
                {clay_.hash_id("enh_net_row", 0), "Session Mode", dlg.is_join(), "JOIN", "HOST",
                 dlg.selected_row() == static_cast<int>(NetworkDialogRow::role), true, false,
                 row_h, body_px});

            // Row 1: IPv4 address
            rd::ui::ignition_text_input(
                clay_,
                {clay_.hash_id("enh_net_row", 1),
                 dlg.is_join() ? "Host IPv4 Address" : "Local Bind IPv4 Address", dlg.ip_address(),
                 "127.0.0.1",
                 dlg.selected_row() == static_cast<int>(NetworkDialogRow::ip_address),
                 dlg.selected_row() == static_cast<int>(NetworkDialogRow::ip_address), true,
                 row_h + 2.0f, body_px});

            // Row 2: Port
            rd::ui::ignition_number_field(
                clay_,
                {clay_.hash_id("enh_net_row", 2), "TCP Port", dlg.port(),
                 dlg.selected_row() == static_cast<int>(NetworkDialogRow::port),
                 dlg.selected_row() == static_cast<int>(NetworkDialogRow::port), true, row_h,
                 body_px});

            if (dlg.retry_warning()) {
                Clay_TextElementConfig warn_cfg{};
                warn_cfg.textColor = rd::ui::theme::kError;
                warn_cfg.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
                warn_cfg.fontSize = body_px;
                rd::ui::emit_text(clay_.intern_string("Connection failed. Check address, port, and host."),
                                  warn_cfg);
            }

            // Row 3 & 4: Connect / Cancel buttons
            {
                Clay_ElementDeclaration act{};
                act.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fit()};
                act.layout.layoutDirection = CLAY_LEFT_TO_RIGHT;
                act.layout.childGap = static_cast<u16>(std::lround(10.0f * s));
                rd::ui::ClayElementScope act_scope(act);

                auto emit_btn = [&](int idx, std::string_view label, bool primary) {
                    const bool sel = (dlg.selected_row() == idx);
                    Clay_ElementDeclaration b{};
                    b.id = clay_.hash_id("enh_net_row", static_cast<u32>(idx));
                    b.layout.sizing = {rd::ui::sizing_grow(), rd::ui::sizing_fixed(row_h + 4.0f)};
                    b.layout.childAlignment = {CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER};
                    b.cornerRadius = rd::ui::corner_radius_all(3.0f);
                    b.backgroundColor =
                        sel ? Clay_Color{184.0f, 36.0f, 36.0f, 240.0f}
                            : (primary ? Clay_Color{42.0f, 96.0f, 58.0f, 224.0f}
                                       : Clay_Color{44.0f, 52.0f, 68.0f, 224.0f});
                    b.border.color = sel ? rd::ui::theme::kGold : rd::ui::theme::kBorderIdle;
                    b.border.width = sel ? Clay_BorderWidth{2, 2, 2, 2, 0}
                                         : Clay_BorderWidth{1, 1, 1, 1, 0};
                    rd::ui::ClayElementScope bs(b);
                    Clay_TextElementConfig tc{};
                    tc.textColor = sel ? rd::ui::theme::kGold : rd::ui::theme::kTextBright;
                    tc.fontId = static_cast<u16>(rd::ui::UiFontId::ui_sans);
                    tc.fontSize = body_px;
                    tc.textAlignment = CLAY_TEXT_ALIGN_CENTER;
                    rd::ui::emit_text(clay_.intern_string(label), tc);
                };
                emit_btn(static_cast<int>(NetworkDialogRow::connect),
                         dlg.is_join() ? "JOIN GAME" : "HOST GAME", true);
                emit_btn(static_cast<int>(NetworkDialogRow::cancel), "CANCEL", false);
            }

            const std::array<rd::ui::IgnitionFooterHint, 4> footer = {{
                {"[TAB/UP/DN]", "Field"},
                {"[LT/RT]", "Host/Join"},
                {"[ENTER]", "Connect"},
                {"[ESC]", "Cancel"},
            }};
            rd::ui::ignition_footer_hints(clay_, footer, foot_px);
        });
    }
    Clay_RenderCommandArray cmds = clay_.end_layout();

    cached_net_w_ = fb_w;
    cached_net_h_ = fb_h;
    for (int i = 0; i < static_cast<int>(NetworkDialogRow::count); ++i) {
        const Clay_ElementId rid = clay_.hash_id("enh_net_row", static_cast<u32>(i));
        const Clay_ElementData ed = clay_.element_data(rid.id);
        network_row_boxes_[static_cast<std::size_t>(i)] = ed.found ? ed.boundingBox : Clay_BoundingBox{};
    }
    return cmds;
}

void GlUiRenderer::draw_network_dialog(int fb_w, int fb_h, const NetworkDialogState& dlg) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || !clay_.initialized()) return;
    Clay_RenderCommandArray cmds = build_network_layout(fb_w, fb_h, dlg);
    clay_renderer_.render_rgba_pass(cmds, font_atlas_, menu_assets_, static_cast<float>(fb_w),
                                    static_cast<float>(fb_h), fb_w, fb_h, false, 0);
}

int GlUiRenderer::hit_test_network_row(int fb_w, int fb_h, float mx, float my,
                                       const NetworkDialogState& dlg) const noexcept {
    if (fb_w <= 0 || fb_h <= 0 || !clay_.initialized()) return -1;
    if (cached_net_w_ != fb_w || cached_net_h_ != fb_h) {
        (void)build_network_layout(fb_w, fb_h, dlg);
    }
    for (int i = 0; i < static_cast<int>(NetworkDialogRow::count); ++i) {
        if (point_in_box(network_row_boxes_[static_cast<std::size_t>(i)], mx, my)) {
            return i;
        }
    }
    return -1;
}

void GlUiRenderer::begin_ui() {
    vertices_.clear();
}

void GlUiRenderer::push_rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    const Vertex v0{x, y, 0, 0, r, g, b, a, 0.0f};
    const Vertex v1{x + w, y, 0, 0, r, g, b, a, 0.0f};
    const Vertex v2{x + w, y + h, 0, 0, r, g, b, a, 0.0f};
    const Vertex v3{x, y + h, 0, 0, r, g, b, a, 0.0f};
    vertices_.push_back(v0);
    vertices_.push_back(v1);
    vertices_.push_back(v2);
    vertices_.push_back(v0);
    vertices_.push_back(v2);
    vertices_.push_back(v3);
}

void GlUiRenderer::push_text(float x, float y, float scale, std::string_view text, float r, float g,
                             float b, float a) {
    const float adv = 8.0f * scale;
    float cx = x;
    for (char ch : text) {
        int code = static_cast<unsigned char>(ch);
        if (code < 32 || code > 126) code = '?';
        const int idx = code - 32;
        const int col = idx % 16;
        const int row = idx / 16;
        const float u0 = static_cast<float>(col * 8) / 128.0f;
        const float u1 = static_cast<float>(col * 8 + 8) / 128.0f;
        const float v0 = static_cast<float>(row * 8) / 48.0f;
        const float v1 = static_cast<float>(row * 8 + 8) / 48.0f;
        const Vertex q0{cx, y, u0, v0, r, g, b, a, 1.0f};
        const Vertex q1{cx + adv, y, u1, v0, r, g, b, a, 1.0f};
        const Vertex q2{cx + adv, y + adv, u1, v1, r, g, b, a, 1.0f};
        const Vertex q3{cx, y + adv, u0, v1, r, g, b, a, 1.0f};
        vertices_.push_back(q0);
        vertices_.push_back(q1);
        vertices_.push_back(q2);
        vertices_.push_back(q0);
        vertices_.push_back(q2);
        vertices_.push_back(q3);
        cx += adv;
    }
}

void GlUiRenderer::flush_ui(int fb_w, int fb_h) {
    if (!gl_ || vertices_.empty() || fb_w <= 0 || fb_h <= 0) return;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Enable(GL_BLEND);
    gl_->BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl_->UseProgram(ui_prog_);
    gl_->Uniform2f(ui_u_screen_, static_cast<float>(fb_w), static_cast<float>(fb_h));
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, font_tex_);
    gl_->Uniform1i(ui_u_tex_, 0);
    gl_->BindVertexArray(ui_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, ui_vbo_);
    gl_->BufferData(GL_ARRAY_BUFFER,
                    static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
                    vertices_.data(), GL_DYNAMIC_DRAW);
    gl_->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices_.size()));
    gl_->BindVertexArray(0);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->Disable(GL_BLEND);
}

void GlUiRenderer::draw_perf_overlay(int fb_w, int fb_h, const PerfOverlayData& data) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    const float s = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 3.0f);
    const float pad_x = 10.0f * s;
    const float pad_y = 8.0f * s;
    const float line_h = 11.5f * s;
    const float char_w = 8.0f * s;
    const float max_panel_w = std::max(200.0f, static_cast<float>(fb_w) - 20.0f * s);
    const std::size_t max_chars =
        std::max<std::size_t>(24, static_cast<std::size_t>((max_panel_w - 2.0f * pad_x - 4.0f * s) / char_w));

    struct Line {
        std::string text;
        float r = 0.90f, g = 0.93f, b = 0.97f;
    };
    auto trunc = [&](std::string str) {
        if (str.size() > max_chars && max_chars > 3) {
            str.resize(max_chars - 3);
            str += "...";
        }
        return str;
    };

    char buf[256];
    std::vector<Line> lines;
    lines.reserve(12);

    std::snprintf(buf, sizeof(buf),
                  "PERF [F3]  %5.1f FPS (%.2fms)  1%%Low:%4.1f  Min/Max:%.1f/%.1fms",
                  data.fps, data.frame_ms, data.fps_1pct_low, data.frame_min_ms, data.frame_max_ms);
    float hr = 0.35f, hg = 0.95f, hb = 0.48f;
    if (data.fps < 30.0) {
        hr = 1.0f;
        hg = 0.36f;
        hb = 0.32f;
    } else if (data.fps < 55.0) {
        hr = 1.0f;
        hg = 0.82f;
        hb = 0.24f;
    }
    lines.push_back({trunc(buf), hr, hg, hb});

    std::snprintf(buf, sizeof(buf),
                  "Loop  Sim:%.2f(%dx %.1fHz) Aud:%.2f Ren:%.2f UI:%.2f Swp:%.2f Pac:%.2f",
                  data.sim_ms, data.sim_steps_last, data.sim_hz, data.audio_ms, data.render_ms,
                  data.ui_ms, data.swap_ms, data.pace_ms);
    lines.push_back({trunc(buf), 0.92f, 0.95f, 0.99f});

    if (data.has_race_stats) {
        const auto& r = data.race;
        std::snprintf(buf, sizeof(buf),
                      "Race  Syn:%.2f Cul:%.2f Drw:%.2f Sem:%.2f HUD:%.2f Res:%.2f ms",
                      r.sync_ms, r.cull_xform_ms, r.scene_draw_ms, r.seam_ms, r.hud_overlay_ms,
                      r.resolve_ms);
        lines.push_back({trunc(buf), 0.72f, 0.92f, 1.0f});

        std::snprintf(buf, sizeof(buf),
                      "Geom  Obj:%u/%u Tri:%u+%u DC:%u Bar:%u Blt:%u(%.1fMP) Up:%u/%u/%u",
                      r.candidate_objects, r.total_objects, r.opaque_tris, r.blend_tris,
                      r.draw_calls, r.texture_barriers, r.snapshot_blits, r.snapshot_mpix,
                      r.sheet_uploads, r.lut_uploads, r.overlay_uploads);
        lines.push_back({trunc(buf), 0.72f, 0.92f, 1.0f});
    }

    if (!data.build_info.empty()) {
        lines.push_back({trunc("Build " + data.build_info), 0.86f, 0.88f, 0.93f});
    }
    if (!data.gl_renderer.empty()) {
        lines.push_back({trunc("GPU   " + data.gl_renderer), 0.86f, 0.88f, 0.93f});
    }
    if (!data.gl_version.empty() || !data.video_driver.empty()) {
        lines.push_back({trunc("GL    " + data.gl_version + " | SDL:" + data.video_driver),
                         0.78f, 0.82f, 0.88f});
    }
    if (!data.display_info.empty()) {
        lines.push_back({trunc("Disp  " + data.display_info), 0.78f, 0.82f, 0.88f});
    }
    if (!data.settings_info.empty()) {
        lines.push_back({trunc("Cfg   " + data.settings_info), 0.78f, 0.82f, 0.88f});
    }
    if (!data.scene_info.empty()) {
        lines.push_back({trunc("State " + data.scene_info), 1.0f, 0.86f, 0.45f});
    }

    std::size_t widest = 32;
    for (const auto& l : lines) {
        widest = std::max(widest, l.text.size());
    }
    const float panel_w =
        std::min(max_panel_w, static_cast<float>(widest) * char_w + 2.0f * pad_x + 4.0f * s);
    const float graph_h = 26.0f * s;
    const float graph_gap = 6.0f * s;
    const float panel_h =
        2.0f * pad_y + static_cast<float>(lines.size()) * line_h + graph_h + graph_gap;
    const float px = 10.0f * s;
    const float py = 10.0f * s;

    begin_ui();
    push_rect(px, py, panel_w, panel_h, 0.04f, 0.05f, 0.08f, 0.82f);
    push_rect(px, py, 3.0f * s, panel_h, hr, hg, hb, 0.96f);

    float cy = py + pad_y;
    push_text(px + pad_x + 2.0f * s, cy, s, lines[0].text, lines[0].r, lines[0].g, lines[0].b,
              0.98f);
    cy += line_h + 2.0f * s;

    const float gx = px + pad_x + 2.0f * s;
    const float gw = panel_w - 2.0f * pad_x - 4.0f * s;
    push_rect(gx, cy, gw, graph_h, 0.08f, 0.10f, 0.15f, 0.92f);

    constexpr float kMaxGraphMs = 40.0f;
    const float y60 = cy + graph_h * (1.0f - 16.67f / kMaxGraphMs);
    const float y36 = cy + graph_h * (1.0f - 27.78f / kMaxGraphMs);
    push_rect(gx, y60, gw, std::max(1.0f, 0.8f * s), 0.25f, 0.70f, 0.35f, 0.45f);
    push_rect(gx, y36, gw, std::max(1.0f, 0.8f * s), 0.85f, 0.65f, 0.20f, 0.45f);

    const std::size_t n = std::min(data.history_count, PerfOverlayData::kHistorySize);
    if (n > 0) {
        const float bar_w = gw / static_cast<float>(PerfOverlayData::kHistorySize);
        const std::size_t start_slot = PerfOverlayData::kHistorySize - n;
        const std::size_t oldest =
            (data.history_head + PerfOverlayData::kHistorySize - n) % PerfOverlayData::kHistorySize;
        for (std::size_t i = 0; i < n; ++i) {
            const float ms = data.frame_history_ms[(oldest + i) % PerfOverlayData::kHistorySize];
            const float frac = std::clamp(ms / kMaxGraphMs, 0.02f, 1.0f);
            const float bh = frac * graph_h;
            float br = 0.30f, bg = 0.88f, bb = 0.45f;
            if (ms > 28.0f) {
                br = 0.96f;
                bg = 0.32f;
                bb = 0.28f;
            } else if (ms > 16.8f) {
                br = 0.96f;
                bg = 0.78f;
                bb = 0.22f;
            }
            push_rect(gx + static_cast<float>(start_slot + i) * bar_w, cy + graph_h - bh,
                      std::max(1.0f, bar_w - 0.5f), bh, br, bg, bb, 0.90f);
        }
    }
    cy += graph_h + graph_gap - 2.0f * s;

    for (std::size_t i = 1; i < lines.size(); ++i) {
        push_text(px + pad_x + 2.0f * s, cy, s, lines[i].text, lines[i].r, lines[i].g, lines[i].b,
                  0.96f);
        cy += line_h;
    }

    flush_ui(fb_w, fb_h);
}

void GlUiRenderer::draw_debug_overlay(int fb_w, int fb_h, const DebugOverlayData& data) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;

    struct Line {
        std::string text;
        float r = 0.90f, g = 0.93f, b = 0.97f;
    };

    auto format_clock = [](f64 sec) -> std::string {
        const f64 clamped = std::max(0.0, sec);
        const int total_cs = static_cast<int>(std::floor(clamped * 100.0 + 1e-6));
        const int mins = total_cs / 6000;
        const int secs = (total_cs / 100) % 60;
        const int cs = total_cs % 100;
        char tbuf[32];
        std::snprintf(tbuf, sizeof(tbuf), "%02d:%02d.%02d", mins, secs, cs);
        return tbuf;
    };

    char buf[256];
    std::vector<Line> lines;
    lines.reserve(24);

    if (data.in_race) {
        const std::string_view tname =
            data.track_name.empty() ? std::string_view("RACE") : std::string_view(data.track_name);
        if (data.classic_graphics) {
            std::snprintf(buf, sizeof(buf), "DEBUG [F11]  %.*s (#%d)  Classic %dx%d  %s%s",
                          static_cast<int>(tname.size()), tname.data(), data.track_index,
                          data.classic_w, data.classic_h, data.split_screen ? "Split" : "Solo",
                          data.paused ? " [PAUSED]" : "");
        } else {
            const std::string_view asp =
                data.aspect_label.empty() ? std::string_view("Hor+") : std::string_view(data.aspect_label);
            std::snprintf(buf, sizeof(buf), "DEBUG [F11]  %.*s (#%d)  Enhanced [%.*s]  %s%s%s",
                          static_cast<int>(tname.size()), tname.data(), data.track_index,
                          static_cast<int>(asp.size()), asp.data(),
                          data.split_screen ? "Split" : "Solo", data.paused ? " [PAUSED]" : "",
                          data.free_cam_active ? " [FREECAM]" : "");
        }
        lines.push_back({buf, 0.30f, 0.92f, 0.98f});

        const std::string clk = format_clock(data.race_seconds);
        std::snprintf(buf, sizeof(buf), "Time  %s (%.3fs)  Elap:%.2f  CD:%.1f",
                      clk.c_str(), data.race_seconds, data.race_elapsed, data.countdown);
        lines.push_back({buf, 0.96f, 0.95f, 0.80f});

        std::snprintf(buf, sizeof(buf), "Tick  Race:%u  Phys:%u  App:%llu  Int:%s(%.2f)  RNG:%08X",
                      data.race_ticks, data.physics_steps,
                      static_cast<unsigned long long>(data.app_ticks),
                      data.interp_enabled ? "On" : "Off", data.interp_alpha, data.ai_random);
        lines.push_back({buf, 0.92f, 0.95f, 0.99f});

        if (data.has_race_stats) {
            const auto& r = data.race;
            std::snprintf(buf, sizeof(buf),
                          "Disp  Win:%dx%d  Ren:%dx%d  Sc:%.1fx%.1f  dB:%.1f  SeamR:%d",
                          data.win_w, data.win_h, r.render_w, r.render_h, r.scale_x, r.scale_y,
                          r.depth_bias, r.seam_radius);
        } else {
            std::snprintf(buf, sizeof(buf), "Disp  Win:%dx%d  Classic:%dx%d",
                          data.win_w, data.win_h, data.classic_w, data.classic_h);
        }
        lines.push_back({buf, 0.78f, 0.85f, 0.92f});

        const int vc = std::clamp(data.view_count, 0, 2);
        for (int v = 0; v < vc; ++v) {
            const auto& vt = data.views[static_cast<std::size_t>(v)];
            const f64 dy = vt.car_y - vt.ground_y;
            std::snprintf(buf, sizeof(buf),
                          "Car%d  Pos:(%8.1f,%7.1f,%8.1f)  Gnd:%6.1f(dY:%+.1f)",
                          v, vt.car_x, vt.car_y, vt.car_z, vt.ground_y, dy);
            lines.push_back({buf, 0.98f, 0.88f, 0.48f});

            std::snprintf(buf, sizeof(buf),
                          "      Ang: Y:%6.1f P:%5.1f R:%5.1f deg  Spd:%5.1f G:%d Lap:%d",
                          vt.car_yaw_deg, vt.car_pitch_deg, vt.car_roll_deg, vt.car_speed, vt.gear,
                          vt.lap);
            lines.push_back({buf, 0.94f, 0.90f, 0.68f});

            std::string flags;
            auto append_flag = [&](const char* f) {
                if (!flags.empty()) flags += ',';
                flags += f;
            };
            if (vt.airborne) append_flag("AIR");
            if (vt.offroad) append_flag("OFF");
            if (vt.wrecked) append_flag("WRK");
            if (vt.rear_view) append_flag("REAR");
            if (vt.drift) append_flag("DRF");
            if (flags.empty()) flags = "-";

            if (vt.has_ground_hit) {
                std::snprintf(buf, sizeof(buf),
                              "      Road:Sec:%d(W:%d) Gate:%d Mat:%d GndObj:%u(s%d k%d m%d) [%s]",
                              vt.road_section, vt.wheel_section, vt.tracking_gate,
                              vt.chassis_material, vt.ground_obj, vt.ground_section,
                              vt.ground_kind, vt.ground_material, flags.c_str());
            } else {
                std::snprintf(buf, sizeof(buf),
                              "      Road:Sec:%d(W:%d) Gate:%d Mat:%d GndObj:none [%s]",
                              vt.road_section, vt.wheel_section, vt.tracking_gate,
                              vt.chassis_material, flags.c_str());
            }
            lines.push_back({buf, 0.84f, 0.86f, 0.90f});

            std::snprintf(buf, sizeof(buf),
                          "Cam%d  Pos:(%8.1f,%7.1f,%8.1f)  Tgt:(%.0f,%.0f,%.0f)",
                          v, vt.cam_x, vt.cam_y, vt.cam_z, vt.target_x, vt.target_y, vt.target_z);
            lines.push_back({buf, 0.62f, 0.92f, 1.0f});

            std::snprintf(buf, sizeof(buf),
                          "      Rot: P:%5.1f(%.0f) Y:%5.1f(%.0f) R:%5.1f(%.0f) Zoom:%.2f",
                          vt.cam_rot_x * 0.1, vt.cam_rot_x, vt.cam_rot_y * 0.1, vt.cam_rot_y,
                          vt.cam_rot_z * 0.1, vt.cam_rot_z, vt.cam_zoom);
            lines.push_back({buf, 0.72f, 0.94f, 1.0f});

            std::string cmode;
            auto append_cmode = [&](const char* m) {
                if (!cmode.empty()) cmode += '+';
                cmode += m;
            };
            if (v == 0 && data.free_cam_active) {
                char fcbuf[48];
                std::snprintf(fcbuf, sizeof(fcbuf), "FreeCam(spd=%.0f)", data.free_cam_speed);
                cmode = fcbuf;
            } else {
                if (vt.debug_camera) append_cmode("Dbg");
                if (vt.cinematic) append_cmode("Cine");
                if (vt.orbit_view) append_cmode("Orbit");
                if (vt.wave_view) append_cmode("Wave");
                if (vt.rear_view) append_cmode("Rear");
                if (cmode.empty()) cmode = "Chase";
            }

            std::snprintf(buf, sizeof(buf), "      Reg:%d(Vis:%d) Fov:%d Mode:[%s]",
                          vt.cam_region, vt.lisa_vis_region, vt.fov_preset, cmode.c_str());
            lines.push_back({buf, 0.72f, 0.88f, 0.96f});

            if (vt.near_placement_count > 0) {
                std::string pline = "Plc" + std::to_string(v) + " ";
                const int np = std::clamp(vt.near_placement_count, 0, 3);
                for (int i = 0; i < np; ++i) {
                    const auto& p = vt.near_placements[static_cast<std::size_t>(i)];
                    char pbuf[48];
                    std::snprintf(pbuf, sizeof(pbuf), " #%d(h%u t%d d%d)",
                                  p.plc_index, p.lisa_handle, p.model_type, p.dist);
                    pline += pbuf;
                }
                lines.push_back({std::move(pline), 0.74f, 0.96f, 0.76f});
            }
        }

        if (data.has_race_stats) {
            const auto& r = data.race;
            std::snprintf(buf, sizeof(buf),
                          "Geom  Obj:%u/%u(Cull:%u Slot:%u)  Tri:%u+%u  DC:%u Bar:%u Blt:%u",
                          r.candidate_objects, r.total_objects, r.frustum_culled_objects,
                          data.spatial_slots, r.opaque_tris, r.blend_tris, r.draw_calls,
                          r.texture_barriers, r.snapshot_blits);
            lines.push_back({buf, 0.68f, 0.92f, 0.82f});

            if (r.stitch_enabled) {
                std::snprintf(buf, sizeof(buf),
                              "Cull  Depth:%u  Near:%u  Backface:%u  Stitch:%u/%u",
                              r.culled_depth_tris, r.culled_near_tris, r.culled_backface_tris,
                              r.stitch_tris_drawn, r.stitch_tris_cached);
            } else {
                std::snprintf(buf, sizeof(buf),
                              "Cull  Depth:%u  Near:%u  Backface:%u  Stitch:Off",
                              r.culled_depth_tris, r.culled_near_tris, r.culled_backface_tris);
            }
            lines.push_back({buf, 0.68f, 0.92f, 0.82f});
        } else {
            std::snprintf(buf, sizeof(buf),
                          "Geom  Linked:%u/%u  LisaVis:%d  LisaCand:%d  LisaCmd:%d",
                          data.linked_spatial, data.spatial_slots, data.lisa_visible_objects,
                          data.lisa_candidates, data.lisa_draw_commands);
            lines.push_back({buf, 0.68f, 0.92f, 0.82f});
        }

        if (data.free_cam_active) {
            lines.push_back({"FCam  WASD/Arr:Move E/Q:Up/Dn Mouse:Look Whl/Shf/Ctl:Spd R:Car F10:Exit",
                             0.40f, 0.92f, 0.98f});
        }
    } else {
        std::snprintf(buf, sizeof(buf), "DEBUG [F11]  Menu p%d sel:%d  %s",
                      data.menu_page, data.menu_selection,
                      data.classic_graphics ? "Classic" : "HD");
        lines.push_back({buf, 0.30f, 0.92f, 0.98f});

        std::snprintf(buf, sizeof(buf), "Tick  App:%llu  Win:%dx%d  RNG:%08X",
                      static_cast<unsigned long long>(data.app_ticks), data.win_w, data.win_h,
                      data.ai_random);
        lines.push_back({buf, 0.90f, 0.93f, 0.97f});
    }

    float s = std::clamp(static_cast<float>(fb_h) / 720.0f, 1.0f, 2.5f);
    const float raw_h = 16.0f * s + static_cast<float>(lines.size()) * (11.5f * s);
    const float max_h = std::max(120.0f, static_cast<float>(fb_h) - 20.0f);
    if (raw_h > max_h && raw_h > 1.0f) {
        s = std::max(0.75f, s * (max_h / raw_h));
    }

    const float pad_x = 10.0f * s;
    const float pad_y = 8.0f * s;
    const float line_h = 11.5f * s;
    const float char_w = 8.0f * s;
    const float max_panel_w = std::max(200.0f, static_cast<float>(fb_w) - 20.0f * s);
    const std::size_t max_chars = std::max<std::size_t>(
        24, static_cast<std::size_t>((max_panel_w - 2.0f * pad_x - 4.0f * s) / char_w));

    std::size_t widest = 32;
    for (auto& l : lines) {
        if (l.text.size() > max_chars && max_chars > 3) {
            l.text.resize(max_chars - 3);
            l.text += "...";
        }
        widest = std::max(widest, l.text.size());
    }

    const float panel_w =
        std::min(max_panel_w, static_cast<float>(widest) * char_w + 2.0f * pad_x + 4.0f * s);
    const float panel_h = 2.0f * pad_y + static_cast<float>(lines.size()) * line_h;
    const float px = std::max(8.0f, static_cast<float>(fb_w) - panel_w - 10.0f * s);
    const float py = 10.0f * s;

    begin_ui();
    push_rect(px, py, panel_w, panel_h, 0.04f, 0.05f, 0.08f, 0.84f);
    push_rect(px, py, 3.0f * s, panel_h, 0.25f, 0.88f, 0.96f, 0.96f);

    float cy = py + pad_y;
    for (const auto& l : lines) {
        push_text(px + pad_x + 2.0f * s, cy, s, l.text, l.r, l.g, l.b, 0.97f);
        cy += line_h;
    }

    flush_ui(fb_w, fb_h);
}

bool capture_gl_screenshot(const GlApi& gl, int fb_w, int fb_h, const std::filesystem::path& dir,
                           std::string_view tag, std::filesystem::path* out_path,
                           std::string* error) {
    if (fb_w <= 0 || fb_h <= 0 || !gl.ReadPixels || !gl.BindFramebuffer || !gl.PixelStorei) {
        if (error) *error = "Invalid OpenGL state or framebuffer dimensions";
        return false;
    }

    const std::size_t row_bytes = static_cast<std::size_t>(fb_w) * 4u;
    const std::size_t total_bytes = row_bytes * static_cast<std::size_t>(fb_h);
    std::vector<u8> raw(total_bytes);
    std::vector<u8> flipped(total_bytes);

    gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
    gl.ReadPixels(0, 0, fb_w, fb_h, GL_RGBA, GL_UNSIGNED_BYTE, raw.data());

    for (int y = 0; y < fb_h; ++y) {
        const u8* src = raw.data() + static_cast<std::size_t>(fb_h - 1 - y) * row_bytes;
        u8* dst = flipped.data() + static_cast<std::size_t>(y) * row_bytes;
        std::memcpy(dst, src, row_bytes);
        for (int x = 0; x < fb_w; ++x) {
            dst[static_cast<std::size_t>(x) * 4u + 3u] = 255u;
        }
    }

    std::string clean_tag;
    clean_tag.reserve(tag.size());
    for (char ch : tag) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
            ch == '_' || ch == '-') {
            clean_tag.push_back(ch);
        }
    }
    if (clean_tag.empty()) clean_tag = "SHOT";

    char ts_buf[32] = "00000000_000000";
    const std::time_t now = std::time(nullptr);
    std::tm tm_now{};
#if defined(_WIN32)
    if (localtime_s(&tm_now, &now) == 0) {
        std::strftime(ts_buf, sizeof(ts_buf), "%Y%m%d_%H%M%S", &tm_now);
    }
#else
    if (localtime_r(&now, &tm_now) != nullptr) {
        std::strftime(ts_buf, sizeof(ts_buf), "%Y%m%d_%H%M%S", &tm_now);
    }
#endif

    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        if (error) *error = "Cannot create screenshot directory: " + ec.message();
        return false;
    }

#if SDL_VERSION_ATLEAST(3, 4, 0)
    constexpr const char* kExt = ".png";
#else
    constexpr const char* kExt = ".bmp";
#endif
    const std::string base = "rd_" + clean_tag + "_" + ts_buf;
    std::filesystem::path target = dir / (base + kExt);
    for (int seq = 1; seq <= 999 && std::filesystem::exists(target, ec); ++seq) {
        char sbuf[16];
        std::snprintf(sbuf, sizeof(sbuf), "_%02d", seq);
        target = dir / (base + sbuf + kExt);
    }

    SDL_Surface* surf = SDL_CreateSurfaceFrom(fb_w, fb_h, SDL_PIXELFORMAT_RGBA32, flipped.data(),
                                              static_cast<int>(row_bytes));
    if (!surf) {
        if (error) *error = std::string("SDL_CreateSurfaceFrom failed: ") + SDL_GetError();
        return false;
    }

    const std::string target_str = target.string();
#if SDL_VERSION_ATLEAST(3, 4, 0)
    const bool ok = SDL_SavePNG(surf, target_str.c_str());
#else
    const bool ok = SDL_SaveBMP(surf, target_str.c_str());
#endif
    SDL_DestroySurface(surf);

    if (!ok) {
        if (error) *error = std::string("Screenshot save failed: ") + SDL_GetError();
        return false;
    }
    if (out_path) *out_path = target;
    return true;
}

} // namespace rd::enhanced
