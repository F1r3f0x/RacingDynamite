#include <rd/enhanced/gl_ui_renderer.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace rd::enhanced {
namespace {

constexpr float kLogicalW = 640.0f;
constexpr float kLogicalH = 480.0f;

// Standard compact 8x8 ASCII bitmap glyphs for 32..126 (row-major, bit 0 = leftmost pixel).
// Clean legible geometric subset derived from public-domain classic 8x8 monospace bitmap font.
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

const char* kFrameVert = R"GLSL(#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;
out vec2 vUv;
void main() {
    vUv = aUv;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

const char* kFrameFrag = R"GLSL(#version 330 core
in vec2 vUv;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    FragColor = texture(uTex, vUv);
}
)GLSL";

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

GLuint compile_shader(const GlApi& gl, GLenum type, const char* src, std::string* error) {
    const GLuint sh = gl.CreateShader(type);
    gl.ShaderSource(sh, 1, &src, nullptr);
    gl.CompileShader(sh);
    GLint ok = 0;
    gl.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetShaderInfoLog(sh, sizeof(log), nullptr, log);
            *error = std::string("GLSL compile error: ") + log;
        }
        gl.DeleteShader(sh);
        return 0;
    }
    return sh;
}

GLuint link_program(const GlApi& gl, const char* vs_src, const char* fs_src, std::string* error) {
    const GLuint vs = compile_shader(gl, GL_VERTEX_SHADER, vs_src, error);
    if (!vs) return 0;
    const GLuint fs = compile_shader(gl, GL_FRAGMENT_SHADER, fs_src, error);
    if (!fs) {
        gl.DeleteShader(vs);
        return 0;
    }
    const GLuint prog = gl.CreateProgram();
    gl.AttachShader(prog, vs);
    gl.AttachShader(prog, fs);
    gl.LinkProgram(prog);
    gl.DeleteShader(vs);
    gl.DeleteShader(fs);
    GLint ok = 0;
    gl.GetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        if (error) {
            char log[1024]{};
            gl.GetProgramInfoLog(prog, sizeof(log), nullptr, log);
            *error = std::string("GLSL link error: ") + log;
        }
        gl.DeleteProgram(prog);
        return 0;
    }
    return prog;
}

// Overlay layout constants in 640x480 logical space
constexpr float kPanelX = 68.0f;
constexpr float kPanelY = 26.0f;
constexpr float kPanelW = 504.0f;
constexpr float kPanelH = 428.0f;
constexpr float kRowX = 90.0f;
constexpr float kRowW = 460.0f;
constexpr float kRowY0 = 78.0f;
constexpr float kRowH = 20.0f;
constexpr float kRowStep = 22.0f;

} // namespace

GlUiRenderer::~GlUiRenderer() {
    shutdown();
}

void GlUiRenderer::shutdown() {
    if (!gl_) return;
    if (frame_tex_) gl_->DeleteTextures(1, &frame_tex_);
    if (frame_vbo_) gl_->DeleteBuffers(1, &frame_vbo_);
    if (frame_vao_) gl_->DeleteVertexArrays(1, &frame_vao_);
    if (frame_prog_) gl_->DeleteProgram(frame_prog_);
    if (font_tex_) gl_->DeleteTextures(1, &font_tex_);
    if (ui_vbo_) gl_->DeleteBuffers(1, &ui_vbo_);
    if (ui_vao_) gl_->DeleteVertexArrays(1, &ui_vao_);
    if (ui_prog_) gl_->DeleteProgram(ui_prog_);
    frame_tex_ = frame_vbo_ = frame_vao_ = frame_prog_ = 0;
    font_tex_ = ui_vbo_ = ui_vao_ = ui_prog_ = 0;
    tex_w_ = tex_h_ = 0;
    uploaded_gen_ = 0;
    gl_ = nullptr;
}

