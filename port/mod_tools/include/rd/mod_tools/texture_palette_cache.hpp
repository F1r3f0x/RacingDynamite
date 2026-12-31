#ifndef RD_MOD_TOOLS_TEXTURE_PALETTE_CACHE_HPP
#define RD_MOD_TOOLS_TEXTURE_PALETTE_CACHE_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/gl_api.hpp>

#include <vector>

namespace rd::mod_tools {

class TexturePaletteCache {
  public:
    TexturePaletteCache() = default;
    ~TexturePaletteCache();

    TexturePaletteCache(const TexturePaletteCache&) = delete;
    TexturePaletteCache& operator=(const TexturePaletteCache&) = delete;

    void init(const rd::ui::GlApi& gl);
    void shutdown();
    void rebuild_from_context(const EngineContext& ctx);

    std::size_t page_count() const noexcept { return textures_.size(); }
    GLuint texture_for_page(std::size_t page_index) const noexcept;

  private:
    const rd::ui::GlApi* gl_ = nullptr;
    std::vector<GLuint> textures_;
    i32 cached_track_ = -1;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TEXTURE_PALETTE_CACHE_HPP
