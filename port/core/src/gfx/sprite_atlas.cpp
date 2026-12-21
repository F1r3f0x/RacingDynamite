#include <algorithm>
#include <cstring>
#include <rd/core/gfx/sprite_atlas.hpp>

namespace rd::gfx {

namespace {
constexpr std::size_t kTableGrowStep = 1000;
constexpr i32 kInitialColorDist = 0x7F000000;

template <typename Node>
void link_node(Node* prev, Node* cur, Node* next) noexcept {
    cur->next = next;
    cur->prev = prev;
    if (prev != nullptr) {
        prev->next = cur;
    }
    if (next != nullptr) {
        next->prev = cur;
    }
}

template <typename Node>
Node* find_gap(i32 size, Node* first, bool& insert_at_head) noexcept {
    if (first == nullptr || static_cast<i32>(first->range_start) >= size) {
        insert_at_head = true;
        return nullptr;
    }
    insert_at_head = false;
    Node* cur = first;
    while (cur != nullptr) {
        Node* next = cur->next;
        const u32 limit = (next != nullptr) ? next->range_start : 256u;
        if (static_cast<i32>(limit - cur->range_end) >= size) {
            return cur;
        }
        cur = next;
    }
    return nullptr;
}
} // namespace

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
    next_image_id_ = 1;
    images_.clear();
    buckets_.fill(nullptr);
    pages_ = nullptr;

    free_cursor_ = static_cast<u32>(kSpriteHandleCount);
    for (std::size_t i = 0; i < kSpriteHandleCount; ++i) {
        free_list_[i] = static_cast<SpriteHandleId>(i + 1);
        handles_[i] = {};
    }
    initialized_ = true;
}

void SpriteAtlas::shutdown() {
    for (auto& img : images_) {
        img.reset();
    }
    images_.clear();

    for (std::size_t i = 0; i < kSpritePackingBucketCount; ++i) {
        PackingBucket* b = buckets_[i];
        while (b != nullptr) {
            PackingBucket* next_b = b->next;
            delete b;
            b = next_b;
        }
        buckets_[i] = nullptr;
    }

    PackingPage* page = pages_;
    while (page != nullptr) {
        PackingStrip* strip = page->children;
        while (strip != nullptr) {
            PackingLeaf* leaf = strip->children;
            while (leaf != nullptr) {
                PackingLeaf* next_l = leaf->next;
                delete leaf;
                leaf = next_l;
            }
            PackingStrip* next_s = strip->next;
            delete strip;
            strip = next_s;
        }
        PackingPage* next_p = page->next;
        delete page;
        page = next_p;
    }
    pages_ = nullptr;
    free_cursor_ = 0;
    next_image_id_ = 1;
    initialized_ = false;
}

void SpriteAtlas::grow_image_table() {
    images_.resize(images_.size() + kTableGrowStep);
}

SpriteAtlas::PackingPage* SpriteAtlas::add_page() {
    auto* page = new PackingPage();
    page->next = pages_;
    if (pages_ != nullptr) {
        pages_->prev = page;
    }
    pages_ = page;
    return page;
}

SpriteAtlas::PackingBucket* SpriteAtlas::add_bucket(i32 height, PackingPage* first_page) {
    PackingPage* page = first_page;
    PackingStrip* prev_strip = nullptr;
    bool insert_at_head = false;

    for (;;) {
        if (page == nullptr) {
            page = add_page();
            continue;
        }
        prev_strip = find_gap(height, page->children, insert_at_head);
        if (insert_at_head || prev_strip != nullptr) {
            break;
        }
        page = page->next;
    }

    auto* strip = new PackingStrip();
    if (insert_at_head) {
        strip->range_start = 0;
        strip->range_end = static_cast<u32>(height);
        strip->pixels = page->pixels.data();
        strip->next = page->children;
        if (page->children != nullptr) {
            page->children->prev = strip;
        }
        page->children = strip;
    } else {
        strip->range_start = prev_strip->range_end;
        strip->range_end = prev_strip->range_end + static_cast<u32>(height);
        strip->pixels = page->pixels.data() + (strip->range_start << 8);
        link_node(prev_strip, strip, prev_strip->next);
    }

    auto* bucket = new PackingBucket();
    const auto idx = static_cast<std::size_t>(height);
    bucket->next = buckets_[idx];
    bucket->strip = strip;
    buckets_[idx] = bucket;
    return bucket;
}

