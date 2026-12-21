#include <rd/core/gfx/color.hpp>

namespace rd::gfx {

namespace {
constexpr i32 kInitialDistance = 0x7F000000;
constexpr i32 kPaletteEntries = 256;
constexpr i32 kEntryBytes = 3;
} // namespace

void init_table_of_squares(ColorState& state) noexcept {
    if (state.squares_initialized) {
        return;
    }
    state.squares_initialized = true;
    for (i32 distance = 0; distance < 300; ++distance) {
        const i32 sq = distance * distance;
        state.table_of_squares_storage[static_cast<std::size_t>(ColorState::kSquareCenter + distance)] = sq;
        state.table_of_squares_storage[static_cast<std::size_t>(ColorState::kSquareCenter - distance)] = sq;
    }
}

i32 average_rgb(const u8* rgb) noexcept {
    return (static_cast<i32>(rgb[0]) + static_cast<i32>(rgb[1]) + static_cast<i32>(rgb[2])) / 3;
}

void average_rgb_pair(const u8* rgb1, const u8* rgb2, i32* out_rgb3) noexcept {
    for (i32 c = 0; c < 3; ++c) {
        const i32 second_channel = rgb2[c];
        const i32 first_channel = rgb1[c];
        out_rgb3[c] = (first_channel + second_channel) / 2;
    }
}

void interpolate_rgb(const u8* rgb1, const u8* rgb2, i32* out_rgb3, i32 alpha) noexcept {
    const u32 a = static_cast<u32>(alpha);
    const u32 inverse = 256u - a;
    for (i32 c = 0; c < 3; ++c) {
        const u32 second_channel = rgb2[c];
        const u32 first_channel = rgb1[c];
        const u32 sum = second_channel * a + first_channel * inverse;
        out_rgb3[c] = static_cast<i32>(sum) / 256;
    }
}

i32 find_nearest_color(const ColorState& state, const i32* target_rgb3,
                       const u8* palette_rgb768) noexcept {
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
    for (u32 dest = 0; dest < 256u; ++dest) {
        for (u32 src = 0; src < 256u; ++src) {
            table_64k[dest + src * 256u] = (src != 0u) ? static_cast<u8>(src) : static_cast<u8>(dest);
        }
    }
}

void classify_palette_bands(ColorState& state, const u8* palette_rgb768) noexcept {
    state.palette_bands_flat[ColorState::kBandCount * ColorState::kBandStride] = -1;

    for (std::size_t band = 0; band < ColorState::kBandCount; ++band) {
        i32* row = state.palette_bands_flat.data() + band * ColorState::kBandStride;
        i32 count = 0;

        for (i32 i = 0; i < kPaletteEntries; ++i) {
            const i32 brightness = average_rgb(palette_rgb768 + i * kEntryBytes);
            if ((band == 0 && brightness < 96) ||
                (band == 1 && brightness > 32 && brightness < 160) ||
                (band == 2 && brightness > 96 && brightness < 224) ||
                (band == 3 && brightness > 160)) {
                row[count++] = i;
            }
        }

        if (count < kPaletteEntries) {
            row[count] = -1;
        } else if (band < 3) {
            state.palette_bands_flat[(band + 1) * ColorState::kBandStride] = -1;
        } else {
            state.chromaticity_green[0] = -1;
            state.palette_bands_flat[ColorState::kBandCount * ColorState::kBandStride] = -1;
        }
    }

    for (i32 i = 0; i < kPaletteEntries; ++i) {
        const u8* rgb = palette_rgb768 + i * kEntryBytes;
        const i32 r = rgb[0];
        const i32 g = rgb[1];
        const i32 b = rgb[2];
        const i32 sum = r + g + b;
        if (sum == 0) {
            state.chromaticity_red[static_cast<std::size_t>(i)] = 85;
            state.chromaticity_green[static_cast<std::size_t>(i)] = 85;
        } else {
            state.chromaticity_red[static_cast<std::size_t>(i)] = (r * 255) / sum;
            state.chromaticity_green[static_cast<std::size_t>(i)] = (g * 255) / sum;
        }
    }
}

void build_blend_table(ColorState& state, const u8* palette_rgb768,
                       u8* table_64k, i32 alpha) noexcept {
    classify_palette_bands(state, palette_rgb768);
    init_table_of_squares(state);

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
    const i32 chroma = (sum != 0) ? static_cast<i32>(255u * static_cast<u32>(red)) / sum : 85;
    const i32 lower = (chroma < 20) ? 0 : (chroma - 20);
    const i32 upper = static_cast<i32>(static_cast<u32>(chroma) + 20u);
    i32 band = ((sum >> 1) + (sum >> 2)) >> 6;
    if (band > 3) band = 3;
    if (band < 0) band = 0;

    i32 best = kInitialDistance;
    i32 nearest = 0;
    const i32* entry = state.palette_bands_flat.data() + static_cast<std::size_t>(band) * ColorState::kBandStride;
    for (; *entry >= 0; ++entry) {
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
                *dst = static_cast<u8>(find_nearest_color(state, rgb, target_palette));
                dst += rows;
                first += kEntryBytes;
            }
        }
    }
}

