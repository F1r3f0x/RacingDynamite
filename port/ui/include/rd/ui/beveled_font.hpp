#ifndef RD_UI_BEVELED_FONT_HPP
#define RD_UI_BEVELED_FONT_HPP

#include <rd/core/formats/fonts.hpp>
#include <rd/core/types.hpp>
#include <rd/ui/ui_font_ids.hpp>

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace rd::ui {

struct BevelStyleOverride {
    std::array<u8, 3> face{};
    std::array<u8, 3> shine{};
    std::array<u8, 3> shade{};
    bool operator==(const BevelStyleOverride&) const = default;
};

struct BeveledGlyphImage {
    u32 codepoint = 0;
    i32 width = 0;
    i32 height = 0;
    i32 advance = 0;
    f32 sx = 1.0f;
    f32 sy = 1.0f;
    f32 left = 0.0f;
    f32 top = 0.0f;
    f32 source_xmin = 0.0f;
    f32 source_ymax = 0.0f;
    std::vector<u8> rgba; // width * height * 4, straight-alpha RGBA8
};

struct BeveledStyleSet {
    std::string name; // "lite", "dark", "grey"
    UiFontId font_id = UiFontId::lft_red_lite;
    std::vector<BeveledGlyphImage> glyphs;
};

struct BeveledFontExport {
    std::string source_ttf;
    i32 scale = 8;
    i32 cell_height = 0;
    f32 cap_height = 0.0f;
    f32 baseline = 0.0f;
    i32 reference_width = 0;
    i32 space_advance = 0;
    std::vector<BeveledStyleSet> styles;
};

// Returns the first existing bold system TTF candidate used for beveled HD text, or empty.
std::string find_default_beveled_ttf();

// Rasterizes printable ASCII (0x21..0x7E) plus Ignition's accented characters
// (Å Ä Ö Ó Ñ É Ü ¿ ¡) in lite, dark, and grey styles using the exact in-game beveler.
bool export_beveled_font_glyphs(const formats::LftFont* lft_ref,
                                std::string_view explicit_ttf_path, i32 scale,
                                BeveledFontExport& out, std::string* error = nullptr);

} // namespace rd::ui

#endif // RD_UI_BEVELED_FONT_HPP
