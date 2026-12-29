#ifndef RD_ENHANCED_GL_ARTWORK_STORE_HPP
#define RD_ENHANCED_GL_ARTWORK_STORE_HPP

#include <rd/core/types.hpp>
#include <rd/enhanced/gl_api.hpp>

#include <map>
#include <string>
#include <string_view>

namespace rd::assets {
struct RgbaImage;
}

namespace rd::enhanced {

class GlArtworkStore {
  public:
    GlArtworkStore() = default;
    ~GlArtworkStore();

    GlArtworkStore(const GlArtworkStore&) = delete;
    GlArtworkStore& operator=(const GlArtworkStore&) = delete;

    void init(const GlApi& api) noexcept;
    void shutdown() noexcept;

    // Upload a private premultiplied RGBA8 copy with mipmaps. A null image clears id.
    // Returns false if GL is inactive or upload fails.
    bool set(std::string_view id, const rd::assets::RgbaImage* image);
    void clear() noexcept;
    void swap(GlArtworkStore& other) noexcept;

    GLuint find(std::string_view id) const noexcept;
    GLuint find_indexed(std::string_view prefix, i32 index) const;
    GLuint find_trophy(i32 tier, i32 place) const;
    bool empty() const noexcept { return textures_.empty(); }

  private:
    const GlApi* gl_ = nullptr;
    std::map<std::string, GLuint, std::less<>> textures_;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_ARTWORK_STORE_HPP
