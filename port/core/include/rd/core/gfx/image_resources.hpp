#pragma once
#include <rd/core/gfx/sprite_atlas.hpp>
#include <rd/core/hal/vfs.hpp>
#include <span>
#include <rd/core/gfx/resource_queue.h>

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
    i32 publish_mesh(const RdPrimitive& primitive);
    std::span<const u32> mesh_ids() const;
    // Returns an independent descriptor. Release with rd_primitive_free_owned.
    bool copy_mesh(i32 id, RdPrimitive& out) const;
    bool place_meshes(std::span<const u32> meshes, const double position[3], const u32 rotation[3]);
    bool transform_instances(std::span<const u32> ids, const double position[3], const u32 rotation[3]);
    std::span<const u32> instance_ids() const;
    bool project_instance(i32 id, const RdInstance& camera, std::vector<u32>& points) const;
    // Triangle page references are borrowed from this registry.
    bool draw_scene(const RdInstance& camera, class Renderer2D& renderer) const;
    bool scene_triangles(const RdInstance& camera, std::vector<RdTriangle>& output) const;
    RdInstance instance(i32 id) const;
    i32 find(std::string_view name) const;
    std::span<const u32> named_ids() const;
    std::span<const u32> image_ids() const;
    std::span<const u32> packet(i32 named_id) const;
    const SpriteImageEntry* image(i32 image_id) const { return atlas_.get_image(image_id); }

  private:
    SpriteAtlas atlas_;
    RdNamedRegistry registry_{};
    RdResourceTable meshes_{};
    RdInstanceRegistry instances_{};
    void** lists_;
    i32 counts_[5];
};
} // namespace rd::gfx
