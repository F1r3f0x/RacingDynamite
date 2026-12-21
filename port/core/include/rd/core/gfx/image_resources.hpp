#pragma once
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/core/hal/vfs.hpp>
#include <span>

namespace rd::gfx {
bool read_resource(hal::IFileSystem& files, const char* prefix, const char* name, std::vector<u8>& data);

// Mesh images have separate image and named-primitive IDs. The packet's
// third word refers to the image, never a pointer into a temporary file.
class ImageResources {
  public:
    enum class Format { legacy, tga };
    ImageResources();
    ~ImageResources();
    ImageResources(const ImageResources&) = delete;
    ImageResources& operator=(const ImageResources&) = delete;

    i32 load(hal::IFileSystem& files, const char* prefix, const char* name, Format format);
    i32 find(std::string_view name) const;
    std::span<const u32> named_ids() const;
    std::span<const u32> image_ids() const;
    const std::array<u32, 4>* packet(i32 named_id) const;
    const SpriteImageEntry* image(i32 image_id) const { return atlas_.get_image(image_id); }

  private:
    SpriteAtlas atlas_;
    NamePairTable names_;
    std::vector<std::array<u32, 4>> packets_;
    void** lists_;
    i32 counts_[5];
};
} // namespace rd::gfx