bool GlUiRenderer::init(const GlApi& api, std::string* error) {
    shutdown();
    gl_ = &api;

    frame_prog_ = link_program(api, kFrameVert, kFrameFrag, error);
    if (!frame_prog_) return false;
    frame_u_tex_ = api.GetUniformLocation(frame_prog_, "uTex");

    api.GenVertexArrays(1, &frame_vao_);
    api.GenBuffers(1, &frame_vbo_);
    api.BindVertexArray(frame_vao_);
    api.BindBuffer(GL_ARRAY_BUFFER, frame_vbo_);
    api.BufferData(GL_ARRAY_BUFFER, 6 * 4 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    api.EnableVertexAttribArray(0);
    api.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    api.EnableVertexAttribArray(1);
    api.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                            reinterpret_cast<const void*>(2 * sizeof(float)));

    api.GenTextures(1, &frame_tex_);
    api.BindTexture(GL_TEXTURE_2D, frame_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    ui_prog_ = link_program(api, kUiVert, kUiFrag, error);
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

    // Build 16x6 glyph atlas (128x48 R8) — bit 7 of each byte is leftmost pixel.
    constexpr int kAtlasW = 128;
    constexpr int kAtlasH = 48;
    std::vector<u8> atlas(kAtlasW * kAtlasH, 0);
    for (int g = 0; g < 95; ++g) {
        const int col = g % 16;
        const int row = g / 16;
        for (int y = 0; y < 8; ++y) {
            const u8 bits = kFont8x8[g][y];
            for (int x = 0; x < 8; ++x) {
                const bool on = ((bits >> x) & 1u) != 0; // classic font8x8 LSB = leftmost
                atlas[(row * 8 + y) * kAtlasW + (col * 8 + x)] = on ? 255u : 0u;
            }
        }
    }
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    api.GenTextures(1, &font_tex_);
    api.BindTexture(GL_TEXTURE_2D, font_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlasW, kAtlasH, 0, GL_RED, GL_UNSIGNED_BYTE,
                   atlas.data());

    api.BindVertexArray(0);
    return true;
}

void GlUiRenderer::compute_logical_transform(int fb_w, int fb_h, float& scale, float& ox,
                                             float& oy) const noexcept {
    if (fb_w <= 0 || fb_h <= 0) {
        scale = 1.0f;
        ox = oy = 0.0f;
        return;
    }
    scale = std::min(static_cast<float>(fb_w) / kLogicalW, static_cast<float>(fb_h) / kLogicalH);
    ox = (static_cast<float>(fb_w) - kLogicalW * scale) * 0.5f;
    oy = (static_cast<float>(fb_h) - kLogicalH * scale) * 0.5f;
}

void GlUiRenderer::draw_indexed_4_3(int fb_w, int fb_h, u32 width, u32 height,
                                    std::span<const u8> pixels, const hal::Palette256& palette,
                                    u64 cache_key, MenuFilter filter) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    gl_->BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl_->Disable(GL_SCISSOR_TEST);
    gl_->Viewport(0, 0, fb_w, fb_h);
    gl_->Disable(GL_DEPTH_TEST);
    gl_->Disable(GL_BLEND);
    gl_->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    gl_->Clear(GL_COLOR_BUFFER_BIT);
    if (width == 0 || height == 0 || pixels.size() < static_cast<std::size_t>(width) * height) {
        return;
    }

    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    const GLint gl_filter = (filter == MenuFilter::linear) ? GL_LINEAR : GL_NEAREST;
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, gl_filter);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, gl_filter);

    if (cache_key == 0 || cache_key != uploaded_gen_ || width != tex_w_ || height != tex_h_) {
        const std::size_t count = static_cast<std::size_t>(width) * height;
        rgba_staging_.resize(count * 4);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& c = palette[pixels[i]];
            rgba_staging_[i * 4 + 0] = c.r;
            rgba_staging_[i * 4 + 1] = c.g;
            rgba_staging_[i * 4 + 2] = c.b;
            rgba_staging_[i * 4 + 3] = 255u;
        }
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (width != tex_w_ || height != tex_h_) {
            gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width),
                            static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                            rgba_staging_.data());
            tex_w_ = width;
            tex_h_ = height;
        } else {
            gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width),
                               static_cast<GLsizei>(height), GL_RGBA, GL_UNSIGNED_BYTE,
                               rgba_staging_.data());
        }
        uploaded_gen_ = cache_key;
    }

    const int unit = std::min(fb_w / 4, fb_h / 3);
    if (unit <= 0) return;
    const float dw = static_cast<float>(unit * 4);
    const float dh = static_cast<float>(unit * 3);
    const float left = static_cast<float>((fb_w - unit * 4) / 2);
    const float top = static_cast<float>((fb_h - unit * 3) / 2);
    const float x0 = (left / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float x1 = ((left + dw) / static_cast<float>(fb_w)) * 2.0f - 1.0f;
    const float y0 = 1.0f - (top / static_cast<float>(fb_h)) * 2.0f;
    const float y1 = 1.0f - ((top + dh) / static_cast<float>(fb_h)) * 2.0f;

    const float quad[24] = {
        x0, y0, 0.0f, 0.0f,
        x1, y0, 1.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y0, 0.0f, 0.0f,
        x1, y1, 1.0f, 1.0f,
        x0, y1, 0.0f, 1.0f,
    };
    gl_->UseProgram(frame_prog_);
    gl_->ActiveTexture(GL_TEXTURE0);
    gl_->BindTexture(GL_TEXTURE_2D, frame_tex_);
    gl_->Uniform1i(frame_u_tex_, 0);
    gl_->BindVertexArray(frame_vao_);
    gl_->BindBuffer(GL_ARRAY_BUFFER, frame_vbo_);
    gl_->BufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
    gl_->DrawArrays(GL_TRIANGLES, 0, 6);
    gl_->BindVertexArray(0);
}

