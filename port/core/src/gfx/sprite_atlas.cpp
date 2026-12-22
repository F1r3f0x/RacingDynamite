#include <cstdlib>
#include <new>
#include <rd/core/gfx/sprite_atlas.hpp>

namespace rd::gfx {

SpriteAtlas::SpriteAtlas() = default;

SpriteAtlas::~SpriteAtlas() {
    shutdown();
}

void SpriteAtlas::ensure_initialized() {
    if (!initialized_) {
        init();
    }
}

void SpriteAtlas::init() {
    shutdown();

    rd_sprites_init(&store_);
    initialized_ = true;
}

void SpriteAtlas::shutdown() {
    rd_sprites_destroy(&store_);
    initialized_ = false;
}

static RdSpriteWords sprite_words(const SpriteDesc& src) {
    return {{reinterpret_cast<uintptr_t>(src.name), u32(src.width), u32(src.height),
             src.flags, reinterpret_cast<uintptr_t>(src.pixels), u32(src.stride),
             u32(src.origin_x), u32(src.origin_y)}};
}

i32 SpriteAtlas::register_file_image(const SpriteDesc& src) {
    ensure_initialized();
    RdSpriteWords image;
    if (!rd_create_dispatch(&store_, &image, 0)) return 0;
    // Legacy and TGA loaders replace the visible fields while retaining
    // the two ownership slots from the default descriptor.
    const auto fields = sprite_words(src);
    for (int i = 0; i < 6; ++i) image.words[i] = fields.words[i];
    const int id = rd_image_dispatch(&store_, &image, 0);
    rd_free_dispatch(&image);
    return id;
}

i32 SpriteAtlas::image_op(const SpriteDesc* desc, i32 image_id) {
    ensure_initialized();
    if (!desc) return rd_image_dispatch(&store_, nullptr, image_id);
    const auto image = sprite_words(*desc);
    return rd_image_dispatch(&store_, &image, image_id);
}

SpriteHandleId SpriteAtlas::handle_op(const SpriteDesc* desc, SpriteHandleId handle) {
    ensure_initialized();
    if (!desc) return rd_handle_dispatch(&store_, nullptr, handle);
    const auto image = sprite_words(*desc);
    return rd_handle_dispatch(&store_, &image, handle);
}

const SpriteHandleRecord* SpriteAtlas::get_handle(SpriteHandleId handle) const noexcept {
    if (!initialized_ || !handle || handle > kSpriteHandleCount) return nullptr;
    return &store_.pool.records[handle - 1];
}

SpriteImageEntry SpriteAtlas::get_image(i32 image_id) const noexcept {
    RdSpriteWords copy;
    rd_copy_dispatch(&store_, &copy, image_id);
    const auto& w = copy.words;
    SpriteImageEntry image{};
    if (w[0]) image.name = reinterpret_cast<const char*>(w[0]);
    image.width = i32(w[1]);
    image.height = i32(w[2]);
    image.flags = u32(w[3]);
    image.stride = i32(w[5]);
    if (!w[4] || image.width <= 0 || image.height <= 0) return image;
    if (image.width > 256 || image.height > 256) {
        image.standalone_pixels = {reinterpret_cast<const u8*>(w[4]), std::size_t(image.width) * image.height};
    } else {
        image.atlas_page = reinterpret_cast<const u8*>(w[4] & ~uintptr_t(0xffff));
        image.atlas_u = u8(w[4]);
        image.atlas_v = u8(w[4] >> 8);
    }
    return image;
}

std::size_t SpriteAtlas::page_count() const noexcept {
    std::size_t n = 0;
    for (const auto* p = store_.packing.pages; p != nullptr; p = p->next) {
        ++n;
    }
    return n;
}

std::size_t SpriteAtlas::non_empty_bucket_count() const noexcept {
    std::size_t n = 0;
    for (const auto* b : store_.packing.buckets) {
        if (b != nullptr) {
            ++n;
        }
    }
    return n;
}

u32 hash_resource_name(std::string_view name) noexcept {
    return rd_resource_hash(name.data(), name.size());
}

NamePairTable::~NamePairTable() {
    std::free(control_.storage);
}

void NamePairTable::init() {
    RdNamePairs next{};
    if (!rd_pairs_init(&next)) throw std::bad_alloc();
    std::free(control_.storage);
    control_ = next;
}

void NamePairTable::insert(u32 key, i32 id) {
    if (!control_.storage) init();
    rd_pairs_insert(key, id, &control_);
    if (control_.failed) throw std::bad_alloc();
}

void NamePairTable::remove(u32 key, i32 id) {
    if (control_.storage) rd_pairs_remove(key, id, &control_);
}

i32 NamePairTable::find(u32 key, u32* out_index) const noexcept {
    u32 ignored;
    return control_.storage ? rd_pairs_find(key, &control_, out_index ? out_index : &ignored) : 0;
}

i32 NamePairTable::find_name(std::string_view name) const noexcept {
    return control_.storage ? rd_pairs_named(name.data(), name.size(), &control_) : 0;
}

void convert_rgb24_to_565(const u8* src, i32 width, i32 height, i32 src_pitch,
                          u8* dst, i32 dst_pitch) noexcept {
    if (src && dst && width > 0 && height > 0)
        rd_resource_rgb565(src, width, height, src_pitch, dst, dst_pitch);
}

void build_resource_color_cube(const u8* palette_rgb768, u8* out_cube_32k) noexcept {
    RdResourceSquares squares{};
    rd_resource_cube(&squares, palette_rgb768, out_cube_32k);
}

} // namespace rd::gfx
