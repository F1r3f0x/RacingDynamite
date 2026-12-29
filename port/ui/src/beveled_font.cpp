#include "beveled_font.hpp"

#include FT_OUTLINE_H
#include FT_STROKER_H

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace rd::ui {
namespace {

// These are the retail character slots. Ordinary lowercase text takes the UI sans path.
FT_ULong retail_character(u8 code) {
    constexpr char32_t accents[] = U"ÅÄÖ~ÓÑÉÜ¿¡";
    if (code >= 'a' && code <= 'j') return accents[code - 'a'];
    if (code == '{') return '(';
    if (code == '}') return ')';
    return code;
}

struct Style {
    f32 top, cap_height, margin, depth;
    std::array<u8, 3> face, shine, shade;
};

Style style_for(UiFontId id) {
    Style s{1, 12, 1.5f, 1, {255, 241, 0}, {255, 255, 145}, {234, 160, 0}};
    if (id == UiFontId::lft_red_dark || id == UiFontId::lft_blue_dark) {
        s.face = {220, 183, 0};
        s.shine = {255, 226, 58};
        s.shade = {169, 108, 0};
    } else if (id == UiFontId::lft_red_grey || id == UiFontId::lft_blue_grey) {
        s.face = {138, 138, 142};
        s.shine = {206, 207, 215};
        s.shade = {58, 57, 65};
    } else if (id == UiFontId::lft_mini) {
        s.top = 2;
        s.cap_height = 5;
        s.margin = 0.83f;
        s.depth = 0.53f;
    } else if (id == UiFontId::lft_small) {
        s.cap_height = 9;
        s.margin = 1.22f;
        s.depth = 0.78f;
    } else if (id == UiFontId::lft_result) {
        s.cap_height = 7;
        s.margin = 1;
        s.depth = 0.65f;
    }
    return s;
}

// Fit the vector outline to the retail cell. Use the cap line for punctuation so that
// periods, colons and hyphens keep their height. Reserve room for accents and tails.
bool raster_masks(FT_Face face, FT_ULong ch, const Style& s, i32 scale, i32 w, i32 h,
                  i32 reference_width, u8* mask, u8* border) {
    constexpr auto flags = FT_LOAD_NO_BITMAP | FT_LOAD_NO_HINTING;
    if (!FT_Get_Char_Index(face, ch) || FT_Load_Char(face, 'H', flags)) return false;
    const f32 cap = static_cast<f32>(face->glyph->metrics.height);
    const f32 h_width = static_cast<f32>(face->glyph->metrics.width);
    if (cap <= 0 || FT_Load_Char(face, ch, flags) ||
        face->glyph->format != FT_GLYPH_FORMAT_OUTLINE) return false;
    auto& outline = face->glyph->outline;
    FT_BBox box{};
    FT_Outline_Get_CBox(&outline, &box);
    if (box.xMax <= box.xMin || box.yMax <= box.yMin) return false;
    const f32 max_w = w - 2 * s.margin * scale;
    const f32 max_h = s.cap_height * scale;
    if (max_w <= 0 || max_h <= 0) return false;
    const f32 sy = max_h / std::max(cap, static_cast<f32>(box.yMax - box.yMin));
    const f32 source_w = static_cast<f32>(box.xMax - box.xMin);
    f32 sx = std::min(max_w / source_w, sy * 1.23f);
    // Limit capitals to the scale of H. Leave extra cell width at the sides
    // so wide bitmap slots keep a consistent stroke weight.
    const bool capital = (ch >= 'A' && ch <= 'Z') || (ch >= U'À' && ch <= U'Ö') ||
                         (ch >= U'Ø' && ch <= U'Þ');
    const f32 h_ink = reference_width - 2 * s.margin * scale;
    if (capital && h_width > 0 && h_ink > 0) sx = std::min(sx, h_ink / h_width);
    const f32 left = (w - source_w * sx) * 0.5f - 0.22f * s.depth * scale;
    const f32 baseline = (s.top + s.cap_height) * scale;
    const f32 top = std::clamp(baseline - box.yMax * sy, s.top * scale,
                               std::max(s.top * scale, baseline - (box.yMax - box.yMin) * sy));
    for (int i = 0; i < outline.n_points; ++i) {
        auto& p = outline.points[i];
        p.x = std::lround(64 * (left + (p.x - box.xMin) * sx));
        p.y = std::lround(64 * (h - top - (box.yMax - p.y) * sy));
    }
    FT_Bitmap bitmap{};
    bitmap.width = static_cast<unsigned>(w);
    bitmap.rows = static_cast<unsigned>(h);
    bitmap.pitch = w;
    bitmap.buffer = mask;
    bitmap.pixel_mode = FT_PIXEL_MODE_GRAY;
    bitmap.num_grays = 256;
    const auto library = face->glyph->library;
    if (FT_Outline_Get_Bitmap(library, &outline, &bitmap)) return false;

    // Stroke the vector outline before rasterizing the black rim and its shadow.
    FT_Stroker stroker = nullptr;
    if (FT_Stroker_New(library, &stroker)) return false;
    FT_Stroker_Set(stroker, std::lround(64 * 0.78f * s.depth * scale),
                   FT_STROKER_LINECAP_ROUND, FT_STROKER_LINEJOIN_ROUND, 0);
    FT_Glyph glyph = nullptr;
    bitmap.buffer = border;
    const bool ok = !FT_Get_Glyph(face->glyph, &glyph) &&
                    !FT_Glyph_StrokeBorder(&glyph, stroker, false, true) &&
                    !FT_Outline_Get_Bitmap(library, &reinterpret_cast<FT_OutlineGlyph>(glyph)->outline,
                                           &bitmap);
    if (glyph) FT_Done_Glyph(glyph);
    FT_Stroker_Done(stroker);
    return ok;
}

} // namespace

bool raster_beveled_glyph(FT_Face face, UiFontId font, u8 code, bool retail, i32 scale,
                          i32 w, i32 h, i32 reference_width, u8* dst, i32 stride) {
    const Style s = style_for(font);
    std::vector<u8> mask(static_cast<std::size_t>(w) * h), border(mask.size());
    const FT_ULong ch = retail ? retail_character(code) : code;
    if (!raster_masks(face, ch, s, scale, w, h, reference_width, mask.data(), border.data())) {
        return false;
    }
    const f32 unit = s.depth * scale;
    const int shadow = std::max(1, static_cast<int>(std::lround(0.65f * unit)));
    const int bevel_y = std::max(1, static_cast<int>(std::lround(0.32f * unit)));
    const int bevel_x = std::max(1, bevel_y / 2);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const int i = y * w + x;
            auto* pixel = dst + y * stride + x * 4;
            const u8 drop = x < shadow || y < shadow ? 0 :
                static_cast<u8>(border[i - shadow * (w + 1)] * 0.85f);
            pixel[3] = std::max({border[i], mask[i], drop});
            if (!mask[i]) continue;

            // Two offset copies of the antialiased face isolate the bevel. The
            // entire interior uses one solid color, including on curved strokes.
            const int above = x >= bevel_x && y >= bevel_y ? mask[i - bevel_y * w - bevel_x] : 0;
            const int below = x + bevel_x < w && y + bevel_y < h ? mask[i + bevel_y * w + bevel_x] : 0;
            const int light = std::max(0, below - above);
            const int dark = std::max(0, above - below);
            for (int c = 0; c < 3; ++c) {
                const int color = s.face[c] * (255 - light - dark) +
                                  s.shine[c] * light + s.shade[c] * dark;
                constexpr int divisor = 255 * 255; // bevel weight and face coverage
                pixel[c] = static_cast<u8>((color * mask[i] + divisor / 2) / divisor);
            }
        }
    }
    return true;
}

} // namespace rd::ui
