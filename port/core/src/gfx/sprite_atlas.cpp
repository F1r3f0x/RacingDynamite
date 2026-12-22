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

    default_image_ = {};
    default_image_.name = "default";
    rd_packing_init(&packing_);

    rd_sprite_handles_init(&pool_);
    initialized_ = true;
}

void SpriteAtlas::shutdown() {
    for (i32 id = rd_next_image(0, &images_); id >= 0; id = rd_next_image(id, &images_))
        delete reinterpret_cast<SpriteImageEntry*>(images_.records[id]);
    std::free(images_.records);
    images_ = {1, 0, 0, nullptr};

    rd_packing_dispose(&packing_);
    pool_.cursor = 0;
    initialized_ = false;
}

void SpriteAtlas::assign_packing(SpriteImageEntry& entry, const SpriteDesc& src) {
    const auto w = entry.width, h = entry.height;
    if (w <= 0 || h <= 0) return;
    RdPackingImage image{w, h, reinterpret_cast<uintptr_t>(src.pixels), src.stride};
    if (w > 256 || h > 256) {
        // Windows retains the source here. The portable loader owns a copy
        // because input spans can expire before the first draw.
        if (src.pixels) {
            entry.standalone_pixels.resize(std::size_t(w) * h);
            entry.stride = w;
            RdPackingImage target{w, h, reinterpret_cast<uintptr_t>(entry.standalone_pixels.data()), w};
            rd_copy_sprite_pixels(&image, &target);
        }
        return;
    }
    if (!src.pixels) {
        static const u8 blank[256]{};
        image.pixels = reinterpret_cast<uintptr_t>(blank);
        image.stride = 0;
    }
    if (!rd_packing_assign(&packing_, &image)) throw std::bad_alloc();
    entry.atlas_page = reinterpret_cast<u8*>(image.pixels & ~uintptr_t(0xffff));
    entry.atlas_u = u8(image.pixels);
    entry.atlas_v = u8(image.pixels >> 8);
    entry.stride = image.stride;
}

void SpriteAtlas::release_packing(SpriteImageEntry& entry) {
    if (entry.atlas_page) {
        auto* pixels = entry.atlas_page + (std::size_t(entry.atlas_v) << 8) + entry.atlas_u;
        RdPackingImage image{entry.width, entry.height, reinterpret_cast<uintptr_t>(pixels), entry.stride};
        rd_packing_release(&packing_, &image);
    }
    entry.atlas_page = nullptr;
    entry.atlas_u = entry.atlas_v = 0;
    entry.standalone_pixels.clear();
}

i32 SpriteAtlas::image_op(const SpriteDesc* desc, i32 image_id) {
    ensure_initialized();

    image_id = rd_image_slot(&images_, desc != nullptr, image_id);
    if (!image_id) return 0;
    auto& address = images_.records[image_id];
    auto* slot = reinterpret_cast<SpriteImageEntry*>(address);
    if (slot) release_packing(*slot);
    if (!desc) {
        delete slot;
        address = 0;
        return 0;
    }
    if (!slot) {
        slot = new SpriteImageEntry();
        address = reinterpret_cast<uintptr_t>(slot);
    }
    slot->name = (desc->name != nullptr) ? desc->name : "";
    slot->width = desc->width;
    slot->height = desc->height;
    slot->flags = desc->flags;
    slot->stride = desc->stride;
    assign_packing(*slot, *desc);
    return image_id;
}

SpriteHandleId SpriteAtlas::handle_op(const SpriteDesc* desc, SpriteHandleId handle) {
    ensure_initialized();

    RdSpriteWords descriptor{};
    if (desc) {
        descriptor = {{reinterpret_cast<uintptr_t>(desc->name), u32(desc->width), u32(desc->height),
                       desc->flags, reinterpret_cast<uintptr_t>(desc->pixels), u32(desc->stride),
                       u32(desc->origin_x), u32(desc->origin_y)}};
    }
    return rd_sprite_handle_op(&pool_, desc ? &descriptor : nullptr, handle,
        [](void* context, const RdSpriteWords* data, i32 id) {
            auto& atlas = *static_cast<SpriteAtlas*>(context);
            if (!data) return atlas.image_op(nullptr, id);
            const auto& w = data->words;
            SpriteDesc image{reinterpret_cast<const char*>(w[0]), i32(w[1]), i32(w[2]), u32(w[3]),
                             reinterpret_cast<const u8*>(w[4]), i32(w[5])};
            return atlas.image_op(&image, id);
        }, this);
}

const SpriteHandleRecord* SpriteAtlas::get_handle(SpriteHandleId handle) const noexcept {
    if (!initialized_ || handle == 0 || handle > kSpriteHandleCount) {
        return nullptr;
    }
    return &pool_.records[handle - 1];
}

const SpriteImageEntry* SpriteAtlas::get_image(i32 image_id) const noexcept {
    if (!initialized_ || image_id <= 0 || image_id >= images_.capacity) {
        return &default_image_;
    }
    auto* ptr = reinterpret_cast<const SpriteImageEntry*>(images_.records[image_id]);
    return ptr ? ptr : &default_image_;
}

std::size_t SpriteAtlas::page_count() const noexcept {
    std::size_t n = 0;
    for (const auto* p = packing_.pages; p != nullptr; p = p->next) {
        ++n;
    }
    return n;
}

std::size_t SpriteAtlas::non_empty_bucket_count() const noexcept {
    std::size_t n = 0;
    for (const auto* b : packing_.buckets) {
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