void SpriteAtlas::assign_packing(SpriteImageEntry& entry, const SpriteDesc& src) {
    const i32 height = entry.height;
    const i32 width = entry.width;
    if (height <= 0 || height > 256 || width <= 0 || width > 256) {
        // Large or degenerate sprites keep standalone pixel storage.
        entry.atlas_page = nullptr;
        entry.atlas_u = 0;
        entry.atlas_v = 0;
        if (width > 0 && height > 0 && src.pixels != nullptr) {
            entry.stride = width;
            entry.standalone_pixels.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0u);
            for (i32 r = 0; r < height; ++r) {
                std::memcpy(entry.standalone_pixels.data() + static_cast<std::size_t>(r) * static_cast<std::size_t>(width),
                            src.pixels + static_cast<std::ptrdiff_t>(r) * static_cast<std::ptrdiff_t>(src.stride),
                            static_cast<std::size_t>(width));
            }
        }
        return;
    }

    const auto bidx = static_cast<std::size_t>(height);
    for (;;) {
        PackingBucket* bucket = buckets_[bidx];
        if (bucket == nullptr) {
            add_bucket(height, pages_);
            continue;
        }
        PackingStrip* strip = nullptr;
        PackingLeaf* prev_leaf = nullptr;
        bool insert_at_head = false;
        while (bucket != nullptr) {
            strip = bucket->strip;
            prev_leaf = find_gap(width, strip->children, insert_at_head);
            if (insert_at_head || prev_leaf != nullptr) {
                break;
            }
            bucket = bucket->next;
        }
        if (bucket == nullptr) {
            add_bucket(height, pages_);
            continue;
        }

        auto* leaf = new PackingLeaf();
        if (insert_at_head) {
            leaf->range_start = 0;
            leaf->range_end = static_cast<u32>(width);
            leaf->pixels = strip->pixels;
            leaf->next = strip->children;
            if (strip->children != nullptr) {
                strip->children->prev = leaf;
            }
            strip->children = leaf;
        } else {
            leaf->range_start = prev_leaf->range_end;
            leaf->range_end = prev_leaf->range_end + static_cast<u32>(width);
            leaf->pixels = strip->pixels + leaf->range_start;
            link_node(prev_leaf, leaf, prev_leaf->next);
        }

        // Locate owning page so atlas_page/u/v stay 64-bit pointer safe.
        PackingPage* owner = pages_;
        while (owner != nullptr) {
            const u8* base = owner->pixels.data();
            if (leaf->pixels >= base && leaf->pixels < base + kSpriteAtlasPageBytes) {
                const auto offset = static_cast<std::size_t>(leaf->pixels - base);
                entry.atlas_page = owner->pixels.data();
                entry.atlas_u = static_cast<u8>(offset & 0xFFu);
                entry.atlas_v = static_cast<u8>((offset >> 8) & 0xFFu);
                entry.stride = static_cast<i32>(kSpriteAtlasPageSize);
                break;
            }
            owner = owner->next;
        }

        if (src.pixels != nullptr) {
            for (i32 r = 0; r < height; ++r) {
                std::memcpy(leaf->pixels + static_cast<std::size_t>(r) * kSpriteAtlasPageSize,
                            src.pixels + static_cast<std::ptrdiff_t>(r) * static_cast<std::ptrdiff_t>(src.stride),
                            static_cast<std::size_t>(width));
            }
        } else {
            for (i32 r = 0; r < height; ++r) {
                std::memset(leaf->pixels + static_cast<std::size_t>(r) * kSpriteAtlasPageSize,
                            0, static_cast<std::size_t>(width));
            }
        }
        return;
    }
}