void GlUiRenderer::draw_frame_4_3(int fb_w, int fb_h, const CapturedFrame& frame,
                                  MenuFilter filter) {
    draw_indexed_4_3(fb_w, fb_h, frame.width, frame.height, frame.pixels, frame.palette,
                     frame.generation, filter);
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
    gl_->Disable(GL_BLEND);
}

void GlUiRenderer::draw_settings_badge(int fb_w, int fb_h, bool gamepad_connected,
                                       bool show_graphics_hint, bool classic_graphics) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    float s = 1.0f, ox = 0.0f, oy = 0.0f;
    compute_logical_transform(fb_w, fb_h, s, ox, oy);
    const std::string_view label =
        gamepad_connected ? "[F2 / Back] Enhanced Settings" : "[F2] Enhanced Settings";
    const float w = static_cast<float>(label.size()) * 8.0f + 16.0f;
    const float h = 20.0f;
    const float x = (static_cast<float>(fb_w) - (w + 12.0f) * s);
    const float y = (static_cast<float>(fb_h) - (h + 10.0f) * s);

    begin_ui();
    push_rect(x, y, w * s, h * s, 0.06f, 0.07f, 0.11f, 0.78f);
    push_rect(x, y, 3.0f * s, h * s, 1.0f, 0.816f, 0.165f, 0.95f);
    push_text(x + 9.0f * s, y + 6.0f * s, s, label, 0.95f, 0.96f, 0.98f, 0.95f);
    if (show_graphics_hint) {
        const std::string_view gfx_label =
            classic_graphics
                ? (gamepad_connected ? "[F1 / R3] Enhanced Graphics" : "[F1] Enhanced Graphics")
                : (gamepad_connected ? "[F1 / R3] Original Graphics" : "[F1] Original Graphics");
        const float gw = static_cast<float>(gfx_label.size()) * 8.0f + 16.0f;
        const float gx = (static_cast<float>(fb_w) - (gw + 12.0f) * s);
        const float gy = y - (h + 6.0f) * s;
        push_rect(gx, gy, gw * s, h * s, 0.06f, 0.07f, 0.11f, 0.78f);
        if (classic_graphics) {
            push_rect(gx, gy, 3.0f * s, h * s, 1.0f, 0.816f, 0.165f, 0.95f);
        } else {
            push_rect(gx, gy, 3.0f * s, h * s, 0.85f, 0.22f, 0.18f, 0.95f);
        }
        push_text(gx + 9.0f * s, gy + 6.0f * s, s, gfx_label, 0.95f, 0.96f, 0.98f, 0.95f);
    }
    flush_ui(fb_w, fb_h);
}