void build_shading_table_banded(ColorState& state, const u8* palette1, i32 count1,
                                const u8* palette2, i32 count2,
                                u8* table, const u8* target_palette) noexcept {
    classify_palette_bands(state, target_palette);
    init_table_of_squares(state);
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

i32 compute_scanline_steps(i32 /*start_stride*/, i32 divisor) noexcept {
    // Portability rule 5: avoid SIGFPE on x86 vs silent 0 on ARM.
    if (divisor == 0) {
        return 0;
    }
    i32 offset = 0;
    i32 remaining = 240;
    i32 bank = offset / divisor;
    for (;;) {
        const i32 remainder = static_cast<i32>(
            static_cast<u32>(offset) - static_cast<u32>(bank) * static_cast<u32>(divisor));
        i32 lines = static_cast<i32>(65536u - static_cast<u32>(remainder)) / 1280;
        if (remaining < lines) {
            lines = remaining;
        }
        remaining = static_cast<i32>(static_cast<u32>(remaining) - static_cast<u32>(lines));
        if (remaining <= 0) {
            return lines;
        }
        --remaining;
        offset = static_cast<i32>(static_cast<u32>(offset) + static_cast<u32>(lines) * 1280u);
        bank = static_cast<i32>(static_cast<u32>(offset / divisor) + 1u);
        if (remaining <= 0) {
            return bank;
        }
        offset = static_cast<i32>(static_cast<u32>(offset) + 1280u);
    }
}

void step_palette(const u8* cur_768, const u8* target_768, u8* dst_768, i32 step) noexcept {
    for (i32 i = 0; i < 768; ++i) {
        const i32 cur_val = cur_768[i];
        const i32 target_val = target_768[i];
        const i32 change = target_val - cur_val;
        const i32 distance = (change < 0) ? -change : change;

        if (distance <= step) {
            dst_768[i] = static_cast<u8>(target_val);
        } else if (change < 0) {
            dst_768[i] = static_cast<u8>(static_cast<u32>(cur_val) - static_cast<u32>(step));
        } else {
            dst_768[i] = static_cast<u8>(static_cast<u32>(cur_val) + static_cast<u32>(step));
        }
    }
}

void blend_palette(const u8* src_768, const u8* target_768, u8* dst_768, i32 factor) noexcept {
    if (factor >= 256) {
        for (i32 i = 0; i < 768; ++i) {
            dst_768[i] = target_768[i];
        }
        return;
    }
    for (i32 i = 0; i < 768; ++i) {
        const i32 from = src_768[i];
        const i32 delta = static_cast<i32>(target_768[i]) - from;
        const i32 product = static_cast<i32>(static_cast<u32>(delta) * static_cast<u32>(factor));
        dst_768[i] = static_cast<u8>(from + product / 256);
    }
}

} // namespace rd::gfx
