#ifndef RD_UI_HD_MENU_BACKDROP_HPP
#define RD_UI_HD_MENU_BACKDROP_HPP

#include <rd/core/formats/menu_3d_formats.hpp>
#include <rd/core/gfx/lisa/lisa_textures.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>

#include <array>
#include <span>
#include <string>
#include <vector>

namespace rd::assets {
struct TfxPatchBundle;
}

namespace rd::ui {

enum class BackdropAspect : u8 {
    cover,
    aspect_4_3,
};

class HdMenuBackdrop {
  public:
    HdMenuBackdrop() = default;
    ~HdMenuBackdrop();

    HdMenuBackdrop(const HdMenuBackdrop&) = delete;
    HdMenuBackdrop& operator=(const HdMenuBackdrop&) = delete;

    bool init_gl(const GlApi& api, std::string* error = nullptr);
    void shutdown_gl();

    bool load_assets(hal::IFileSystem& files, std::string* error = nullptr);
    void unload_assets();

    bool apply_tfx_patch(const rd::assets::TfxPatchBundle& bundle);
    void clear_tfx_patch() noexcept;

    bool assets_loaded() const noexcept { return assets_loaded_; }
    bool has_tfx_textures() const noexcept { return has_tfx_textures_; }
    u32 current_frame_index() const noexcept { return current_frame_; }
    const gfx::LisaTextures& textures() const noexcept { return textures_; }
    const gfx::LisaTextures& tfx_textures() const noexcept { return tfx_textures_; }
    const hal::Palette256& palette() const noexcept { return palette_; }

    void advance(f64 delta_seconds);

    PixelRect compute_canvas(i32 fb_w, i32 fb_h, BackdropAspect aspect) const noexcept;

    bool render_indexed(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h, BackdropAspect aspect,
                        std::span<const HdPageBinding> hd_pages = {},
                        GlideRenderOptions glide = {});
    void resolve_backdrop(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h, BackdropAspect aspect,
                          GLuint target_fbo = 0);
    void render_procedural_fallback(i32 fb_w, i32 fb_h, GLuint target_fbo = 0);
    void render(GlIndexedPipeline& pipeline, i32 fb_w, i32 fb_h, BackdropAspect aspect,
                GLuint target_fbo = 0);

  private:
    struct FrameSlice {
        std::span<const u8> points;
        std::span<const u8> commands;
    };

    struct DecodedPrim {
        u8 opcode = 0;
        u8 table = 0;
        u8 color = 0;
        u16 shading = 0;
        i32 sheet = 0;
        std::array<i32, 6> xy{};
        std::array<i32, 6> uv{};
        i32 half_u = 0;
        i32 half_v = 0;
        i32 width = 0;
        i32 height = 0;
    };

    bool decode_frame(u32 frame_idx);

    const GlApi* gl_ = nullptr;
    GLuint proc_prog_ = 0;
    GLuint proc_vao_ = 0;
    GLuint proc_vbo_ = 0;
    GLint proc_u_res_ = -1;
    GLint proc_u_time_ = -1;
    f32 proc_time_ = 0.0f;

    bool assets_loaded_ = false;
    std::vector<u8> pfm_data_;
    hal::Palette256 palette_{};
    std::vector<u8> menu_tab_;
    std::vector<u8> canada_shd_;
    std::vector<u8> transparent_;
    gfx::LisaTextures textures_;
    gfx::LisaTextures tfx_textures_;
    bool has_tfx_textures_ = false;
    std::vector<formats::PsqSequence> sequences_;
    std::vector<FrameSlice> frames_;
    std::vector<u32> triangles_;
    std::vector<u32> quads_;
    std::vector<u32> coordinates_;
    std::vector<DecodedPrim> prims_;

    i32 sequence_ = 0;
    i32 offset_ = 0;
    f64 phase_ = 0.0;
    u32 current_frame_ = 0;
};

} // namespace rd::ui

#endif // RD_UI_HD_MENU_BACKDROP_HPP
