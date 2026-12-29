#include "beveled_font.hpp"

#include FT_OUTLINE_H
#include FT_STROKER_H

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <vector>

namespace rd::ui {
namespace {

constexpr std::array<const char*, 8> kBoldCandidates = {
    "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf",
    "/usr/share/fonts/TTF/FiraSans-Bold.ttf",
};

struct GlyphTransform {
    f32 sx = 1.0f;
    f32 sy = 1.0f;
    f32 left = 0.0f;
    f32 top = 0.0f;
    f32 source_xmin = 0.0f;
    f32 source_ymax = 0.0f;
};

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
                  i32 reference_width, u8* mask, u8* border,
                  GlyphTransform* out_transform = nullptr) {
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
    if (out_transform) {
        out_transform->sx = sx;
        out_transform->sy = sy;
        out_transform->left = left;
        out_transform->top = top;
        out_transform->source_xmin = static_cast<f32>(box.xMin);
        out_transform->source_ymax = static_cast<f32>(box.yMax);
    }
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

bool raster_beveled_unicode(FT_Face face, UiFontId font, FT_ULong ch, i32 scale, i32 w, i32 h,
                            i32 reference_width, u8* dst, i32 stride,
                            const BevelStyleOverride* style_override, bool unpremultiply,
                            GlyphTransform* out_transform) {
    Style s = style_for(font);
    if (style_override) {
        s.face = style_override->face;
        s.shine = style_override->shine;
        s.shade = style_override->shade;
    }
    std::vector<u8> mask(static_cast<std::size_t>(w) * h), border(mask.size());
    if (!raster_masks(face, ch, s, scale, w, h, reference_width, mask.data(), border.data(),
                      out_transform)) {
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
            const u8 alpha = std::max({border[i], mask[i], drop});
            pixel[3] = alpha;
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
                int premul = (color * mask[i] + divisor / 2) / divisor;
                if (unpremultiply && alpha > 0 && alpha < 255) {
                    premul = std::min(255, (premul * 255 + alpha / 2) / alpha);
                }
                pixel[c] = static_cast<u8>(premul);
            }
        }
    }
    return true;
}

int retail_slot_for_unicode(u32 cp) noexcept {
    if (cp >= 33 && cp <= 126 && !(cp >= 'a' && cp <= 'z')) {
        if (cp == '(') return '{';
        if (cp == ')') return '}';
        return static_cast<int>(cp);
    }
    switch (cp) {
        case 0x00C5: return 'a'; // Å
        case 0x00C4: return 'b'; // Ä
        case 0x00D6: return 'c'; // Ö
        case 0x00D3: return 'e'; // Ó
        case 0x00D1: return 'f'; // Ñ
        case 0x00C9: return 'g'; // É
        case 0x00DC: return 'h'; // Ü
        case 0x00BF: return 'i'; // ¿
        case 0x00A1: return 'j'; // ¡
        default: return -1;
    }
}

} // namespace

std::string find_default_beveled_ttf() {
    std::error_code ec;
    for (const char* p : kBoldCandidates) {
        if (std::filesystem::is_regular_file(p, ec)) return p;
        ec.clear();
    }
    return {};
}

bool raster_beveled_glyph(FT_Face face, UiFontId font, u8 code, bool retail, i32 scale,
                          i32 w, i32 h, i32 reference_width, u8* dst, i32 stride,
                          const BevelStyleOverride* style_override) {
    const FT_ULong ch = retail ? retail_character(code) : code;
    return raster_beveled_unicode(face, font, ch, scale, w, h, reference_width, dst, stride,
                                  style_override, false, nullptr);
}

