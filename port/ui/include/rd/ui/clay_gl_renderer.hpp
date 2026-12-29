#ifndef RD_UI_CLAY_GL_RENDERER_HPP
#define RD_UI_CLAY_GL_RENDERER_HPP

#include <clay.h>

#include <rd/core/types.hpp>
#include <rd/ui/custom_commands.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/menu_band_compositor.hpp>
#include <rd/ui/ui_font_atlas.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace rd::ui {

class ProceduralChromeRenderer;

class ClayGlRenderer {
  public:
    ClayGlRenderer() = default;
    ~ClayGlRenderer();

    ClayGlRenderer(const ClayGlRenderer&) = delete;
    ClayGlRenderer& operator=(const ClayGlRenderer&) = delete;

    bool init(const GlApi& api, std::string* error = nullptr);
    void shutdown();
    void invalidate_asset_cache() noexcept;

    // Pass 1: Composite indexed Ignition chrome (MENUBKG.DAT bands, IGN_LOGO.PIC, N_SYSGFX.PIC
    // corners) directly onto GlIndexedPipeline's RG8UI buffer via MENU.TAB before palette resolve.
    bool render_indexed_pass(Clay_RenderCommandArray cmds, GlIndexedPipeline& pipeline,
                             MenuBandCompositor& bands, const MenuAssetBundle& assets,
                             f32 layout_w, f32 layout_h, i32 fb_w, i32 fb_h);

    // Pass 2: Render all true-color Clay commands (RECTANGLE, BORDER, TEXT, IMAGE, SCISSOR, CUSTOM)
    // onto target_fbo (default 0) with strict GL state hygiene on entry and exit.
    void render_rgba_pass(Clay_RenderCommandArray cmds, UiFontAtlas& font_atlas,
                          const MenuAssetBundle* assets, f32 layout_w, f32 layout_h, i32 fb_w,
                          i32 fb_h, bool indexed_pass_done, GLuint target_fbo = 0,
                          ProceduralChromeRenderer* pill_chrome = nullptr, bool hd_fonts = false);

  private:
    struct Vertex {
        f32 x, y;               // Logical layout coords
        f32 u, v;               // Texture UVs or local pixel coords inside rect
        f32 r, g, b, a;         // Normalized RGBA
        f32 rect_w, rect_h;     // Rect dimensions in logical px (for SDF modes)
        f32 rad_tl, rad_tr, rad_br, rad_bl; // Corner radii
        f32 bw_l, bw_r, bw_t, bw_b;         // Border widths (mode 1)
        f32 mode;               // 0=solid/SDF rect, 1=border, 2=RGBA tex, 3=R8 alpha mask
    };

    struct TextSlice {
        std::size_t first = 0;
        std::size_t count = 0;
    };

    void ensure_gradient_texture(const MenuAssetBundle* assets);
    void ensure_rgba_sprites(const MenuAssetBundle* assets);
    GLuint upload_band_rgba(const CustomCommand& cc, const MenuAssetBundle& assets);

    void flush_batch(f32 layout_w, f32 layout_h);
    void set_batch_texture(GLuint tex, f32 layout_w, f32 layout_h);
    void push_quad(f32 x0, f32 y0, f32 x1, f32 y1, f32 u0, f32 v0, f32 u1, f32 v1,
                   const Clay_Color& col, f32 mode, const Clay_CornerRadius& radii = {},
                   const Clay_BorderWidth& border = {});
    void draw_ignition_card(const Clay_BoundingBox& bb, const CustomCommand& cc,
                            const MenuAssetBundle* assets, f32 layout_w, f32 layout_h);
    void draw_ignition_pill(const Clay_BoundingBox& bb, const CustomCommand& cc,
                            const MenuAssetBundle* assets, f32 layout_w, f32 layout_h);
    void draw_ignition_progress(const Clay_BoundingBox& bb, const CustomCommand& cc,
                                f32 layout_w, f32 layout_h);
    void draw_band_group_rgba(const Clay_BoundingBox& bb, const CustomCommand& cc,
                              const MenuAssetBundle* assets, f32 layout_w, f32 layout_h);
    void apply_scissor_top(i32 fb_w, i32 fb_h);

    const GlApi* gl_ = nullptr;
    GLuint prog_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLint u_layout_ = -1;
    GLint u_tex_ = -1;

    GLuint grad_tex_ = 0;
    bool grad_is_retail_ = false;
    bool grad_uploaded_ = false;

    GLuint logo_rgba_tex_ = 0;
    std::array<GLuint, 4> corner_rgba_tex_{};
    bool sprites_uploaded_ = false;

    GLuint band_rgba_tex_ = 0;
    i32 band_tex_w_ = 0;
    i32 band_tex_h_ = 0;
    std::vector<u8> band_idx_scratch_;
    std::vector<u8> band_rgba_scratch_;

    GLuint bound_tex_ = 0;
    std::vector<Vertex> verts_;
    std::vector<PixelRect> scissor_stack_;
    std::vector<GlyphQuad> glyph_scratch_;
    std::vector<TextSlice> text_slices_;
};

} // namespace rd::ui

#endif // RD_UI_CLAY_GL_RENDERER_HPP
