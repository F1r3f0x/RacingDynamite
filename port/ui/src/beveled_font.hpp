#pragma once

#include <rd/ui/beveled_font.hpp>

#include <ft2build.h>
#include FT_FREETYPE_H

namespace rd::ui {

// Draw one transparent RGBA cell. The reference width is the H cell width in atlas pixels.
bool raster_beveled_glyph(FT_Face face, UiFontId font, u8 code, bool retail, i32 scale,
                          i32 w, i32 h, i32 reference_width, u8* dst, i32 stride,
                          const BevelStyleOverride* style_override = nullptr);

} // namespace rd::ui