void GlUiRenderer::draw_mode_toast(int fb_w, int fb_h, std::string_view text, bool classic_graphics,
                                   float alpha) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0 || text.empty() || alpha <= 0.0f) return;
    const float a = std::clamp(alpha, 0.0f, 1.0f);
    float s = 1.0f, ox = 0.0f, oy = 0.0f;
    compute_logical_transform(fb_w, fb_h, s, ox, oy);
    const float w = static_cast<float>(text.size()) * 8.0f + 20.0f;
    const float h = 22.0f;
    const float x = (static_cast<float>(fb_w) - w * s) * 0.5f;
    const float y = 14.0f * s;

    begin_ui();
    push_rect(x, y, w * s, h * s, 0.06f, 0.07f, 0.11f, 0.84f * a);
    if (classic_graphics) {
        push_rect(x, y, 3.0f * s, h * s, 0.85f, 0.22f, 0.18f, 0.98f * a);
    } else {
        push_rect(x, y, 3.0f * s, h * s, 1.0f, 0.816f, 0.165f, 0.98f * a);
    }
    push_text(x + 11.0f * s, y + 7.0f * s, s, text, 0.96f, 0.97f, 0.99f, 0.98f * a);
    flush_ui(fb_w, fb_h);
}

void GlUiRenderer::draw_settings_overlay(int fb_w, int fb_h, const EnhancedSettingsMenu& menu,
                                         std::string_view status_msg) {
    if (!gl_ || fb_w <= 0 || fb_h <= 0) return;
    float s = 1.0f, ox = 0.0f, oy = 0.0f;
    compute_logical_transform(fb_w, fb_h, s, ox, oy);

    auto lx = [&](float v) { return ox + v * s; };
    auto ly = [&](float v) { return oy + v * s; };

    begin_ui();
    // Full-screen translucent dim backdrop
    push_rect(0.0f, 0.0f, static_cast<float>(fb_w), static_cast<float>(fb_h),
              0.02f, 0.03f, 0.05f, 0.72f);

    // Panel body & crimson top accent bar
    push_rect(lx(kPanelX), ly(kPanelY), kPanelW * s, kPanelH * s, 0.11f, 0.13f, 0.17f, 0.96f);
    push_rect(lx(kPanelX), ly(kPanelY), kPanelW * s, 5.0f * s, 0.75f, 0.15f, 0.15f, 1.0f);

    // Title
    push_text(lx(kRowX), ly(44.0f), 1.0f * s, "ENHANCED EDITION  //  SETTINGS", 1.0f, 0.816f,
              0.165f);
    push_text(lx(kRowX), ly(58.0f), 1.0f * s,
              "Live apply -> enhanced.json  |  Original: F1  Perf: F3", 0.70f, 0.74f, 0.82f);

    const int count = menu.row_count();
    for (int i = 0; i < count; ++i) {
        const float y = kRowY0 + static_cast<float>(i) * kRowStep;
        const bool sel = (i == menu.selected_row());
        const bool enabled = menu.row_enabled(i);
        const bool is_action = (i >= static_cast<int>(SettingsRow::apply));

        if (sel) {
            push_rect(lx(kRowX), ly(y), kRowW * s, kRowH * s, 0.66f, 0.13f, 0.13f, 1.0f);
            push_rect(lx(kRowX), ly(y), 4.0f * s, kRowH * s, 1.0f, 0.816f, 0.165f, 1.0f);
        } else if (is_action) {
            push_rect(lx(kRowX), ly(y), kRowW * s, kRowH * s, 0.19f, 0.23f, 0.30f, 1.0f);
        } else {
            push_rect(lx(kRowX), ly(y), kRowW * s, kRowH * s, 0.15f, 0.18f, 0.24f, 0.90f);
        }

        const float lr = enabled ? 0.95f : 0.45f;
        const float lg = enabled ? 0.96f : 0.48f;
        const float lb = enabled ? 0.98f : 0.54f;
        const std::string label = menu.row_label(i);
        push_text(lx(kRowX + 12.0f), ly(y + 6.0f), 1.0f * s, label, lr, lg, lb);

        if (!is_action) {
            const std::string val = menu.row_value(i);
            const std::string display = menu.row_has_arrows(i) ? ("< " + val + " >") : val;
            const float vw = static_cast<float>(display.size()) * 8.0f;
            const float vx = kRowX + kRowW - 12.0f - vw;
            const float vr = sel && menu.editing_number() ? 1.0f : (enabled ? 1.0f : 0.45f);
            const float vg = sel && menu.editing_number() ? 0.82f : (enabled ? 0.85f : 0.48f);
            const float vb = sel && menu.editing_number() ? 0.16f : (enabled ? 0.40f : 0.54f);
            push_text(lx(vx), ly(y + 6.0f), 1.0f * s, display, vr, vg, vb);
        }
    }

    if (!status_msg.empty()) {
        push_text(lx(kRowX), ly(400.0f), 1.0f * s, status_msg, 0.45f, 0.90f, 0.55f);
    }
    push_text(lx(kRowX), ly(424.0f), 1.0f * s,
              "Up/Down: Select  Left/Right: Change  Enter: Edit/Apply  F2/Esc: Close",
              0.66f, 0.70f, 0.78f);

    flush_ui(fb_w, fb_h);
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

    // Header line (color-coded by FPS)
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

    // Main-loop breakdown
    std::snprintf(buf, sizeof(buf),
                  "Loop  Sim:%.2f(%dx %.1fHz) Aud:%.2f Ren:%.2f UI:%.2f Swp:%.2f Pac:%.2f",
                  data.sim_ms, data.sim_steps_last, data.sim_hz, data.audio_ms, data.render_ms,
                  data.ui_ms, data.swap_ms, data.pace_ms);
    lines.push_back({trunc(buf), 0.92f, 0.95f, 0.99f});

    // Race renderer breakdown (when Enhanced GL race is active)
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

    // Running environment & settings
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
    // Panel backdrop + FPS-colored left accent stripe
    push_rect(px, py, panel_w, panel_h, 0.04f, 0.05f, 0.08f, 0.82f);
    push_rect(px, py, 3.0f * s, panel_h, hr, hg, hb, 0.96f);

    float cy = py + pad_y;
    // Line 0: FPS header
    push_text(px + pad_x + 2.0f * s, cy, s, lines[0].text, lines[0].r, lines[0].g, lines[0].b,
              0.98f);
    cy += line_h + 2.0f * s;

    // Live 120-frame sparkline trough
    const float gx = px + pad_x + 2.0f * s;
    const float gw = panel_w - 2.0f * pad_x - 4.0f * s;
    push_rect(gx, cy, gw, graph_h, 0.08f, 0.10f, 0.15f, 0.92f);

    constexpr float kMaxGraphMs = 40.0f;
    // Reference lines: 16.67ms (60 FPS, subtle green) and 27.78ms (36 Hz, subtle amber)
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

    // Remaining diagnostic text lines
    for (std::size_t i = 1; i < lines.size(); ++i) {
        push_text(px + pad_x + 2.0f * s, cy, s, lines[i].text, lines[i].r, lines[i].g, lines[i].b,
                  0.96f);
        cy += line_h;
    }

    flush_ui(fb_w, fb_h);
}

int GlUiRenderer::hit_test_settings_row(int fb_w, int fb_h, float mx, float my,
                                        const EnhancedSettingsMenu& menu) const noexcept {
    if (fb_w <= 0 || fb_h <= 0) return -1;
    float s = 1.0f, ox = 0.0f, oy = 0.0f;
    compute_logical_transform(fb_w, fb_h, s, ox, oy);
    const float lx = (mx - ox) / s;
    const float ly = (my - oy) / s;
    if (lx < kRowX || lx > kRowX + kRowW) return -1;
    const int count = menu.row_count();
    for (int i = 0; i < count; ++i) {
        const float y = kRowY0 + static_cast<float>(i) * kRowStep;
        if (ly >= y && ly <= y + kRowH) return i;
    }
    return -1;
}

} // namespace rd::enhanced