void SpriteAtlas::release_packing(SpriteImageEntry& entry) {
    if (entry.atlas_page == nullptr || entry.height <= 0 || entry.height > 256 ||
        entry.width <= 0 || entry.width > 256) {
        entry.atlas_page = nullptr;
        entry.standalone_pixels.clear();
        return;
    }

    u8* const leaf_ptr = entry.atlas_page + (static_cast<std::size_t>(entry.atlas_v) << 8) + entry.atlas_u;
    u8* const strip_ptr = entry.atlas_page + (static_cast<std::size_t>(entry.atlas_v) << 8);

    PackingPage* page = pages_;
    while (page != nullptr && page->pixels.data() != entry.atlas_page) {
        page = page->next;
    }
    if (page == nullptr) {
        entry.atlas_page = nullptr;
        return;
    }

    PackingStrip* strip = page->children;
    while (strip != nullptr && strip->pixels != strip_ptr) {
        strip = strip->next;
    }
    if (strip == nullptr) {
        entry.atlas_page = nullptr;
        return;
    }

    PackingLeaf* leaf = strip->children;
    while (leaf != nullptr && leaf->pixels != leaf_ptr) {
        leaf = leaf->next;
    }
    if (leaf == nullptr) {
        entry.atlas_page = nullptr;
        return;
    }

    const auto bidx = static_cast<std::size_t>(entry.height);
    PackingBucket* prev_bucket = nullptr;
    PackingBucket* bucket = buckets_[bidx];
    while (bucket != nullptr && bucket->strip != strip) {
        prev_bucket = bucket;
        bucket = bucket->next;
    }
    if (bucket == nullptr) {
        entry.atlas_page = nullptr;
        return;
    }

    if (leaf->next != nullptr || leaf->prev != nullptr) {
        if (leaf->prev != nullptr) {
            leaf->prev->next = leaf->next;
        } else {
            strip->children = leaf->next;
        }
        if (leaf->next != nullptr) {
            leaf->next->prev = leaf->prev;
        }
    } else {
        if (strip->next != nullptr || strip->prev != nullptr) {
            if (strip->prev != nullptr) {
                strip->prev->next = strip->next;
            } else {
                page->children = strip->next;
            }
            if (strip->next != nullptr) {
                strip->next->prev = strip->prev;
            }
        } else {
            if (page->prev != nullptr) {
                page->prev->next = page->next;
            } else {
                pages_ = page->next;
            }
            if (page->next != nullptr) {
                page->next->prev = page->prev;
            }
            delete page;
        }
        if (prev_bucket != nullptr) {
            prev_bucket->next = bucket->next;
        } else {
            buckets_[bidx] = bucket->next;
        }
        delete bucket;
        delete strip;
    }

    delete leaf;
    entry.atlas_page = nullptr;
}

