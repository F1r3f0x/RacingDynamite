#include <rd/enhanced/gl_artwork_store.hpp>

#include <rd/assets/asset_registry.hpp>

#include <SDL3/SDL.h>

#include <cstddef>

namespace rd::enhanced {

GlArtworkStore::~GlArtworkStore() {
    shutdown();
}

void GlArtworkStore::init(const GlApi& api) noexcept {
    shutdown();
    gl_ = &api;
}

void GlArtworkStore::clear() noexcept {
    if (gl_) {
        for (const auto& [id, texture] : textures_) gl_->DeleteTextures(1, &texture);
    }
    textures_.clear();
}

void GlArtworkStore::shutdown() noexcept {
    clear();
    gl_ = nullptr;
}

void GlArtworkStore::swap(GlArtworkStore& other) noexcept {
    std::swap(gl_, other.gl_);
    textures_.swap(other.textures_);
}

bool GlArtworkStore::set(std::string_view id, const rd::assets::RgbaImage* image) {
    if (!gl_) return false;
    if (const auto it = textures_.find(id); it != textures_.end()) {
        gl_->DeleteTextures(1, &it->second);
        textures_.erase(it);
    }
    if (!image) return true;
    const std::string key(id);
    GLint limit = 0;
    gl_->GetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
    if (image->width <= 0 || image->height <= 0 || image->width > limit || image->height > limit ||
        image->pixels.size() != std::size_t(image->width) * image->height * 4) {
        SDL_Log("Cannot upload %s with dimensions %dx%d", key.c_str(), image->width, image->height);
        return false;
    }

    // Filter transparent edges without letting the RGB of transparent pixels
    // bleed into the sprite. The registry retains the original straight alpha.
    auto rgba = image->pixels;
    for (std::size_t i = 0; i < rgba.size(); i += 4) {
        for (int c = 0; c < 3; ++c)
            rgba[i + c] = static_cast<u8>((rgba[i + c] * rgba[i + 3] + 127) / 255);
    }
    while (gl_->GetError() != GL_NO_ERROR) {}
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_->ActiveTexture(GL_TEXTURE0);
    GLuint texture = 0;
    gl_->GenTextures(1, &texture);
    gl_->BindTexture(GL_TEXTURE_2D, texture);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image->width, image->height, 0, GL_RGBA,
                    GL_UNSIGNED_BYTE, rgba.data());
    gl_->GenerateMipmap(GL_TEXTURE_2D);
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    if (const GLenum error = gl_->GetError(); error != GL_NO_ERROR) {
        SDL_Log("Cannot upload %s (GL error %u)", key.c_str(), error);
        gl_->DeleteTextures(1, &texture);
        return false;
    }
    textures_.emplace(key, texture);
    return true;
}

GLuint GlArtworkStore::find(std::string_view id) const noexcept {
    const auto it = textures_.find(id);
    return it == textures_.end() ? 0 : it->second;
}

GLuint GlArtworkStore::find_indexed(std::string_view prefix, i32 index) const {
    if (textures_.empty() || index < 0) return 0;
    return find(std::string(prefix) + std::to_string(index));
}

GLuint GlArtworkStore::find_trophy(i32 tier, i32 place) const {
    if (textures_.empty() || tier < 0 || tier > 3 || place < 0 || place > 2) return 0;
    return find("hud.trophy." + std::to_string(tier) + "." + std::to_string(place));
}

} // namespace rd::enhanced
