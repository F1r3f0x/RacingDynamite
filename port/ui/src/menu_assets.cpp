#include <rd/ui/menu_assets.hpp>

#include <rd/core/formats/images.hpp>
#include <rd/core/formats/palette_lut.hpp>
#include <rd/core/gfx/font_scan.h>

#include <algorithm>
#include <cstring>

namespace rd::ui {
namespace {

constexpr std::array<hal::RgbColor, 24> kBakedPanelGradient = {{
    {255, 255, 255}, // 0: top outer bevel highlight
    {4, 4, 4},       // 1: top inner bevel dark
    {255, 255, 255}, // 2: top inner bevel highlight
    {181, 0, 0},     // 3: Ignition crimson body
    {206, 17, 2},    // 4: Ignition crimson upper sheen
    {181, 0, 0},     // 5..16: Ignition crimson body
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {181, 0, 0},
    {150, 8, 4},     // 17: lower sheen
    {181, 0, 0},     // 18: crimson
    {255, 255, 255}, // 19: bottom bevel highlight
    {4, 4, 4},       // 20: bottom inner bevel dark
    {255, 255, 255}, // 21: bottom outer bevel highlight
    {14, 10, 12},    // 22: drop shadow
    {14, 10, 12},    // 23: drop shadow
}};

constexpr std::array<const char*, static_cast<std::size_t>(LftFontSlot::count)> kLftPaths = {
    "BALTAZAR/DATA/RED_LITE.LFT",
    "BALTAZAR/DATA/RED_DARK.LFT",
    "BALTAZAR/DATA/RED_GREY.LFT",
    "BALTAZAR/DATA/BLUELITE.LFT",
    "BALTAZAR/DATA/BLUEDARK.LFT",
    "BALTAZAR/DATA/BLUEGREY.LFT",
    "FONTS/SMALL.LFT",
    "FONTS/MINI.LFT",
    "FONTS/RESULT.LFT",
};

IndexedSprite pack_strided_sprite(const RdSystemSprite& s) {
    IndexedSprite out;
    if (s.width <= 0 || s.height <= 0 || s.stride < s.width || !s.pixels) return out;
    out.width = s.width;
    out.height = s.height;
    out.pixels.resize(static_cast<std::size_t>(s.width) * static_cast<std::size_t>(s.height));
    for (i32 y = 0; y < s.height; ++y) {
        std::memcpy(out.pixels.data() + static_cast<std::size_t>(y) * s.width,
                    s.pixels + static_cast<std::size_t>(y) * s.stride,
                    static_cast<std::size_t>(s.width));
    }
    return out;
}

} // namespace

MenuAssetBundle::MenuAssetBundle() {
    reset_fallback_gradient();
}

void MenuAssetBundle::reset_fallback_gradient() noexcept {
    panel_fill_indices_ = {251, 229, 251, 253, 196, 253, 253, 253, 253, 253, 253, 253,
                           253, 253, 253, 253, 253, 213, 253, 251, 229, 251, 5,   5};
    panel_fill_rgb_ = kBakedPanelGradient;
}

void MenuAssetBundle::clear() {
    loaded_ = false;
    menu_palette_ = {};
    menu_tab_.clear();
    canada_shd_.clear();
    panel_tiles_.clear();
    logo_ = {};
    corners_ = {};
    cursor_ = {};
    lft_fonts_ = {};
    reset_fallback_gradient();
}

bool MenuAssetBundle::load(hal::IFileSystem& files, std::string* error) {
    clear();

    auto fail = [&](std::string_view what) -> bool {
        clear();
        if (error) *error = "MenuAssetBundle failed loading: " + std::string(what);
        return false;
    };

    std::vector<u8> bytes;

    // 1. MENU.COL palette
    if (!files.read_file("BALTAZAR/DATA/MENU.COL", bytes) ||
        !formats::load_col_palette(bytes, menu_palette_)) {
        return fail("BALTAZAR/DATA/MENU.COL");
    }

    // 2. MENU.TAB (65,536 bytes)
    if (!files.read_file("BALTAZAR/DATA/MENU.TAB", menu_tab_) ||
        menu_tab_.size() != formats::kLut64KSize) {
        return fail("BALTAZAR/DATA/MENU.TAB");
    }

    // 3. CANADA.SHD (65,536 bytes)
    if (!files.read_file("LEVELS/CANADA/CANADA.SHD", canada_shd_) ||
        canada_shd_.size() != formats::kLut64KSize) {
        return fail("LEVELS/CANADA/CANADA.SHD");
    }

    // 4. MENUBKG.DAT (padded to 37,720 bytes; 0x9340..0x9357 = 24-stop fill gradient)
    if (!files.read_file("MENUBKG.DAT", panel_tiles_) || panel_tiles_.empty()) {
        return fail("MENUBKG.DAT");
    }
    panel_tiles_.resize(formats::kMenuBkgSize, 0);
    for (std::size_t i = 0; i < 24; ++i) {
        const u8 idx = panel_tiles_[formats::kMenuBkgGlyphBytes + i];
        panel_fill_indices_[i] = idx;
        panel_fill_rgb_[i] = menu_palette_[idx];
    }

    // 5. IGN_LOGO.PIC (173x57)
    formats::PicImage pic;
    if (!files.read_file("BALTAZAR/DATA/IGN_LOGO.PIC", bytes) ||
        !formats::load_pic_image(bytes, pic) || pic.width != 173 || pic.height != 57) {
        return fail("BALTAZAR/DATA/IGN_LOGO.PIC");
    }
    logo_.width = pic.width;
    logo_.height = pic.height;
    logo_.pixels = std::move(pic.pixels);

    // 6. N_SYSGFX.PIC -> 4 rounded 20x20 screen corners + 61x58 cursor via rd_system_art
    std::vector<u8> sys_raw;
    if (!files.read_file("N_SYSGFX.PIC", sys_raw) || !formats::load_pic_image(sys_raw, pic) ||
        pic.width != 256 || pic.height < 412 || sys_raw.size() < 0x1354eu + 106u * 256u) {
        return fail("N_SYSGFX.PIC");
    }
    std::vector<u8> tmp_lookup(formats::kLut64KSize, 0);
    RdSystemSprite sys_sprites[5]{};
    rd_system_art(tmp_lookup.data(), sys_raw.data(), sys_sprites);
    for (std::size_t i = 0; i < 4; ++i) {
        corners_[i] = pack_strided_sprite(sys_sprites[i]);
        if (corners_[i].width != 20 || corners_[i].height != 20) {
            return fail("N_SYSGFX.PIC corners");
        }
    }
    cursor_ = pack_strided_sprite(sys_sprites[4]);

    // 7. All 9 retail .LFT fonts
    for (std::size_t i = 0; i < kLftPaths.size(); ++i) {
        if (!files.read_file(kLftPaths[i], bytes) ||
            !formats::load_lft_font(bytes, lft_fonts_[i])) {
            return fail(kLftPaths[i]);
        }
    }

    loaded_ = true;
    return true;
}

const formats::LftFont* MenuAssetBundle::lft_font(UiFontId id) const noexcept {
    if (!loaded_ || !is_lft_font(id)) return nullptr;
    const auto idx = static_cast<std::size_t>(id);
    if (idx >= lft_fonts_.size()) return nullptr;
    return &lft_fonts_[idx];
}

} // namespace rd::ui