i32 SpriteAtlas::image_op(const SpriteDesc* desc, i32 image_id) {
    ensure_initialized();

    if (desc != nullptr && image_id == 0) {
        while (static_cast<std::size_t>(next_image_id_) >= images_.size()) {
            grow_image_table();
        }
        image_id = next_image_id_;
        i32 next = image_id + 1;
        while (static_cast<std::size_t>(next) < images_.size() && images_[static_cast<std::size_t>(next)] != nullptr) {
            ++next;
        }
        next_image_id_ = next;
    } else if (image_id <= 0 || static_cast<std::size_t>(image_id) >= images_.size()) {
        return 0;
    }

    auto& slot = images_[static_cast<std::size_t>(image_id)];
    if (slot != nullptr) {
        release_packing(*slot);
    }

    if (desc == nullptr) {
        if (next_image_id_ > image_id) {
            next_image_id_ = image_id;
        }
        slot.reset();
        return 0;
    }

    if (slot == nullptr) {
        slot = std::make_unique<SpriteImageEntry>();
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

    SpriteHandleId selected = handle;
    if (selected == 0) {
        if (desc == nullptr || free_cursor_ == 0) {
            return 0;
        }
        --free_cursor_;
        selected = free_list_[free_cursor_];
        handles_[selected - 1].image_id = 0;
    } else {
        if (selected > kSpriteHandleCount) {
            return 0;
        }
        const i32 img_id = handles_[selected - 1].image_id;
        if (img_id == 0) {
            return 0;
        }
        if (desc == nullptr) {
            image_op(nullptr, img_id);
            handles_[selected - 1].image_id = 0;
            handles_[selected - 1].origin_x = 0;
            handles_[selected - 1].origin_y = 0;
            if (free_cursor_ < kSpriteHandleCount) {
                free_list_[free_cursor_++] = selected;
            }
            return 0;
        }
    }

    SpriteDesc sanitized = *desc;
    sanitized.name = nullptr; // matches Gfx_SpriteHandleOpNative clearing words[0]
    const i32 new_id = image_op(&sanitized, handles_[selected - 1].image_id);
    handles_[selected - 1].image_id = new_id;
    handles_[selected - 1].origin_x = desc->origin_x;
    handles_[selected - 1].origin_y = desc->origin_y;
    return selected;
}

const SpriteHandleRecord* SpriteAtlas::get_handle(SpriteHandleId handle) const noexcept {
    if (!initialized_ || handle == 0 || handle > kSpriteHandleCount) {
        return nullptr;
    }
    return &handles_[handle - 1];
}

const SpriteImageEntry* SpriteAtlas::get_image(i32 image_id) const noexcept {
    if (!initialized_ || image_id <= 0 || static_cast<std::size_t>(image_id) >= images_.size()) {
        return &default_image_;
    }
    const auto& ptr = images_[static_cast<std::size_t>(image_id)];
    return (ptr != nullptr) ? ptr.get() : &default_image_;
}

std::size_t SpriteAtlas::page_count() const noexcept {
    std::size_t n = 0;
    for (const PackingPage* p = pages_; p != nullptr; p = p->next) {
        ++n;
    }
    return n;
}

std::size_t SpriteAtlas::non_empty_bucket_count() const noexcept {
    std::size_t n = 0;
    for (const PackingBucket* b : buckets_) {
        if (b != nullptr) {
            ++n;
        }
    }
    return n;
}

u32 hash_resource_name(std::string_view name) noexcept {
    u32 hash = 0;
    std::size_t i = 0;
    while (i < name.size()) {
        i8 sym = static_cast<i8>(name[i]);
        if (sym == 0) return hash;
        hash = ((hash << 8) + hash) + static_cast<u32>(static_cast<i32>(sym));
        ++i;
        if (i >= name.size()) return hash;

        sym = static_cast<i8>(name[i]);
        if (sym == 0) return hash;
        hash = ((hash << 8) + hash) + static_cast<u32>(static_cast<i32>(sym));
        ++i;
        if (i >= name.size()) return hash;

        sym = static_cast<i8>(name[i]);
        if (sym == 0) return hash;
        hash = ((hash << 5) + hash) + static_cast<u32>(static_cast<i32>(sym)) + 1u;
        ++i;
    }
    return hash;
}

void NamePairTable::init() {
    capacity_ = 16u;
    count_ = 0u;
    mask_ = 15u;
    storage_.assign(capacity_, Pair{});
}

void NamePairTable::reinsert_raw(u32 key, i32 id) {
    u32 index = key & mask_;
    while (storage_[index].id != 0u) {
        index = (index + 1u) & mask_;
    }
    storage_[index].key = key;
    storage_[index].id = static_cast<u32>(id);
}

void NamePairTable::grow() {
    std::vector<Pair> old = std::move(storage_);
    const u32 new_cap = capacity_ * 2u;
    storage_.assign(new_cap, Pair{});
    capacity_ = new_cap;
    mask_ = new_cap - 1u;
    for (const Pair& p : old) {
        if (p.id != 0u) {
            reinsert_raw(p.key, static_cast<i32>(p.id));
        }
    }
}

void NamePairTable::shrink() {
    std::vector<Pair> old = std::move(storage_);
    const u32 new_cap = capacity_ / 2u;
    storage_.assign(new_cap, Pair{});
    capacity_ = new_cap;
    mask_ = new_cap - 1u;
    for (const Pair& p : old) {
        if (p.id != 0u) {
            reinsert_raw(p.key, static_cast<i32>(p.id));
        }
    }
}

void NamePairTable::insert(u32 key, i32 id) {
    if (capacity_ == 0u) {
        init();
    }
    u32 index = key & mask_;
    while (storage_[index].id != 0u) {
        index = (index + 1u) & mask_;
    }
    storage_[index].key = key;
    storage_[index].id = static_cast<u32>(id);
    ++count_;
    if (count_ * 2u > capacity_) {
        grow();
    }
}

void NamePairTable::remove(u32 key, i32 id) {
    if (capacity_ == 0u) {
        return;
    }
    u32 index = key & mask_;
    u32 gap = 0xFFFFFFFFu;
    u32 probes = 0u;
    while (probes < capacity_ && storage_[index].id != 0u) {
        if (storage_[index].id == static_cast<u32>(id)) {
            storage_[index].id = 0u;
            storage_[index].key = 0u;
            --count_;
            gap = index;
            break;
        }
        index = (index + 1u) & mask_;
        ++probes;
    }

    if (gap != 0xFFFFFFFFu) {
        // Linear-probe backward-shift deletion keeping all remaining entries reachable.
        u32 slot = (gap + 1u) & mask_;
        while (storage_[slot].id != 0u) {
            const u32 home = storage_[slot].key & mask_;
            const bool between = (gap <= slot)
                ? (home > gap && home <= slot)
                : (home > gap || home <= slot);
            if (!between) {
                storage_[gap] = storage_[slot];
                storage_[slot] = Pair{};
                gap = slot;
            }
            slot = (slot + 1u) & mask_;
        }
    }

    if (capacity_ > 16u && count_ * 8u < capacity_) {
        shrink();
    }
}

i32 NamePairTable::find(u32 key, u32* out_index) const noexcept {
    if (capacity_ == 0u) {
        return 0;
    }
    u32 index = key & mask_;
    for (u32 probes = 0u; probes < capacity_; ++probes) {
        const Pair& p = storage_[index];
        if (p.id == 0u) {
            return 0;
        }
        if (p.key == key) {
            if (out_index != nullptr) {
                *out_index = index;
            }
            return static_cast<i32>(p.id);
        }
        index = (index + 1u) & mask_;
    }
    return 0;
}

void convert_rgb24_to_565(const u8* src, i32 width, i32 height, i32 src_pitch,
                          u8* dst, i32 dst_pitch) noexcept {
    if (height <= 0 || src == nullptr || dst == nullptr) {
        return;
    }
    const u8* src_row = src;
    u8* dst_row = dst;
    for (i32 row = 0; row < height; ++row) {
        const u8* rgb = src_row;
        for (i32 x = 0; x < width; ++x) {
            const u32 red = rgb[0];
            const u32 green = rgb[1];
            const u32 blue = rgb[2];
            const u16 packed = static_cast<u16>(
                ((red & 0xF8u) << 8) | ((green & 0xFCu) << 3) | (blue >> 3));
            std::memcpy(dst_row + static_cast<std::size_t>(x) * 2u, &packed, sizeof(u16));
            rgb += 3;
        }
        src_row += src_pitch;
        dst_row += dst_pitch;
    }
}

void build_resource_color_cube(const u8* palette_rgb768, u8* out_cube_32k) noexcept {
    std::array<i32, 599> squares{};
    constexpr i32 kCenter = 299;
    for (i32 i = 0; i < 300; ++i) {
        const i32 sq = i * i;
        squares[static_cast<std::size_t>(kCenter + i)] = sq;
        squares[static_cast<std::size_t>(kCenter - i)] = sq;
    }

    auto sq_dist = [&](i32 value, u8 sample) -> i32 {
        i32 idx = kCenter + (value - static_cast<i32>(sample));
        if (idx < 0) idx = 0;
        if (idx > 598) idx = 598;
        return squares[static_cast<std::size_t>(idx)];
    };

    u8* out = out_cube_32k;
    for (i32 red = 0; red < 256; red += 8) {
        for (i32 green = 0; green < 256; green += 8) {
            for (i32 blue = 0; blue < 256; blue += 8) {
                i32 best_index = 0;
                i32 best_distance = kInitialColorDist;
                for (i32 idx = 0; idx < 256; ++idx) {
                    const u8* rgb = palette_rgb768 + static_cast<std::size_t>(idx) * 3u;
                    i32 dist = sq_dist(red, rgb[0]);
                    if (dist >= best_distance) continue;
                    dist += sq_dist(green, rgb[1]);
                    if (dist >= best_distance) continue;
                    dist += sq_dist(blue, rgb[2]);
                    if (dist < best_distance) {
                        best_distance = dist;
                        best_index = idx;
                    }
                }
                *out++ = static_cast<u8>(best_index);
            }
        }
    }
}

} // namespace rd::gfx
