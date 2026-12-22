#include <algorithm>
#include <mutex>
#include <rd/core/gfx/color.hpp>

extern "C" {
#include "../../../../decomp/include/color.h"

int32_t s_tableOfSquaresStorage[601]{};
int32_t g_paletteBands[4][256]{};
int32_t g_paletteChromaticityGreen[256]{};
int32_t g_paletteChromaticityRed[256]{};
}

namespace rd::gfx {
namespace {
constexpr i32 kInitialDistance = 0x7F000000;
constexpr i32 kPaletteEntries = 256;
constexpr i32 kEntryBytes = 3;
std::mutex palette_mutex;

// Windows shares scratch across calls. Preserve each context's unwritten
// band tails, including the extra terminator used by the bounded fallback.
void load_bands(const ColorState& state) {
    for (int i = 0; i < 4; ++i)
        std::copy_n(state.palette_bands_flat.data() + i * 256, 256, g_paletteBands[i]);
}

void save_bands(ColorState& state) {
    for (int i = 0; i < 4; ++i)
        std::copy_n(g_paletteBands[i], 256, state.palette_bands_flat.data() + i * 256);
    state.palette_bands_flat.back() = -1;
    std::copy_n(g_paletteChromaticityGreen, 256, state.chromaticity_green.begin());
    std::copy_n(g_paletteChromaticityRed, 256, state.chromaticity_red.begin());
}

bool byte_rgb(const i32* rgb) {
    return u32(rgb[0]) < 256 && u32(rgb[1]) < 256 && u32(rgb[2]) < 256;
}
} // namespace

void init_table_of_squares(ColorState& state) noexcept {
    if (state.squares_initialized) return;
    static std::once_flag init;
    std::call_once(init, Color_InitTableOfSquares);
    std::copy_n(s_tableOfSquaresStorage, 601, state.table_of_squares_storage.begin());
    state.squares_initialized = true;
}

i32 average_rgb(const u8* rgb) noexcept { return Color_AverageRGB(rgb); }

void average_rgb_pair(const u8* rgb1, const u8* rgb2, i32* out_rgb3) noexcept {
    Color_AverageRGBPair(rgb1, rgb2, out_rgb3);
}

void interpolate_rgb(const u8* rgb1, const u8* rgb2, i32* out_rgb3, i32 alpha) noexcept {
    Color_InterpolateRGB(rgb1, rgb2, out_rgb3, alpha);
}

i32 find_nearest_color(const ColorState& state, const i32* target_rgb3,
                       const u8* palette_rgb768) noexcept {
    if (state.squares_initialized && byte_rgb(target_rgb3))
        return Color_FindNearestColor(target_rgb3, palette_rgb768, 0);
    // Preserve bounded lookup for out-of-range channels.
    i32 best_dist = kInitialDistance;
    i32 best_index = kInitialDistance;
    const i32 red = target_rgb3[0];
    const i32 green = target_rgb3[1];
    const i32 blue = target_rgb3[2];

    for (i32 i = 0, offset = 0; i < kPaletteEntries; ++i, offset += kEntryBytes) {
        const i32 dr = red - static_cast<i32>(palette_rgb768[offset + 0]);
        i32 dist = state.square(dr);
        if (best_dist > dist) {
            const i32 dg = green - static_cast<i32>(palette_rgb768[offset + 1]);
            dist += state.square(dg);
            if (best_dist > dist) {
                const i32 db = blue - static_cast<i32>(palette_rgb768[offset + 2]);
                dist += state.square(db);
                if (best_dist > dist) {
                    best_dist = dist;
                    best_index = i;
                }
            }
        }
    }
    return best_index;
}

void generate_transparency_table(u8* table_64k) noexcept {
    Color_GenerateTransparencyTable(table_64k);
}

void classify_palette_bands(ColorState& state, const u8* palette_rgb768) noexcept {
    std::lock_guard lock(palette_mutex);
    load_bands(state);
    Color_ClassifyPaletteBands(palette_rgb768);
    save_bands(state);
}

void build_blend_table(ColorState& state, const u8* palette_rgb768,
                       u8* table_64k, i32 alpha) noexcept {
    init_table_of_squares(state);
    if (alpha >= 0 && alpha <= 256) {
        std::lock_guard lock(palette_mutex);
        load_bands(state);
        Color_BuildBlendTable(palette_rgb768, table_64k, alpha);
        save_bands(state);
        return;
    }
    classify_palette_bands(state, palette_rgb768);

    i32 rgb[3];
    const u8* slow = palette_rgb768;
    for (u32 row = 0; row < 256u; ++row, slow += kEntryBytes) {
        const u8* fast = palette_rgb768;
        u8* dst = table_64k + row;
        for (u32 col = 0; col < 256u; ++col, fast += kEntryBytes, dst += 256u) {
            interpolate_rgb(fast, slow, rgb, alpha);
            *dst = static_cast<u8>(find_nearest_color(state, rgb, palette_rgb768));
        }
    }
}

i32 find_nearest_color_banded(const ColorState& state, const i32* target_rgb3,
                              const u8* palette_rgb768) noexcept {
    const i32 red = target_rgb3[0];
    const i32 green = target_rgb3[1];
    const i32 blue = target_rgb3[2];
    const i32 sum = static_cast<i32>(static_cast<u32>(red) + static_cast<u32>(green) + static_cast<u32>(blue));
    i32 band = ((sum >> 1) + (sum >> 2)) >> 6;
    if (band > 3) band = 3;
    if (band < 0) band = 0;

    i32 best = kInitialDistance;
    i32 nearest = 0;
    const auto base = static_cast<std::size_t>(band) * ColorState::kBandStride;
    const i32* entry = state.palette_bands_flat.data() + base;
    // The C search reads one band and the red chromaticity array. Restore
    // both under the same lock as the table builders. Never let a full or
    // uninitialized row walk into an unrelated allocation.
    if (state.squares_initialized && byte_rgb(target_rgb3)) {
        const auto* stop = std::find_if(entry, entry + ColorState::kBandStride,
                                        [](i32 index) { return index < 0 || index >= kPaletteEntries; });
        if (stop != entry + ColorState::kBandStride && *stop < 0) {
            std::lock_guard lock(palette_mutex);
            std::copy(entry, stop + 1, g_paletteBands[band]);
            std::copy(state.chromaticity_red.begin(), state.chromaticity_red.end(), g_paletteChromaticityRed);
            return Color_FindNearestColorBanded(target_rgb3, palette_rgb768, 0);
        }
    }
    const i32 chroma = (sum != 0) ? static_cast<i32>(255u * static_cast<u32>(red)) / sum : 85;
    const i32 lower = (chroma < 20) ? 0 : (chroma - 20);
    const i32 upper = static_cast<i32>(static_cast<u32>(chroma) + 20u);
    const auto* end = state.palette_bands_flat.data() + state.palette_bands_flat.size();
    for (; entry < end && *entry >= 0; ++entry) {
        const i32 index = *entry;
        if (index >= kPaletteEntries) {
            continue;
        }
        const i32 candidate_chroma = state.chromaticity_red[static_cast<std::size_t>(index)];
        if (candidate_chroma <= lower || candidate_chroma >= upper) {
            continue;
        }
        const u8* rgb = palette_rgb768 + static_cast<std::size_t>(index) * kEntryBytes;
        const i32 dr = static_cast<i32>(static_cast<u32>(red) - rgb[0]);
        i32 distance = state.square(dr);
        if (distance >= best) continue;

        const i32 dg = static_cast<i32>(static_cast<u32>(green) - rgb[1]);
        distance = static_cast<i32>(static_cast<u32>(distance) + static_cast<u32>(state.square(dg)));
        if (distance >= best) continue;

        const i32 db = static_cast<i32>(static_cast<u32>(blue) - rgb[2]);
        distance = static_cast<i32>(static_cast<u32>(distance) + static_cast<u32>(state.square(db)));
        if (distance < best) {
            nearest = index;
            best = distance;
        }
    }

    if (best > 2048) {
        return find_nearest_color(state, target_rgb3, palette_rgb768);
    }
    return nearest;
}

void build_shading_table_exact(ColorState& state, const u8* palette1, i32 count1,
                               const u8* palette2, i32 count2,
                               u8* table, const u8* target_palette) noexcept {
    init_table_of_squares(state);
    Color_BuildShadingTableExact(palette1, count1, palette2, count2, table, target_palette, 0);
}

void build_shading_table_banded(ColorState& state, const u8* palette1, i32 count1,
                                const u8* palette2, i32 count2,
                                u8* table, const u8* target_palette) noexcept {
    init_table_of_squares(state);
    {
        std::lock_guard lock(palette_mutex);
        load_bands(state);
        Color_ClassifyPaletteBands(target_palette);
        save_bands(state);
        // A full row has no terminator inside its C array. Only the flat
        // bounded representation can safely continue into the next band.
        if (std::ranges::all_of(g_paletteBands, [](const auto& row) {
                return std::ranges::find(row, -1) != std::end(row);
            })) {
            Color_BuildShadingTableBanded(palette1, count1, palette2, count2, table, target_palette, 0);
            return;
        }
    }
    const i32 rows = static_cast<i16>(count2);
    if (rows <= 0) {
        return;
    }

    i32 rgb[3];
    const u8* second = palette2;
    for (i32 row = 0; row < rows; ++row, second += kEntryBytes) {
        if (count1 > 0) {
            u8* dst = table + row;
            const u8* first = palette1;
            for (i32 remaining = count1; remaining > 0; --remaining) {
                average_rgb_pair(first, second, rgb);
                *dst = static_cast<u8>(find_nearest_color_banded(state, rgb, target_palette));
                dst += rows;
                first += kEntryBytes;
            }
        }
    }
}

i32 compute_scanline_steps(i32 start_stride, i32 divisor) noexcept {
    return divisor ? Color_ComputeScanlineSteps(0, start_stride, divisor) : 0;
}

void step_palette(const u8* cur_768, const u8* target_768, u8* dst_768, i32 step) noexcept {
    Color_StepPalette(cur_768, target_768, dst_768, step);
}

void blend_palette(const u8* src_768, const u8* target_768, u8* dst_768, i32 factor) noexcept {
    Color_BlendPalette(src_768, target_768, dst_768, factor);
}

} // namespace rd::gfx
