#include <rd/mod_tools/texture_palette_cache.hpp>

#include <algorithm>
#include <span>
#include <vector>

namespace rd::mod_tools {

TexturePaletteCache::~TexturePaletteCache() {
    shutdown();
}

void TexturePaletteCache::init(const rd::ui::GlApi& gl) {
    shutdown();
    gl_ = &gl;
}

void TexturePaletteCache::shutdown() {
    if (gl_ && !textures_.empty()) {
        gl_->DeleteTextures(static_cast<GLsizei>(textures_.size()), textures_.data());
    }
    textures_.clear();
    gl_ = nullptr;
    cached_track_ = -1;
}

void TexturePaletteCache::rebuild_from_context(const EngineContext& ctx) {
    if (!gl_) return;
    if (!textures_.empty()) {
        gl_->DeleteTextures(static_cast<GLsizei>(textures_.size()), textures_.data());
        textures_.clear();
    }
    cached_track_ = ctx.world.track.index;

    const auto& pal = ctx.primary_surface.palette;
    std::vector<u8> rgba(256u * 256u * 4u, 255u);

    auto upload_page = [&](std::span<const u8> page) {
        if (page.size() < 65536u) return;
        for (std::size_t i = 0; i < 65536u; ++i) {
            const u8 idx = page[i];
            rgba[i * 4u + 0u] = pal[idx].r;
            rgba[i * 4u + 1u] = pal[idx].g;
            rgba[i * 4u + 2u] = pal[idx].b;
            rgba[i * 4u + 3u] = (idx == 0u) ? 180u : 255u;
        }
        GLuint tex = 0;
        gl_->GenTextures(1, &tex);
        gl_->BindTexture(GL_TEXTURE_2D, tex);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                        rgba.data());
        textures_.push_back(tex);
    };

    gl_->ActiveTexture(GL_TEXTURE0);
    // Prefer track sheet 0 from ctx.lisa.textures (remains resident throughout the race).
    if (!ctx.lisa.textures.sheets.empty()) {
        const auto sheet = ctx.lisa.textures.sheets[0].mip_level(0);
        const std::size_t pages_in_sheet = std::min<std::size_t>(sheet.size() / 65536u, 32u);
        for (std::size_t p = 0; p < pages_in_sheet; ++p) {
            upload_page(sheet.subspan(p * 65536u, 65536u));
        }
    }
    if (textures_.empty()) {
        for (const auto& page : ctx.world.loading.pages) {
            const std::size_t count = std::min<std::size_t>(page.size() / 65536u, 32u);
            for (std::size_t p = 0; p < count; ++p) {
                upload_page(std::span<const u8>(page).subspan(p * 65536u, 65536u));
            }
        }
    }
    gl_->BindTexture(GL_TEXTURE_2D, 0);
}

GLuint TexturePaletteCache::texture_for_page(std::size_t page_index) const noexcept {
    if (page_index >= textures_.size()) return 0;
    return textures_[page_index];
}

} // namespace rd::mod_tools