bool export_beveled_font_glyphs(const formats::LftFont* lft_ref,
                                std::string_view explicit_ttf_path, i32 scale,
                                BeveledFontExport& out, std::string* error) {
    out = {};
    if (scale < 2 || scale > 12) {
        if (error) *error = "font scale must be between 2 and 12";
        return false;
    }
    const std::string ttf_path =
        explicit_ttf_path.empty() ? find_default_beveled_ttf() : std::string(explicit_ttf_path);
    if (ttf_path.empty()) {
        if (error) *error = "no bold TrueType font found on system";
        return false;
    }

    FT_Library lib = nullptr;
    if (FT_Init_FreeType(&lib) != 0) {
        if (error) *error = "FT_Init_FreeType failed";
        return false;
    }
    FT_Face face = nullptr;
    if (FT_New_Face(lib, ttf_path.c_str(), 0, &face) != 0 || !FT_IS_SCALABLE(face) ||
        FT_Set_Pixel_Sizes(face, 0, 128) != 0) {
        if (face) FT_Done_Face(face);
        FT_Done_FreeType(lib);
        if (error) *error = "cannot open scalable font: " + ttf_path;
        return false;
    }

    const i32 row_h = (lft_ref && lft_ref->spacing > 0) ? static_cast<i32>(lft_ref->spacing) : 15;
    const i32 height_ref = (lft_ref && lft_ref->height > 0) ? static_cast<i32>(lft_ref->height) : 15;
    const i32 fallback_w = std::max(4, row_h * 3 / 4);
    auto lft_width = [&](u32 cp) -> i32 {
        if (lft_ref) {
            const int slot = retail_slot_for_unicode(cp);
            if (slot >= 32 && slot < 32 + static_cast<int>(formats::kLftGlyphCount)) {
                const auto& g = lft_ref->glyphs[static_cast<std::size_t>(slot - 32)];
                if (g.present && g.width > 0) return static_cast<i32>(g.width);
            }
        }
        return fallback_w;
    };

    const i32 h_cell_w = lft_width('H') * scale;
    const Style base_style = style_for(UiFontId::lft_red_lite);
    out.source_ttf = ttf_path;
    out.scale = scale;
    out.cell_height = row_h * scale;
    out.cap_height = base_style.cap_height * static_cast<f32>(scale);
    out.baseline = (base_style.top + base_style.cap_height) * static_cast<f32>(scale);
    out.reference_width = h_cell_w;
    out.space_advance = static_cast<i32>(static_cast<f64>(height_ref) * 0.35) * scale;

    std::vector<u32> codepoints;
    codepoints.reserve(105);
    for (u32 cp = 0x21; cp <= 0x7E; ++cp) codepoints.push_back(cp);
    constexpr std::array<u32, 9> kAccents = {
        0x00A1, 0x00BF, 0x00C4, 0x00C5, 0x00C9, 0x00D1, 0x00D3, 0x00D6, 0x00DC,
    };
    for (u32 cp : kAccents) codepoints.push_back(cp);

    struct StyleSpec {
        const char* name;
        UiFontId id;
    };
    constexpr std::array<StyleSpec, 3> kStyles = {{
        {"lite", UiFontId::lft_red_lite},
        {"dark", UiFontId::lft_red_dark},
        {"grey", UiFontId::lft_red_grey},
    }};

    for (const auto& st : kStyles) {
        BeveledStyleSet set{};
        set.name = st.name;
        set.font_id = st.id;
        for (u32 cp : codepoints) {
            const i32 cw = lft_width(cp);
            const i32 w = cw * scale;
            const i32 h = row_h * scale;
            BeveledGlyphImage img{};
            img.codepoint = cp;
            img.width = w;
            img.height = h;
            img.advance = (cw + 1) * scale;
            img.rgba.assign(static_cast<std::size_t>(w) * h * 4u, 0u);
            GlyphTransform xf{};
            if (!raster_beveled_unicode(face, st.id, cp, scale, w, h, h_cell_w, img.rgba.data(),
                                        w * 4, nullptr, true, &xf)) {
                continue;
            }
            img.sx = xf.sx;
            img.sy = xf.sy;
            img.left = xf.left;
            img.top = xf.top;
            img.source_xmin = xf.source_xmin;
            img.source_ymax = xf.source_ymax;
            set.glyphs.push_back(std::move(img));
        }
        out.styles.push_back(std::move(set));
    }

    FT_Done_Face(face);
    FT_Done_FreeType(lib);
    if (out.styles.empty() || out.styles[0].glyphs.empty()) {
        if (error) *error = "no glyphs rasterized from " + ttf_path;
        return false;
    }
    return true;
}

} // namespace rd::ui
