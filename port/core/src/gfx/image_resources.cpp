#include <cstdlib>
#include <new>
#include <rd/core/gfx/image_resources.hpp>
#include <rd/core/gfx/resource_c.h>

namespace rd::gfx {
bool read_resource(hal::IFileSystem& files, const char* prefix, const char* name, std::vector<u8>& data) {
    char path[256];
    return rd_resource_path(path, prefix, name) && files.read_file(path, data);
}

ImageResources::ImageResources() : lists_(static_cast<void**>(std::malloc(5 * sizeof(void*)))) {
    if (!lists_) throw std::bad_alloc();
    if (!rd_named_init(&registry_)) {
        std::free(lists_);
        throw std::bad_alloc();
    }
    rd_resource_init(lists_, counts_);
    rd_line_init(&meshes_);
    rd_instances_init(&instances_);
}

ImageResources::~ImageResources() {
    rd_instances_destroy(&instances_);
    rd_line_destroy(&meshes_);
    rd_named_destroy(&registry_);
    rd_resource_free(lists_);
}

i32 ImageResources::publish_mesh(const RdPrimitive& primitive) {
    const auto id = rd_line_op(&meshes_, &primitive, 0);
    if (!id) return 0;
    if (!rd_resource_append(&lists_[3], &counts_[3], id)) {
        rd_line_op(&meshes_, nullptr, id);
        return 0;
    }
    return id;
}

std::span<const u32> ImageResources::mesh_ids() const {
    return {static_cast<const u32*>(lists_[3]), size_t(counts_[3])};
}

bool ImageResources::copy_mesh(i32 id, RdPrimitive& out) const {
    return id >= 8 && id < meshes_.capacity && rd_line_copy(&meshes_, &out, id);
}

bool ImageResources::place_meshes(std::span<const u32> meshes, const double position[3], const u32 rotation[3]) {
    return rd_instances_transform(&instances_, meshes.data(), meshes.size(), nullptr, 0, position, rotation,
                                  &lists_[2], &counts_[2]);
}

bool ImageResources::transform_instances(std::span<const u32> ids, const double position[3], const u32 rotation[3]) {
    if (ids.empty()) return true;
    return rd_instances_transform(&instances_, nullptr, 0, ids.data(), ids.size(), position, rotation,
                                  &lists_[2], &counts_[2]);
}

std::span<const u32> ImageResources::instance_ids() const {
    return {static_cast<const u32*>(lists_[2]), size_t(counts_[2])};
}

RdInstance ImageResources::instance(i32 id) const {
    RdInstance result{};
    rd_instance_copy(&instances_, &result, id);
    return result;
}

std::span<const u32> ImageResources::named_ids() const {
    return {static_cast<const u32*>(lists_[1]), size_t(counts_[1])};
}

std::span<const u32> ImageResources::image_ids() const {
    return {static_cast<const u32*>(lists_[4]), size_t(counts_[4])};
}

i32 ImageResources::find(std::string_view name) const {
    return rd_pairs_named(name.data(), name.size(), &registry_.names);
}

std::span<const u32> ImageResources::packet(i32 id) const {
    const auto* record = rd_named_get(&registry_, id);
    if (!record) return {};
    return {record->prefix.parameters, 4};
}

i32 ImageResources::load(hal::IFileSystem& files, const char* prefix, const char* name, Format format) {
    std::vector<u8> data;
    if (!read_resource(files, prefix, name, data)) return 0;
    RdImageLayout layout{};
    const auto decode = format == Format::legacy ? rd_legacy_layout : rd_tga_layout;
    if (!decode(data.data(), data.size(), &layout) || layout.width <= 0 || layout.height <= 0 ||
        layout.offset > data.size() || size_t(layout.height) > (data.size() - layout.offset) / layout.stride)
        return 0;

    const SpriteDesc desc{name, layout.width, layout.height, 0, data.data() + layout.offset,
                          i32(layout.stride)};
    const i32 image_id = atlas_.image_op(&desc, 0);
    if (!image_id) return 0;
    RdNamedDescriptor primitive{};
    if (!rd_named_copy(&registry_, &primitive, 0)) {
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    u32 packet[4];
    rd_resource_packet(packet, image_id);
    primitive.prefix.name = name;
    primitive.prefix.parameters = packet;
    const i32 named_id = rd_named_op(&registry_, &primitive, 0, sizeof(packet));
    rd_named_free(&primitive);
    if (!named_id) {
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    const bool added = rd_resource_append(&lists_[1], &counts_[1], named_id);
    if (!added || !rd_resource_append(&lists_[4], &counts_[4], image_id)) {
        if (added) --counts_[1];
        rd_named_op(&registry_, nullptr, named_id, 0);
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    return named_id;
}
} // namespace rd::gfx
