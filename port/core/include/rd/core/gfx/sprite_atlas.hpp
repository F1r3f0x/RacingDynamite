#ifndef RD_CORE_GFX_SPRITE_ATLAS_HPP
#define RD_CORE_GFX_SPRITE_ATLAS_HPP

#include <array>
#include <memory>
#include <rd/core/types.hpp>
#include <rd/core/gfx/resource_c.h>
#include <string>
#include <string_view>
#include <vector>

namespace rd::gfx {

// 1-based handle ID (0 = invalid/null; 1..2000 = pool slot) so menu/race i32 slots stay 64-bit safe.
using SpriteHandleId = u32;
inline constexpr std::size_t kSpriteHandleCount = 2000;
inline constexpr std::size_t kSpritePackingBucketCount = 257;
inline constexpr std::size_t kSpriteAtlasPageSize = 256;
inline constexpr std::size_t kSpriteAtlasPageBytes = kSpriteAtlasPageSize * kSpriteAtlasPageSize;

struct SpriteHandleRecord {
    i32 image_id = 0;
    i32 origin_x = 0;
    i32 origin_y = 0;
};

struct SpriteDesc {
    const char* name = nullptr;
    i32 width = 0;
    i32 height = 0;
    u32 flags = 0;
    const u8* pixels = nullptr;
    i32 stride = 0;
    i32 origin_x = 0;
    i32 origin_y = 0;
};

struct SpriteImageEntry {
    std::string name;
    i32 width = 0;
    i32 height = 0;
    u32 flags = 0;
    i32 stride = 0;
    u8* atlas_page = nullptr; // 65,536-byte 256x256 page when packed
    u8 atlas_u = 0;
    u8 atlas_v = 0;
    std::vector<u8> standalone_pixels; // used when outside [1..256]x[1..256]
};

// 256x256 strip-tree atlas packer, 1-based image table, and LIFO sprite handle pool.
class SpriteAtlas {
public:
    SpriteAtlas();
    ~SpriteAtlas();

    SpriteAtlas(const SpriteAtlas&) = delete;
    SpriteAtlas& operator=(const SpriteAtlas&) = delete;
    SpriteAtlas(SpriteAtlas&&) = delete;
    SpriteAtlas& operator=(SpriteAtlas&&) = delete;

    void init();
    void shutdown();

    i32 image_op(const SpriteDesc* desc, i32 image_id);
    SpriteHandleId handle_op(const SpriteDesc* desc, SpriteHandleId handle);

    const SpriteHandleRecord* get_handle(SpriteHandleId handle) const noexcept;
    const SpriteImageEntry* get_image(i32 image_id) const noexcept;

    std::size_t page_count() const noexcept;
    std::size_t non_empty_bucket_count() const noexcept;
    i32 next_image_id() const noexcept { return next_image_id_; }
    u32 free_handle_count() const noexcept { return free_cursor_; }

private:
    struct PackingLeaf {
        u32 range_start = 0;
        u32 range_end = 0;
        u8* pixels = nullptr;
        PackingLeaf* prev = nullptr;
        PackingLeaf* next = nullptr;
    };

    struct PackingStrip {
        u32 range_start = 0;
        u32 range_end = 0;
        u8* pixels = nullptr;
        PackingLeaf* children = nullptr;
        PackingStrip* prev = nullptr;
        PackingStrip* next = nullptr;
    };

    struct PackingPage {
        std::array<u8, kSpriteAtlasPageBytes> pixels{};
        PackingStrip* children = nullptr;
        PackingPage* prev = nullptr;
        PackingPage* next = nullptr;
    };

    struct PackingBucket {
        PackingBucket* next = nullptr;
        PackingStrip* strip = nullptr;
    };

    void ensure_initialized();
    void grow_image_table();
    PackingPage* add_page();
    PackingBucket* add_bucket(i32 height, PackingPage* first_page);
    void assign_packing(SpriteImageEntry& entry, const SpriteDesc& src);
    void release_packing(SpriteImageEntry& entry);

    bool initialized_ = false;
    std::array<SpriteHandleId, kSpriteHandleCount> free_list_{};
    std::array<SpriteHandleRecord, kSpriteHandleCount> handles_{};
    u32 free_cursor_ = 0;

    i32 next_image_id_ = 1;
    std::vector<std::unique_ptr<SpriteImageEntry>> images_;
    SpriteImageEntry default_image_{};

    PackingPage* pages_ = nullptr;
    std::array<PackingBucket*, kSpritePackingBucketCount> buckets_{};
};

// Resource name hash (IGN_WIN.EXE @ 0x00463790, Gfx_HashResourceName).
u32 hash_resource_name(std::string_view name) noexcept;

// Open-addressed hash table mirroring GfxPairStorageControl operations.
class NamePairTable {
public:
    NamePairTable() = default;
    ~NamePairTable();
    NamePairTable(const NamePairTable&) = delete;
    NamePairTable& operator=(const NamePairTable&) = delete;
    void init();
    void insert(u32 key, i32 id);
    void remove(u32 key, i32 id);
    i32 find(u32 key, u32* out_index = nullptr) const noexcept;
    i32 find_name(std::string_view name) const noexcept;

    u32 capacity() const noexcept { return control_.opaque_prefix[0]; }
    // The Windows counter includes reinsertions during table resizing.
    u32 count() const noexcept { return control_.opaque_prefix[1]; }

private:
    RdNamePairs control_{};

};

// RGB24 -> RGB565 conversion (Gfx_ConvertRgb24To565 @ 0x00463C60).
void convert_rgb24_to_565(const u8* src, i32 width, i32 height, i32 src_pitch,
                          u8* dst, i32 dst_pitch) noexcept;

// 32x32x32 RGB555 nearest-palette cube (Gfx_BuildResourceColorCube @ 0x00463B00).
void build_resource_color_cube(const u8* palette_rgb768, u8* out_cube_32k) noexcept;

} // namespace rd::gfx

#endif // RD_CORE_GFX_SPRITE_ATLAS_HPP
