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
    rd_resource_init(lists_, counts_);
}

ImageResources::~ImageResources() {
    rd_resource_free(lists_);
}

std::span<const u32> ImageResources::named_ids() const {
    return {static_cast<const u32*>(lists_[1]), size_t(counts_[1])};
}

std::span<const u32> ImageResources::image_ids() const {
    return {static_cast<const u32*>(lists_[4]), size_t(counts_[4])};
}

i32 ImageResources::find(std::string_view name) const {
    return names_.find_name(name);
}

const std::array<u32, 4>* ImageResources::packet(i32 id) const {
    return id > 0 && size_t(id) <= packets_.size() ? &packets_[id - 1] : nullptr;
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
    const i32 named_id = i32(packets_.size()) + 1;
    const bool added = rd_resource_append(&lists_[1], &counts_[1], named_id);
    if (!added || !rd_resource_append(&lists_[4], &counts_[4], image_id)) {
        if (added) --counts_[1];
        atlas_.image_op(nullptr, image_id);
        return 0;
    }
    rd_resource_packet(packets_.emplace_back().data(), image_id);
    names_.insert(hash_resource_name(name), named_id);
    return named_id;
}
} // namespace rd::gfx
