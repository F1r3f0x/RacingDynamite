#include <rd/core/gfx/color.hpp>
#include <rd/core/gfx/lisa/lisa_textures.hpp>

#include <algorithm>
#include <bit>
#include <charconv>
#include <limits>

namespace rd::gfx {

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
    for (u32 i = 0; i < colors_.size(); ++i)
        std::copy_n(palette.data() + 3 * i, 3, colors_[i].begin());

    u32 checksum = 0;
    for (u8 byte : palette)
        checksum = std::rotl(checksum + byte, 1);
    char hex[4];
    const auto end = std::to_chars(hex, hex + 4, checksum & 0xffff, 16).ptr;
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

u8 LisaTextures::quantize(Color sum, Color& error) const {
    u32 index = 0;
    for (int c = 0; c < 3; ++c) {
        sum[c] = std::clamp(sum[c] + error[c] + 8, 0, 1023);
        index = (index << 6) | (sum[c] >> 4);
    }
    const auto chosen = lookup_[index];
    for (int c = 0; c < 3; ++c)
        error[c] = (sum[c] - 4 * colors_[chosen][c]) / 2;
    return chosen;
}

void LisaTextures::filter_tile(const u8* src, u8* dst, i32 w, i32 h, i32 distance) const {
    const i32 step = std::max(1, distance);
    for (i32 y = 0; y < h; ++y) {
        Color error{};
        const auto top = std::size_t(std::max(0, y - distance)) * 256;
        const auto bottom = std::size_t(std::min(h - 1, y + step)) * 256;
        for (i32 x = 0; x < w; ++x) {
            const auto left = std::max(0, x - distance);
            const auto right = std::min(w - 1, x + step);
            // Lisa_FilterTextureBlock samples the first row here only if
            // the bottom edge was crossed and the right edge was not.
            const auto last = distance && y + step >= h && x + step < w ? 0 : bottom;
            Color sum{};
            for (auto sample : {src[top + left], src[top + right], src[bottom + left], src[last + right]})
                for (int c = 0; c < 3; ++c)
                    sum[c] += colors_[sample][c];
            dst[std::size_t(y) * 256 + x] = quantize(sum, error);
        }
    }
}

void LisaTextures::generate_texture_span_table(LisaTextureSheet& sheet, i32 height) const {
    struct Pattern {
        u32 key = 0;
        std::array<u8, 16> pixels{};
    };
    // The initial zero key is a hit for four transparent texels.
    std::vector<Pattern> cache(65536);
    const auto& source = sheet.levels_[0];
    for (int strip = 0; strip < 4; ++strip) {
        auto& plane = sheet.strips_[strip];
        plane.resize(std::size_t(height) * 1024);
        for (i32 y = 0; y < height; ++y) {
            const auto* top = source.data() + std::size_t(y) * 256 + strip * 64;
            const auto* bottom = y + 1 < height ? top + 256 : top;
            for (int x = 0; x < 64; ++x) {
                const int right = std::min(63, x + 1);
                const u32 key =
                    top[x] | (u32(top[right]) << 8) | (u32(bottom[x]) << 16) | (u32(bottom[right]) << 24);
                auto& pattern = cache[((key >> 17) + bottom[x] + top[right] + key) & 0xffff];
                if (pattern.key != key) {
                    pattern.key = key;
                    Color error{};
                    for (int v = 0; v < 4; ++v) {
                        auto interpolate = [&](int col, int c) {
                            return ((4 - v) * colors_[top[col]][c] + v * colors_[bottom[col]][c]) / 4;
                        };
                        for (int u = 0; u < 4; ++u) {
                            Color sum{};
                            for (int c = 0; c < 3; ++c)
                                sum[c] = (4 - u) * interpolate(x, c) + u * interpolate(right, c);
                            pattern.pixels[v * 4 + u] = quantize(sum, error);
                        }
                    }
                }
                for (int v = 0; v < 4; ++v)
                    std::copy_n(pattern.pixels.data() + v * 4, 4,
                                plane.data() + std::size_t(y) * 1024 + v * 256 + x * 4);
            }
        }
    }
}

bool LisaTextures::generate_mipmaps(u32 slot, std::span<const u8> pixels, i32 levels, i32 tile_width,
                                    i32 tile_height, bool expand) {
    if (slot >= 1000 || pixels.empty() || levels < 0 || levels > 5) return false;
    const auto rows = pixels.size() / 256;
    if (levels > 1 && (lookup_.empty() || !rows || rows > std::numeric_limits<i32>::max() - 4 ||
                       tile_width <= 0 || tile_height <= 0))
        return false;
    LisaTextureSheet sheet;
    sheet.levels_[0].assign(pixels.begin(), pixels.end());
    for (int level = 1; level < levels; ++level) {
        const auto& prev = sheet.levels_[level - 1];
        auto& out = sheet.levels_[level];
        out.resize(rows * 256);
        for (std::size_t y = 0; y + tile_height <= rows; y += tile_height) {
            for (int x = 0; x <= 256 - tile_width; x += tile_width) {
                const auto start = y * 256 + x;
                filter_tile(prev.data() + start, out.data() + start, tile_width, tile_height, level - 1);
            }
        }
    }
    if (expand && levels > 1) generate_texture_span_table(sheet, i32(rows));
    if (slot >= sheets.size()) sheets.resize(slot + 1);
    sheets[slot] = std::move(sheet);
    // Lisa_GenerateMipmaps latches the scene reset flag until engine reset.
    if (levels > 1) {
        mip_batches_ = true;
        if (expand) expansion_enabled = true;
    }
    return true;
}

} // namespace rd::gfx
