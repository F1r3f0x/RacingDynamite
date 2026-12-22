#include <rd/core/gfx/color.hpp>
#include <rd/core/gfx/lisa/lisa_textures.hpp>

#include <algorithm>
#include <charconv>
#include <limits>

namespace rd::gfx {

extern "C" u32 rd_lisa_cache_key(const u8* palette);
extern "C" int rd_lisa_mips(u8** planes, u8** strips, i32 levels, i32 tile_width, i32 tile_height,
                            i32 sheet_height, const u8* lookup, const u8* palette);

std::span<const u8> LisaTextureSheet::mip_level(u32 level) const {
    if (level >= levels_.size()) return {};
    while (level && levels_[level].empty())
        --level;
    return levels_[level];
}

std::span<const u8> LisaTextureSheet::expanded_plane(u32 slot) const {
    if (slot >= 16) return {};
    if (!slot && strips_[0].empty()) return levels_[0];
    return strips_[slot / 4];
}

void LisaTextures::load_or_create_shading_table(LisaPalette palette, hal::IFileSystem* fs) {
    constexpr u32 size = 64 * 64 * 64;
    std::copy(palette.begin(), palette.end(), palette_.begin());

    char hex[4];
    const auto end = std::to_chars(hex, hex + 4, rd_lisa_cache_key(palette.data()), 16).ptr;
    const auto path = "levels\\" + std::string(hex, end) + "conv.tab";
    if (fs && fs->read_file(path, lookup_) && lookup_.size() >= size) {
        lookup_.resize(size);
        return;
    }

    ColorState state{};
    init_table_of_squares(state);
    lookup_.resize(size);
    for (i32 i = 0; i < i32(size); ++i) {
        const i32 rgb[] = {(i >> 12) * 4, ((i >> 6) & 63) * 4, (i & 63) * 4};
        lookup_[i] = u8(find_nearest_color(state, rgb, palette.data()));
    }
    if (fs) fs->write_user_file(path, lookup_);
}

bool LisaTextures::generate_mipmaps(u32 slot, std::span<const u8> pixels, i32 levels, i32 tile_width,
                                    i32 tile_height, bool expand) {
    if (slot >= 1000 || pixels.empty() || levels < 0 || levels > 5) return false;
    const auto rows = pixels.size() / 256;
    if (levels > 1 && (lookup_.empty() || !rows || rows > std::numeric_limits<u32>::max() / 1024 ||
                       tile_width <= 0 || tile_height <= 0))
        return false;
    LisaTextureSheet sheet;
    sheet.levels_[0].assign(pixels.begin(), pixels.end());
    if (levels > 1) {
        u8* planes[5] = {sheet.levels_[0].data()};
        u8* strips[4]{};
        for (int level = 1; level < levels; ++level) {
            sheet.levels_[level].resize(rows * 256);
            planes[level] = sheet.levels_[level].data();
        }
        if (expand) {
            for (int strip = 0; strip < 4; ++strip) {
                sheet.strips_[strip].resize(rows * 1024);
                strips[strip] = sheet.strips_[strip].data();
            }
        }
        if (!rd_lisa_mips(planes, expand ? strips : nullptr, levels, tile_width, tile_height, i32(rows),
                          lookup_.data(), palette_.data()))
            return false;
    }
    if (slot >= sheets.size()) sheets.resize(slot + 1);
    sheets[slot] = std::move(sheet);
    // Lisa_GenerateMipmaps latches the scene reset flag until engine reset.
    if (levels > 1) {
        touch_iteration = 1;
        mip_batches_ = true;
        if (expand) expansion_enabled = true;
    }
    return true;
}

} // namespace rd::gfx
