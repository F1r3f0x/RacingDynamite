#include <rd/ui/ui_font_atlas.hpp>

#include "beveled_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <optional>

namespace rd::ui {
namespace {

constexpr std::array<std::array<u8, 8>, 95> kFont8x8 = {{
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // ' '
    {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00}, // '!'
    {0x36, 0x36, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00}, // '"'
    {0x36, 0x36, 0x7F, 0x36, 0x7F, 0x36, 0x36, 0x00}, // '#'
    {0x0C, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x0C, 0x00}, // '$'
    {0x00, 0x63, 0x33, 0x18, 0x0C, 0x66, 0x63, 0x00}, // '%'
    {0x1C, 0x36, 0x1C, 0x6E, 0x3B, 0x33, 0x6E, 0x00}, // '&'
    {0x06, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00}, // '\''
    {0x18, 0x0C, 0x06, 0x06, 0x06, 0x0C, 0x18, 0x00}, // '('
    {0x06, 0x0C, 0x18, 0x18, 0x18, 0x0C, 0x06, 0x00}, // ')'
    {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00}, // '*'
    {0x00, 0x0C, 0x0C, 0x3F, 0x0C, 0x0C, 0x00, 0x00}, // '+'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // ','
    {0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00}, // '-'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // '.'
    {0x60, 0x30, 0x18, 0x0C, 0x06, 0x03, 0x01, 0x00}, // '/'
    {0x3E, 0x63, 0x73, 0x7B, 0x6F, 0x67, 0x3E, 0x00}, // '0'
    {0x0C, 0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x00}, // '1'
    {0x1E, 0x33, 0x30, 0x1C, 0x06, 0x33, 0x3F, 0x00}, // '2'
    {0x1E, 0x33, 0x30, 0x1C, 0x30, 0x33, 0x1E, 0x00}, // '3'
    {0x38, 0x3C, 0x36, 0x33, 0x7F, 0x30, 0x78, 0x00}, // '4'
    {0x3F, 0x03, 0x1F, 0x30, 0x30, 0x33, 0x1E, 0x00}, // '5'
    {0x1C, 0x06, 0x03, 0x1F, 0x33, 0x33, 0x1E, 0x00}, // '6'
    {0x3F, 0x33, 0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x00}, // '7'
    {0x1E, 0x33, 0x33, 0x1E, 0x33, 0x33, 0x1E, 0x00}, // '8'
    {0x1E, 0x33, 0x33, 0x3E, 0x30, 0x18, 0x0E, 0x00}, // '9'
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x00}, // ':'
    {0x00, 0x0C, 0x0C, 0x00, 0x00, 0x0C, 0x0C, 0x06}, // ';'
    {0x18, 0x0C, 0x06, 0x03, 0x06, 0x0C, 0x18, 0x00}, // '<'
    {0x00, 0x00, 0x3F, 0x00, 0x00, 0x3F, 0x00, 0x00}, // '='
    {0x06, 0x0C, 0x18, 0x30, 0x18, 0x0C, 0x06, 0x00}, // '>'
    {0x1E, 0x33, 0x30, 0x18, 0x0C, 0x00, 0x0C, 0x00}, // '?'
    {0x3E, 0x63, 0x7B, 0x7B, 0x7B, 0x03, 0x1E, 0x00}, // '@'
    {0x0C, 0x1E, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x00}, // 'A'
    {0x3F, 0x66, 0x66, 0x3E, 0x66, 0x66, 0x3F, 0x00}, // 'B'
    {0x3C, 0x66, 0x03, 0x03, 0x03, 0x66, 0x3C, 0x00}, // 'C'
    {0x1F, 0x36, 0x66, 0x66, 0x66, 0x36, 0x1F, 0x00}, // 'D'
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x46, 0x7F, 0x00}, // 'E'
    {0x7F, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00}, // 'F'
    {0x3C, 0x66, 0x03, 0x03, 0x73, 0x66, 0x7C, 0x00}, // 'G'
    {0x33, 0x33, 0x33, 0x3F, 0x33, 0x33, 0x33, 0x00}, // 'H'
    {0x1E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'I'
    {0x78, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E, 0x00}, // 'J'
    {0x67, 0x66, 0x36, 0x1E, 0x36, 0x66, 0x67, 0x00}, // 'K'
    {0x0F, 0x06, 0x06, 0x06, 0x46, 0x66, 0x7F, 0x00}, // 'L'
    {0x63, 0x77, 0x7F, 0x7F, 0x6B, 0x63, 0x63, 0x00}, // 'M'
    {0x63, 0x67, 0x6F, 0x7B, 0x73, 0x63, 0x63, 0x00}, // 'N'
    {0x1C, 0x36, 0x63, 0x63, 0x63, 0x36, 0x1C, 0x00}, // 'O'
    {0x3F, 0x66, 0x66, 0x3E, 0x06, 0x06, 0x0F, 0x00}, // 'P'
    {0x1E, 0x33, 0x33, 0x33, 0x3B, 0x1E, 0x38, 0x00}, // 'Q'
    {0x3F, 0x66, 0x66, 0x3E, 0x36, 0x66, 0x67, 0x00}, // 'R'
    {0x1E, 0x33, 0x07, 0x0E, 0x38, 0x33, 0x1E, 0x00}, // 'S'
    {0x3F, 0x2D, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'T'
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3F, 0x00}, // 'U'
    {0x33, 0x33, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // 'V'
    {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // 'W'
    {0x63, 0x63, 0x36, 0x1C, 0x1C, 0x36, 0x63, 0x00}, // 'X'
    {0x33, 0x33, 0x33, 0x1E, 0x0C, 0x0C, 0x1E, 0x00}, // 'Y'
    {0x7F, 0x63, 0x31, 0x18, 0x4C, 0x66, 0x7F, 0x00}, // 'Z'
    {0x1E, 0x06, 0x06, 0x06, 0x06, 0x06, 0x1E, 0x00}, // '['
    {0x03, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00}, // '\\'
    {0x1E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x1E, 0x00}, // ']'
    {0x08, 0x1C, 0x36, 0x63, 0x00, 0x00, 0x00, 0x00}, // '^'
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF}, // '_'
    {0x0C, 0x0C, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00}, // '`'
    {0x00, 0x00, 0x1E, 0x30, 0x3E, 0x33, 0x6E, 0x00}, // 'a'
    {0x07, 0x06, 0x06, 0x3E, 0x66, 0x66, 0x3B, 0x00}, // 'b'
    {0x00, 0x00, 0x1E, 0x33, 0x03, 0x33, 0x1E, 0x00}, // 'c'
    {0x38, 0x30, 0x30, 0x3E, 0x33, 0x33, 0x6E, 0x00}, // 'd'
    {0x00, 0x00, 0x1E, 0x33, 0x3F, 0x03, 0x1E, 0x00}, // 'e'
    {0x1C, 0x36, 0x06, 0x0F, 0x06, 0x06, 0x0F, 0x00}, // 'f'
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // 'g'
    {0x07, 0x06, 0x36, 0x6E, 0x66, 0x66, 0x67, 0x00}, // 'h'
    {0x0C, 0x00, 0x0E, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'i'
    {0x30, 0x00, 0x30, 0x30, 0x30, 0x33, 0x33, 0x1E}, // 'j'
    {0x07, 0x06, 0x66, 0x36, 0x1E, 0x36, 0x67, 0x00}, // 'k'
    {0x0E, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x1E, 0x00}, // 'l'
    {0x00, 0x00, 0x33, 0x7F, 0x7F, 0x6B, 0x63, 0x00}, // 'm'
    {0x00, 0x00, 0x1F, 0x33, 0x33, 0x33, 0x33, 0x00}, // 'n'
    {0x00, 0x00, 0x1E, 0x33, 0x33, 0x33, 0x1E, 0x00}, // 'o'
    {0x00, 0x00, 0x3B, 0x66, 0x66, 0x3E, 0x06, 0x0F}, // 'p'
    {0x00, 0x00, 0x6E, 0x33, 0x33, 0x3E, 0x30, 0x78}, // 'q'
    {0x00, 0x00, 0x3B, 0x6E, 0x66, 0x06, 0x0F, 0x00}, // 'r'
    {0x00, 0x00, 0x3E, 0x03, 0x1E, 0x30, 0x1F, 0x00}, // 's'
    {0x08, 0x0C, 0x3E, 0x0C, 0x0C, 0x2C, 0x18, 0x00}, // 't'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x6E, 0x00}, // 'u'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x1E, 0x0C, 0x00}, // 'v'
    {0x00, 0x00, 0x63, 0x6B, 0x7F, 0x7F, 0x36, 0x00}, // 'w'
    {0x00, 0x00, 0x63, 0x36, 0x1C, 0x36, 0x63, 0x00}, // 'x'
    {0x00, 0x00, 0x33, 0x33, 0x33, 0x3E, 0x30, 0x1F}, // 'y'
    {0x00, 0x00, 0x3F, 0x19, 0x0C, 0x26, 0x3F, 0x00}, // 'z'
    {0x38, 0x0C, 0x0C, 0x07, 0x0C, 0x0C, 0x38, 0x00}, // '{'
    {0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x18, 0x00}, // '|'
    {0x07, 0x0C, 0x0C, 0x38, 0x0C, 0x0C, 0x07, 0x00}, // '}'
    {0x6E, 0x3B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // '~'
}};

constexpr std::array<const char*, 6> kSansCandidates = {
    "/usr/share/fonts/noto/NotoSans-Regular.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/TTF/FiraSans-Medium.ttf",
};

constexpr std::array<const char*, 4> kMonoCandidates = {
    "/usr/share/fonts/noto/NotoSansMono-Regular.ttf",
    "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",
};

std::string find_first_existing(std::span<const char* const> candidates) {
    std::error_code ec;
    for (const char* p : candidates) {
        if (std::filesystem::is_regular_file(p, ec)) return p;
        ec.clear();
    }
    return {};
}

u64 make_ft_key(u8 face_idx, u16 px_size, u32 codepoint) noexcept {
    return (static_cast<u64>(face_idx) << 48) | (static_cast<u64>(px_size) << 32) |
           static_cast<u64>(codepoint);
}

} // namespace

struct UiFontAtlas::FtState {
    static constexpr std::size_t kLftCount = static_cast<std::size_t>(LftFontSlot::count);
    static constexpr std::size_t kTotalCount = UiFontAtlas::kTotalFontOverrideCount;
    FT_Library lib = nullptr;
    FT_Face faces[3]{}; // sans, mono, menu bold
    u16 active_px[2] = {0, 0};
    std::array<std::vector<u8>, kTotalCount> override_bytes{};
    std::array<FT_Face, kTotalCount> override_faces{};
    std::array<std::optional<BevelStyleOverride>, kTotalCount> override_styles{};

    ~FtState() { release(); }

    void release_overrides() {
        for (std::size_t i = 0; i < kTotalCount; ++i) {
            if (override_faces[i]) {
                FT_Done_Face(override_faces[i]);
                override_faces[i] = nullptr;
            }
            override_bytes[i].clear();
            override_styles[i].reset();
        }
    }

    void release() {
        release_overrides();
        for (auto& f : faces) {
            if (f) {
                FT_Done_Face(f);
                f = nullptr;
            }
        }
        active_px[0] = active_px[1] = 0;
        if (lib) {
            FT_Done_FreeType(lib);
            lib = nullptr;
        }
    }
};

UiFontAtlas::UiFontAtlas() : ft_(std::make_unique<FtState>()) {}

UiFontAtlas::~UiFontAtlas() {
    shutdown();
}

bool UiFontAtlas::has_freetype_sans() const noexcept {
    return ft_ && ft_->faces[0] != nullptr;
}

bool UiFontAtlas::has_freetype_mono() const noexcept {
    return ft_ && ft_->faces[1] != nullptr;
}

void UiFontAtlas::shutdown() {
    if (gl_) {
        if (lft_tex_) gl_->DeleteTextures(1, &lft_tex_);
        if (bevel_tex_) gl_->DeleteTextures(1, &bevel_tex_);
        if (ft_tex_) gl_->DeleteTextures(1, &ft_tex_);
        if (bitmap8_tex_) gl_->DeleteTextures(1, &bitmap8_tex_);
        lft_tex_ = bevel_tex_ = ft_tex_ = bitmap8_tex_ = 0;
        gl_ = nullptr;
    }
    if (ft_) ft_->release();
    bevel_packed_ = false;
    bevel_rgba_.clear();
    lft_loaded_ = false;
    lft_dirty_ = false;
    ft_dirty_ = false;
    lft_rgba_.clear();
    ft_r8_.clear();
    ft_cache_.clear();
    lft_fonts_ = {};
    ft_pen_x_ = 1;
    ft_pen_y_ = 1;
    ft_row_h_ = 0;
}

bool UiFontAtlas::init_cpu(const MenuAssetBundle* assets, std::string_view sans_ttf_path,
                           std::string_view mono_ttf_path, std::string_view bold_ttf_path) {
    if (!ft_) ft_ = std::make_unique<FtState>();
    ft_->release();
    reset_ft_atlas();

    if (FT_Init_FreeType(&ft_->lib) == 0) {
        auto try_load = [&](int slot, std::string_view explicit_path,
                            std::span<const char* const> fallbacks) {
            std::string path;
            if (!explicit_path.empty()) {
                path = std::string(explicit_path);
            } else {
                path = find_first_existing(fallbacks);
            }
            if (!path.empty()) {
                FT_Face face = nullptr;
                if (FT_New_Face(ft_->lib, path.c_str(), 0, &face) == 0) {
                    ft_->faces[slot] = face;
                }
            }
        };
        try_load(0, sans_ttf_path, kSansCandidates);
        try_load(1, mono_ttf_path, kMonoCandidates);
        if (!bold_ttf_path.empty()) {
            try_load(2, bold_ttf_path, {});
        } else {
            const std::string bold_path = find_default_beveled_ttf();
            if (!bold_path.empty()) try_load(2, bold_path, {});
        }
    }

    pack_lft_assets(assets);
    return true;
}

void UiFontAtlas::set_menu_assets(const MenuAssetBundle* assets) {
    pack_lft_assets(assets);
}

void UiFontAtlas::set_dpi_scale(f32 scale) noexcept {
    dpi_scale_ = std::clamp(scale, 1.0f, 4.0f);
}

bool UiFontAtlas::set_beveled_font_override(UiFontId id, std::span<const u8> ttf_bytes,
                                            const BevelStyleOverride* style) {
    if (!is_lft_font(id)) return false;
    const std::size_t slot = static_cast<std::size_t>(id);
    if (slot >= FtState::kLftCount) return false;
    if (!ft_) ft_ = std::make_unique<FtState>();
    if (ttf_bytes.empty()) {
        if (ft_->override_faces[slot]) {
            FT_Done_Face(ft_->override_faces[slot]);
            ft_->override_faces[slot] = nullptr;
        }
        ft_->override_bytes[slot].clear();
        ft_->override_styles[slot].reset();
        bevel_packed_ = false;
        ++font_override_gen_;
        return true;
    }
    if (!ft_->lib && FT_Init_FreeType(&ft_->lib) != 0) return false;
    std::vector<u8> copy(ttf_bytes.begin(), ttf_bytes.end());
    FT_Face face = nullptr;
    if (FT_New_Memory_Face(ft_->lib, copy.data(), static_cast<FT_Long>(copy.size()), 0, &face) !=
            0 ||
        !face || !FT_IS_SCALABLE(face)) {
        if (face) FT_Done_Face(face);
        return false;
    }
    if (ft_->override_faces[slot]) {
        FT_Done_Face(ft_->override_faces[slot]);
        ft_->override_faces[slot] = nullptr;
    }
    ft_->override_bytes[slot] = std::move(copy);
    // Re-open face pointing to the moved buffer's stable storage.
    FT_Done_Face(face);
    face = nullptr;
    if (FT_New_Memory_Face(ft_->lib, ft_->override_bytes[slot].data(),
                           static_cast<FT_Long>(ft_->override_bytes[slot].size()), 0, &face) != 0 ||
        !face) {
        ft_->override_bytes[slot].clear();
        return false;
    }
    ft_->override_faces[slot] = face;
    if (style) ft_->override_styles[slot] = *style;
    else ft_->override_styles[slot].reset();
    bevel_packed_ = false;
    ++font_override_gen_;
    return true;
}

bool UiFontAtlas::set_hud_font_override(i32 hud_slot, std::span<const u8> ttf_bytes,
                                        const BevelStyleOverride* style) {
    if (hud_slot < 0 || static_cast<std::size_t>(hud_slot) >= kHudFontOverrideCount) return false;
    const std::size_t slot = FtState::kLftCount + static_cast<std::size_t>(hud_slot);
    if (!ft_) ft_ = std::make_unique<FtState>();
    if (ttf_bytes.empty()) {
        if (ft_->override_faces[slot]) {
            FT_Done_Face(ft_->override_faces[slot]);
            ft_->override_faces[slot] = nullptr;
        }
        ft_->override_bytes[slot].clear();
        ft_->override_styles[slot].reset();
        ++font_override_gen_;
        return true;
    }
    if (!ft_->lib && FT_Init_FreeType(&ft_->lib) != 0) return false;
    std::vector<u8> copy(ttf_bytes.begin(), ttf_bytes.end());
    FT_Face face = nullptr;
    if (FT_New_Memory_Face(ft_->lib, copy.data(), static_cast<FT_Long>(copy.size()), 0, &face) !=
            0 ||
        !face || !FT_IS_SCALABLE(face)) {
        if (face) FT_Done_Face(face);
        return false;
    }
    if (ft_->override_faces[slot]) {
        FT_Done_Face(ft_->override_faces[slot]);
        ft_->override_faces[slot] = nullptr;
    }
    ft_->override_bytes[slot] = std::move(copy);
    FT_Done_Face(face);
    face = nullptr;
    if (FT_New_Memory_Face(ft_->lib, ft_->override_bytes[slot].data(),
                           static_cast<FT_Long>(ft_->override_bytes[slot].size()), 0, &face) != 0 ||
        !face) {
        ft_->override_bytes[slot].clear();
        return false;
    }
    ft_->override_faces[slot] = face;
    if (style) ft_->override_styles[slot] = *style;
    else ft_->override_styles[slot].reset();
    ++font_override_gen_;
    return true;
}

bool UiFontAtlas::replace_beveled_font_overrides(std::span<const FontSlotOverride> slots,
                                                 std::string* error) {
    if (!ft_) ft_ = std::make_unique<FtState>();
    const std::size_t count = std::min(slots.size(), FtState::kTotalCount);
    bool any_non_empty = false;
    for (std::size_t i = 0; i < count; ++i) {
        if (!slots[i].ttf_bytes.empty()) {
            any_non_empty = true;
            break;
        }
    }
    if (any_non_empty && !ft_->lib && FT_Init_FreeType(&ft_->lib) != 0) {
        if (error) *error = "FT_Init_FreeType failed";
        return false;
    }

    std::array<std::vector<u8>, FtState::kTotalCount> staged_bytes{};
    std::array<FT_Face, FtState::kTotalCount> staged_faces{};
    std::array<std::optional<BevelStyleOverride>, FtState::kTotalCount> staged_styles{};

    auto cleanup_staged = [&] {
        for (FT_Face& f : staged_faces) {
            if (f) {
                FT_Done_Face(f);
                f = nullptr;
            }
        }
    };

    for (std::size_t i = 0; i < count; ++i) {
        if (slots[i].ttf_bytes.empty()) continue;
        staged_bytes[i].assign(slots[i].ttf_bytes.begin(), slots[i].ttf_bytes.end());
        FT_Face face = nullptr;
        if (FT_New_Memory_Face(ft_->lib, staged_bytes[i].data(),
                               static_cast<FT_Long>(staged_bytes[i].size()), 0, &face) != 0 ||
            !face || !FT_IS_SCALABLE(face)) {
            if (face) FT_Done_Face(face);
            cleanup_staged();
            if (error) *error = "failed to load scalable font for slot " + std::to_string(i);
            return false;
        }
        staged_faces[i] = face;
        staged_styles[i] = slots[i].style;
    }

    // Release old faces before swapping/destroying old byte buffers.
    // std::vector::swap preserves heap pointers so staged FT_Faces stay valid.
    ft_->release_overrides();
    for (std::size_t i = 0; i < FtState::kTotalCount; ++i) {
        ft_->override_bytes[i].swap(staged_bytes[i]);
        ft_->override_faces[i] = staged_faces[i];
        ft_->override_styles[i] = staged_styles[i];
    }
    bevel_packed_ = false;
    ++font_override_gen_;
    return true;
}

void UiFontAtlas::clear_beveled_font_overrides() {
    if (!ft_) return;
    if (!has_font_overrides()) return;
    ft_->release_overrides();
    bevel_packed_ = false;
    ++font_override_gen_;
}

void UiFontAtlas::set_font_overrides_enabled(bool enabled) noexcept {
    if (font_overrides_enabled_ == enabled) return;
    font_overrides_enabled_ = enabled;
    if (has_font_overrides()) {
        bevel_packed_ = false;
        ++font_override_gen_;
    }
}

bool UiFontAtlas::has_font_overrides() const noexcept {
    if (!ft_) return false;
    for (FT_Face f : ft_->override_faces) {
        if (f != nullptr) return true;
    }
    return false;
}

bool UiFontAtlas::has_hud_font_override(i32 hud_slot) const noexcept {
    if (!font_overrides_enabled_ || !ft_ || hud_slot < 0 ||
        static_cast<std::size_t>(hud_slot) >= kHudFontOverrideCount) {
        return false;
    }
    return ft_->override_faces[FtState::kLftCount + static_cast<std::size_t>(hud_slot)] != nullptr;
}

bool UiFontAtlas::render_hud_text_rgba(i32 hud_slot, std::string_view text, i32 target_w,
                                       i32 target_h, i32 raster_scale, std::vector<u8>& out_rgba,
                                       i32& out_w, i32& out_h) const {
    out_w = 0;
    out_h = 0;
    out_rgba.clear();
    if (!has_hud_font_override(hud_slot) || text.empty() || target_w <= 0 || target_h <= 0) {
        return false;
    }
    const std::size_t slot = FtState::kLftCount + static_cast<std::size_t>(hud_slot);
    FT_Face face = ft_->override_faces[slot];
    if (!face || FT_Set_Pixel_Sizes(face, 0, 128) != 0) return false;

    const i32 scale = std::clamp(raster_scale, 1, 4);
    out_w = std::clamp(target_w * scale, 1, 2048);
    out_h = std::clamp(target_h * scale, 1, 512);
    const i32 stride = out_w * 4;
    out_rgba.assign(static_cast<std::size_t>(out_h) * static_cast<std::size_t>(stride), 0u);

    BevelStyleOverride style{};
    if (ft_->override_styles[slot]) {
        style = *ft_->override_styles[slot];
    } else if (hud_slot == 1) {
        // font.hud.speed: crisp cyan-white digital readout
        style.face = {220, 248, 255};
        style.shine = {255, 255, 255};
        style.shade = {70, 155, 210};
    } else {
        // font.hud.pos & font.hud.yellow: warm Ignition gold
        style.face = {255, 232, 0};
        style.shine = {255, 255, 160};
        style.shade = {215, 130, 0};
    }

    const i32 ref_h = (out_h < 28) ? 8 : ((out_h < 42) ? 12 : 15);
    const UiFontId style_id =
        (ref_h == 8) ? UiFontId::lft_mini
                     : ((ref_h == 12) ? UiFontId::lft_small : UiFontId::lft_red_lite);
    const i32 bevel_scale = std::max(
        1, static_cast<i32>(std::lround(static_cast<f32>(out_h) / static_cast<f32>(ref_h))));

    // Distribute width proportionally across characters (spaces take half a cell).
    f32 total_units = 0.0f;
    for (char c : text) total_units += (c == ' ') ? 0.45f : 1.0f;
    if (total_units <= 0.0f) return false;
    const f32 unit_w = static_cast<f32>(out_w) / total_units;
    const i32 ref_w = std::max(4, static_cast<i32>(std::lround(unit_w)));

    f32 cursor = 0.0f;
    bool any_drawn = false;
    for (char raw : text) {
        const f32 w_f = (raw == ' ') ? (unit_w * 0.45f) : unit_w;
        const i32 x0 = std::clamp(static_cast<i32>(std::floor(cursor)), 0, out_w);
        const i32 x1 = std::clamp(static_cast<i32>(std::ceil(cursor + w_f)), x0, out_w);
        cursor += w_f;
        const unsigned char ch = static_cast<unsigned char>(raw);
        if (ch <= 32 || x1 <= x0) continue;
        const i32 cw = x1 - x0;
        if (raster_beveled_glyph(face, style_id, ch, false, bevel_scale, cw, out_h, ref_w,
                                 out_rgba.data() + static_cast<std::size_t>(x0) * 4u, stride,
                                 &style)) {
            any_drawn = true;
        }
    }
    return any_drawn;
}

void UiFontAtlas::pack_lft_assets(const MenuAssetBundle* assets) {
    bevel_packed_ = false;
    bevel_rgba_.clear();
    lft_loaded_ = false;
    lft_fonts_ = {};
    if (!assets || !assets->loaded()) {
        lft_rgba_.clear();
        lft_dirty_ = false;
        return;
    }

    lft_rgba_.assign(static_cast<std::size_t>(kLftAtlasSize) * kLftAtlasSize * 4u, 0u);
    const auto& pal = assets->menu_palette();
    i32 pen_x = 1;
    i32 pen_y = 1;
    i32 row_h = 0;

    for (std::size_t fi = 0; fi < static_cast<std::size_t>(LftFontSlot::count); ++fi) {
        const auto* src_font = assets->lft_font(static_cast<UiFontId>(fi));
        if (!src_font) continue;
        auto& dst_font = lft_fonts_[fi];
        dst_font.loaded = true;
        dst_font.height_ref = src_font->height;
        dst_font.row_height = src_font->spacing;

        for (std::size_t gi = 0; gi < formats::kLftGlyphCount; ++gi) {
            const auto& g = src_font->glyphs[gi];
            if (!g.present || g.width == 0 || g.height == 0 ||
                g.pixels.size() < static_cast<std::size_t>(g.width) * g.height) {
                continue;
            }
            if (pen_x + g.width + 1 > kLftAtlasSize) {
                pen_x = 1;
                pen_y += row_h + 1;
                row_h = 0;
            }
            if (pen_y + g.height + 1 > kLftAtlasSize) break;

            const bool has_shadow_ramp =
                (fi == static_cast<std::size_t>(LftFontSlot::mini) ||
                 fi == static_cast<std::size_t>(LftFontSlot::small));
            for (i32 y = 0; y < g.height; ++y) {
                for (i32 x = 0; x < g.width; ++x) {
                    const u8 idx = g.pixels[static_cast<std::size_t>(y) * g.width + x];
                    if (idx == 0) continue;
                    const std::size_t off =
                        (static_cast<std::size_t>(pen_y + y) * kLftAtlasSize + (pen_x + x)) * 4u;
                    if (has_shadow_ramp && idx <= 5u) {
                        static constexpr std::array<u8, 6> kShadowAlpha = {0, 185, 150, 120, 90, 60};
                        lft_rgba_[off + 0] = 0u;
                        lft_rgba_[off + 1] = 0u;
                        lft_rgba_[off + 2] = 0u;
                        lft_rgba_[off + 3] = kShadowAlpha[idx];
                        continue;
                    }
                    const auto& c = pal[idx];
                    lft_rgba_[off + 0] = c.r;
                    lft_rgba_[off + 1] = c.g;
                    lft_rgba_[off + 2] = c.b;
                    lft_rgba_[off + 3] = 255u;
                }
            }

            auto& entry = dst_font.glyphs[gi];
            entry.present = true;
            entry.width = g.width;
            entry.height = g.height;
            entry.u0 = static_cast<f32>(pen_x) / static_cast<f32>(kLftAtlasSize);
            entry.v0 = static_cast<f32>(pen_y) / static_cast<f32>(kLftAtlasSize);
            entry.u1 = static_cast<f32>(pen_x + g.width) / static_cast<f32>(kLftAtlasSize);
            entry.v1 = static_cast<f32>(pen_y + g.height) / static_cast<f32>(kLftAtlasSize);

            pen_x += g.width + 1;
            row_h = std::max<i32>(row_h, g.height);
        }
    }

    lft_loaded_ = true;
    lft_dirty_ = true;
}

bool UiFontAtlas::has_beveled_fonts() const noexcept {
    if (!lft_loaded_ || !ft_) return false;
    if (ft_->faces[2] && FT_IS_SCALABLE(ft_->faces[2])) return true;
    if (font_overrides_enabled_) {
        for (std::size_t i = 0; i < FtState::kLftCount; ++i) {
            if (ft_->override_faces[i] && FT_IS_SCALABLE(ft_->override_faces[i])) return true;
        }
    }
    return false;
}

u16 UiFontAtlas::menu_font_size(UiFontId id) const noexcept {
    if (is_lft_font(id)) {
        const auto& font = lft_fonts_[static_cast<std::size_t>(id)];
        if (font.loaded && font.row_height) return font.row_height;
        if (id == UiFontId::lft_mini) return 8;
        if (id == UiFontId::lft_small) return 12;
    }
    return 15;
}

void UiFontAtlas::pack_beveled_fonts() {
    bevel_packed_ = true;
    auto face_for = [&](std::size_t fi) -> FT_Face {
        if (font_overrides_enabled_ && ft_->override_faces[fi]) return ft_->override_faces[fi];
        return ft_->faces[2];
    };
    auto style_for_slot = [&](std::size_t fi) -> const BevelStyleOverride* {
        if (font_overrides_enabled_ && ft_->override_faces[fi] && ft_->override_styles[fi]) {
            return &*ft_->override_styles[fi];
        }
        return nullptr;
    };
    auto same_style = [](const BevelStyleOverride* a, const BevelStyleOverride* b) -> bool {
        if (a == nullptr && b == nullptr) return true;
        if (a == nullptr || b == nullptr) return false;
        return *a == *b;
    };

    auto try_pack = [&](i32 atlas_size) -> bool {
        constexpr i32 pad = 4; // transparent guard for minification
        const i32 stride = atlas_size * 4;
        bevel_rgba_.assign(static_cast<std::size_t>(atlas_size) * stride, 0);
        for (auto& font : lft_fonts_) {
            for (auto& g : font.glyphs) g.bevel = {};
            font.ascii.fill({});
        }
        i32 x = pad, y = pad, row_h = 0;
        bool overflowed = false;
        auto pack = [&](FT_Face face, UiFontId id, const BevelStyleOverride* style, u8 ch,
                        bool retail, int width, int height) -> BevelCell {
            const i32 w = width * kBevelScale, h = height * kBevelScale;
            if (w + 2 * pad > atlas_size || h + 2 * pad > atlas_size) {
                overflowed = true;
                return {};
            }
            if (x + w + pad > atlas_size) {
                x = pad;
                y += row_h + 2 * pad;
                row_h = 0;
            }
            if (y + h + pad > atlas_size) {
                overflowed = true;
                return {};
            }
            const auto& font = lft_fonts_[static_cast<std::size_t>(id)];
            const i32 reference_width = font.glyphs['H' - 32].width * kBevelScale;
            if (!raster_beveled_glyph(face, id, ch, retail, kBevelScale, w, h, reference_width,
                                      bevel_rgba_.data() + static_cast<std::size_t>(y) * stride +
                                          x * 4,
                                      stride, style)) {
                return {};
            }
            BevelCell cell{static_cast<u16>(x), static_cast<u16>(y), static_cast<u16>(w),
                           static_cast<u16>(h)};
            x += w + 2 * pad;
            row_h = std::max(row_h, h);
            return cell;
        };

        for (std::size_t fi = 0; fi < lft_fonts_.size(); ++fi) {
            auto& font = lft_fonts_[fi];
            if (!font.loaded) continue;
            FT_Face face = face_for(fi);
            if (!face || FT_Set_Pixel_Sizes(face, 0, 128) != 0) continue;
            const BevelStyleOverride* style = style_for_slot(fi);
            const auto id = static_cast<UiFontId>(fi);
            // The blue bands share red's lettering only when both use the exact same face & style.
            const bool blue = id >= UiFontId::lft_blue_lite && id <= UiFontId::lft_blue_grey;
            const bool share_red =
                blue && face == face_for(fi - 3) && same_style(style, style_for_slot(fi - 3));
            const auto* red = share_red ? &lft_fonts_[fi - 3] : nullptr;
            for (std::size_t gi = 0; gi < font.glyphs.size(); ++gi) {
                auto& g = font.glyphs[gi];
                if (!g.present) continue;
                if (red && red->glyphs[gi].width == g.width && red->row_height == g.height) {
                    g.bevel = red->glyphs[gi].bevel;
                } else {
                    g.bevel = pack(face, id, style, static_cast<u8>(gi + 32), true, g.width,
                                   g.height);
                    if (overflowed) return false;
                }
            }
            // Missing ASCII characters keep the advance of the normal UI fallback face.
            // Store the images independently so an editable 'a' cannot become a retail Å.
            if (red) {
                font.ascii = red->ascii;
            } else {
                for (u8 ch = 33; ch <= 126; ++ch) {
                    if (font.glyphs[ch - 32].present && !(ch >= 'a' && ch <= 'z')) continue;
                    const int width = std::max(4, font.row_height * 3 / 4);
                    font.ascii[ch - 32] =
                        pack(face, id, style, ch, false, width, font.row_height);
                    if (overflowed) return false;
                }
            }
        }
        bevel_atlas_size_ = atlas_size;
        return true;
    };

    if (!try_pack(kBevelAtlasSize)) {
        if (!try_pack(kBevelAtlasSize * 2)) {
            std::vector<u8>().swap(bevel_rgba_);
            bevel_atlas_size_ = 0;
        }
    }
}

void UiFontAtlas::reset_ft_atlas() {
    ft_r8_.assign(static_cast<std::size_t>(kFtAtlasSize) * kFtAtlasSize, 0u);
    ft_pen_x_ = 1;
    ft_pen_y_ = 1;
    ft_row_h_ = 0;
    ft_cache_.clear();
    ft_dirty_ = true;
    ++ft_atlas_gen_;
}

bool UiFontAtlas::init_gl(const GlApi& api, std::string* /*error*/) {
    if (gl_) {
        if (lft_tex_) gl_->DeleteTextures(1, &lft_tex_);
        if (bevel_tex_) gl_->DeleteTextures(1, &bevel_tex_);
        if (ft_tex_) gl_->DeleteTextures(1, &ft_tex_);
        if (bitmap8_tex_) gl_->DeleteTextures(1, &bitmap8_tex_);
        lft_tex_ = bevel_tex_ = ft_tex_ = bitmap8_tex_ = 0;
    }
    gl_ = &api;

    api.ActiveTexture(GL_TEXTURE0);

    // 1. Retail .LFT RGBA8 atlas (nearest-filtered for razor-sharp integer scaling)
    api.GenTextures(1, &lft_tex_);
    api.BindTexture(GL_TEXTURE_2D, lft_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kLftAtlasSize, kLftAtlasSize, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, lft_rgba_.empty() ? nullptr : lft_rgba_.data());
    lft_dirty_ = false;

    api.GenTextures(1, &bevel_tex_);
    api.BindTexture(GL_TEXTURE_2D, bevel_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
    bevel_packed_ = false;

    // 2. FreeType2 R8 atlas
    if (ft_r8_.empty()) reset_ft_atlas();
    api.GenTextures(1, &ft_tex_);
    api.BindTexture(GL_TEXTURE_2D, ft_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, kFtAtlasSize, kFtAtlasSize, 0, GL_RED,
                   GL_UNSIGNED_BYTE, ft_r8_.data());
    ft_dirty_ = false;

    // 3. Embedded 8x8 R8 zero-failure backup atlas (128x48)
    constexpr i32 kAtlasW = 128;
    constexpr i32 kAtlasH = 48;
    std::vector<u8> bmp(static_cast<std::size_t>(kAtlasW) * kAtlasH, 0u);
    for (int g = 0; g < 95; ++g) {
        const int col = g % 16;
        const int row = g / 16;
        for (int y = 0; y < 8; ++y) {
            const u8 bits = kFont8x8[static_cast<std::size_t>(g)][static_cast<std::size_t>(y)];
            for (int x = 0; x < 8; ++x) {
                if (((bits >> x) & 1u) != 0u) {
                    bmp[static_cast<std::size_t>(row * 8 + y) * kAtlasW + (col * 8 + x)] = 255u;
                }
            }
        }
    }
    api.GenTextures(1, &bitmap8_tex_);
    api.BindTexture(GL_TEXTURE_2D, bitmap8_tex_);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    api.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    api.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    api.TexImage2D(GL_TEXTURE_2D, 0, GL_R8, kAtlasW, kAtlasH, 0, GL_RED, GL_UNSIGNED_BYTE,
                   bmp.data());

    api.BindTexture(GL_TEXTURE_2D, 0);
    api.ActiveTexture(GL_TEXTURE0);
    return true;
}

void UiFontAtlas::sync_gpu() {
    if (!gl_) return;
    gl_->ActiveTexture(GL_TEXTURE0);
    if (lft_dirty_ && lft_tex_ && !lft_rgba_.empty()) {
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_->BindTexture(GL_TEXTURE_2D, lft_tex_);
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kLftAtlasSize, kLftAtlasSize, GL_RGBA,
                           GL_UNSIGNED_BYTE, lft_rgba_.data());
        lft_dirty_ = false;
    }
    if (bevel_tex_ && !bevel_rgba_.empty()) {
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
        gl_->BindTexture(GL_TEXTURE_2D, bevel_tex_);
        gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, bevel_atlas_size_, bevel_atlas_size_, 0,
                        GL_RGBA, GL_UNSIGNED_BYTE, bevel_rgba_.data());
        gl_->GenerateMipmap(GL_TEXTURE_2D);
        std::vector<u8>().swap(bevel_rgba_);
    }
    if (ft_dirty_ && ft_tex_ && !ft_r8_.empty()) {
        gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 1);
        gl_->BindTexture(GL_TEXTURE_2D, ft_tex_);
        gl_->TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kFtAtlasSize, kFtAtlasSize, GL_RED,
                           GL_UNSIGNED_BYTE, ft_r8_.data());
        ft_dirty_ = false;
    }
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    gl_->ActiveTexture(GL_TEXTURE0);
}

const UiFontAtlas::FtGlyphEntry* UiFontAtlas::get_or_raster_ft(u8 face_idx, u16 px_size,
                                                               u32 codepoint, f32& out_ascender,
                                                               f32& out_line_h) {
    if (!ft_) return nullptr;
    const u8 slot = (face_idx == 1 && ft_->faces[1]) ? 1u : 0u;
    FT_Face face = ft_->faces[slot];
    if (!face) return nullptr;

    const u16 sz = std::clamp<u16>(px_size, 8, 96);
    if (ft_->active_px[slot] != sz) {
        if (FT_Set_Pixel_Sizes(face, 0, sz) != 0) return nullptr;
        ft_->active_px[slot] = sz;
    }
    out_ascender = static_cast<f32>(face->size->metrics.ascender >> 6);
    out_line_h = std::max(static_cast<f32>(sz), static_cast<f32>(face->size->metrics.height >> 6));

    const u64 key = make_ft_key(slot, sz, codepoint);
    if (auto it = ft_cache_.find(key); it != ft_cache_.end()) {
        return &it->second;
    }

    if (FT_Load_Char(face, codepoint, FT_LOAD_RENDER | FT_LOAD_NO_BITMAP) != 0) {
        return nullptr;
    }

    const FT_GlyphSlot g = face->glyph;
    if (g->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) {
        return nullptr;
    }
    const i32 bw = static_cast<i32>(g->bitmap.width);
    const i32 bh = static_cast<i32>(g->bitmap.rows);
    if (bw > kFtAtlasSize - 2 || bh > kFtAtlasSize - 2) {
        return nullptr;
    }

    if (ft_r8_.empty()) reset_ft_atlas();
    if (ft_pen_x_ + bw + 1 > kFtAtlasSize) {
        ft_pen_x_ = 1;
        ft_pen_y_ += ft_row_h_ + 1;
        ft_row_h_ = 0;
    }
    if (ft_pen_y_ + bh + 1 > kFtAtlasSize) {
        reset_ft_atlas();
    }

    FtGlyphEntry entry{};
    entry.valid = true;
    entry.width = bw;
    entry.height = bh;
    entry.bearing_x = g->bitmap_left;
    entry.bearing_y = g->bitmap_top;
    entry.advance = static_cast<f32>(g->advance.x >> 6);

    if (bw > 0 && bh > 0 && g->bitmap.buffer) {
        const i32 pitch = g->bitmap.pitch;
        if (std::abs(pitch) < bw) return nullptr;
        for (i32 row = 0; row < bh; ++row) {
            const i32 src_row = (pitch < 0) ? (bh - 1 - row) : row;
            const u8* src =
                g->bitmap.buffer + static_cast<std::ptrdiff_t>(src_row) * std::abs(pitch);
            u8* dst = ft_r8_.data() + static_cast<std::size_t>(ft_pen_y_ + row) * kFtAtlasSize +
                      ft_pen_x_;
            std::memcpy(dst, src, static_cast<std::size_t>(bw));
        }
        entry.u0 = static_cast<f32>(ft_pen_x_) / static_cast<f32>(kFtAtlasSize);
        entry.v0 = static_cast<f32>(ft_pen_y_) / static_cast<f32>(kFtAtlasSize);
        entry.u1 = static_cast<f32>(ft_pen_x_ + bw) / static_cast<f32>(kFtAtlasSize);
        entry.v1 = static_cast<f32>(ft_pen_y_ + bh) / static_cast<f32>(kFtAtlasSize);
        ft_pen_x_ += bw + 1;
        ft_row_h_ = std::max(ft_row_h_, bh);
        ft_dirty_ = true;
    }

    auto [it, _] = ft_cache_.emplace(key, entry);
    return &it->second;
}

Clay_Dimensions UiFontAtlas::measure_text(UiFontId font_id, u16 font_size, u16 letter_spacing,
                                          u16 line_height, std::string_view text,
                                          TextMode mode) {
    return text_run(font_id, font_size, letter_spacing, line_height, 0, 0, text, mode, false, nullptr);
}

Clay_Dimensions UiFontAtlas::clay_measure_text(Clay_StringSlice text,
                                               Clay_TextElementConfig* config, void* user_data) {
    auto* self = static_cast<UiFontAtlas*>(user_data);
    const u16 font_id_raw = config ? config->fontId : static_cast<u16>(UiFontId::ui_sans);
    const UiFontId font_id =
        (font_id_raw < static_cast<u16>(UiFontId::count))
            ? static_cast<UiFontId>(font_id_raw)
            : UiFontId::ui_sans;
    const u16 font_size = config ? config->fontSize : 16;
    const u16 letter_spacing = config ? config->letterSpacing : 0;
    const u16 line_height = config ? config->lineHeight : 0;
    const std::string_view sv =
        (text.chars && text.length > 0)
            ? std::string_view(text.chars, static_cast<std::size_t>(text.length))
            : std::string_view{};
    if (!self) {
        return Clay_Dimensions{static_cast<f32>(sv.size()) * 8.0f,
                               static_cast<f32>(font_size > 0 ? font_size : 16)};
    }
    return self->measure_text(font_id, font_size, letter_spacing, line_height, sv);
}

void UiFontAtlas::layout_glyphs(UiFontId font_id, u16 font_size, u16 letter_spacing, f32 x, f32 y,
                                std::string_view text, std::vector<GlyphQuad>& out,
                                TextMode mode, bool beveled) {
    text_run(font_id, font_size, letter_spacing, 0, x, y, text, mode, beveled, &out);
}

Clay_Dimensions UiFontAtlas::text_run(UiFontId font_id, u16 font_size, u16 letter_spacing,
                                      u16 line_height, f32 x, f32 y, std::string_view text,
                                      TextMode mode, bool beveled, std::vector<GlyphQuad>* out) {
    const u16 req_px = font_size > 0 ? font_size : 16;
    const f32 extra_ls = static_cast<f32>(letter_spacing);

    const bool use_lft = is_lft_font(font_id) && lft_loaded_ &&
                         static_cast<std::size_t>(font_id) < lft_fonts_.size() &&
                         lft_fonts_[static_cast<std::size_t>(font_id)].loaded;
    const LftFontEntry* lft =
        use_lft ? &lft_fonts_[static_cast<std::size_t>(font_id)] : nullptr;
    const i32 lft_scale =
        lft ? std::max<i32>(1, static_cast<i32>(std::lround(
                                   static_cast<f32>(req_px) /
                                   static_cast<f32>(std::max<u16>(1, lft->row_height)))))
            : 1;
    const u8 ft_face_idx = (font_id == UiFontId::ui_mono) ? 1u : 0u;

    const bool use_bevel = beveled && use_lft && has_beveled_fonts();
    if (use_bevel && !bevel_packed_) pack_beveled_fonts();

    const int glyph_gap = mode == TextMode::race ? 0 : 1;
    f32 max_w = 0;
    int lines = 1;
    f32 cx = x;
    f32 cy = y;
    const f32 step_y =
        lft ? static_cast<f32>(lft->row_height * lft_scale) : static_cast<f32>(req_px);

    auto emit_bevel = [&](BevelCell cell, f32 width) {
        const f32 uv = 1.0f / static_cast<f32>(bevel_atlas_size_);
        out->push_back({cx, cy, cx + width, cy + step_y, cell.x * uv, cell.y * uv,
                        (cell.x + cell.w) * uv, (cell.y + cell.h) * uv, bevel_tex_, true});
    };

    // Preserve retail measurements for layout and hit testing. Scale each complete
    // line about its own center so letters and the gaps between them shrink together.
    std::size_t line_start = out ? out->size() : 0;
    auto finish_line = [&] {
        max_w = std::max(max_w, cx - x);
        if (!use_bevel || !out) return;
        const f32 mid_x = x + (cx - x) * 0.5f;
        const f32 mid_y = cy + step_y * 0.5f;
        for (; line_start < out->size(); ++line_start) {
            auto& q = (*out)[line_start];
            q.x0 = mid_x + (q.x0 - mid_x) * kHdMenuFontScale;
            q.x1 = mid_x + (q.x1 - mid_x) * kHdMenuFontScale;
            q.y0 = mid_y + (q.y0 - mid_y) * kHdMenuFontScale;
            q.y1 = mid_y + (q.y1 - mid_y) * kHdMenuFontScale;
        }
    };

    auto decode_utf8 = [&](std::size_t& idx) -> u32 {
        const unsigned char b0 = static_cast<unsigned char>(text[idx]);
        if (b0 < 0x80u) return b0;
        if ((b0 & 0xE0u) == 0xC0u && idx + 1 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[idx + 1]);
            if ((b1 & 0xC0u) == 0x80u) {
                ++idx;
                return ((u32(b0 & 0x1Fu) << 6) | u32(b1 & 0x3Fu));
            }
        } else if ((b0 & 0xF0u) == 0xE0u && idx + 2 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[idx + 1]);
            const unsigned char b2 = static_cast<unsigned char>(text[idx + 2]);
            if ((b1 & 0xC0u) == 0x80u && (b2 & 0xC0u) == 0x80u) {
                idx += 2;
                return ((u32(b0 & 0x0Fu) << 12) | (u32(b1 & 0x3Fu) << 6) | u32(b2 & 0x3Fu));
            }
        } else if ((b0 & 0xF8u) == 0xF0u && idx + 3 < text.size()) {
            const unsigned char b1 = static_cast<unsigned char>(text[idx + 1]);
            const unsigned char b2 = static_cast<unsigned char>(text[idx + 2]);
            const unsigned char b3 = static_cast<unsigned char>(text[idx + 3]);
            if ((b1 & 0xC0u) == 0x80u && (b2 & 0xC0u) == 0x80u && (b3 & 0xC0u) == 0x80u) {
                idx += 3;
                return ((u32(b0 & 0x07u) << 18) | (u32(b1 & 0x3Fu) << 12) |
                        (u32(b2 & 0x3Fu) << 6) | u32(b3 & 0x3Fu));
            }
        }
        return b0;
    };

    f32 max_h = step_y;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char raw_b = static_cast<unsigned char>(text[i]);
        const u32 ch = (mode == TextMode::ui && raw_b >= 0x80u) ? decode_utf8(i) : u32(raw_b);
        if (ch == '\n') {
            finish_line();
            ++lines;
            cx = x;
            cy += step_y;
            continue;
        }

        if (lft) {
            if (ch == ' ') {
                const i32 sp = static_cast<i32>(static_cast<f64>(lft->height_ref) * 0.35);
                cx += static_cast<f32>(sp * lft_scale) + extra_ls;
                continue;
            }
            const bool is_lower_ascii = (ch >= 'a' && ch <= 'z');
            static_assert(formats::kLftGlyphCount == 224, "LFT glyph count mismatch");
            if (ch >= 33 && ch < 256 && (!is_lower_ascii || mode != TextMode::ui)) {
                const auto& g = lft->glyphs[static_cast<std::size_t>(ch - 32)];
                if (g.present) {
                    const f32 gw = static_cast<f32>(g.width * lft_scale);
                    const f32 gh = static_cast<f32>(g.height * lft_scale);
                    if (out && use_bevel && g.bevel.w) {
                        emit_bevel(g.bevel, gw);
                    } else if (out) {
                        out->push_back({cx, cy, cx + gw, cy + gh, g.u0, g.v0, g.u1, g.v1,
                                       lft_tex_, true});
                    }
                    cx += static_cast<f32>((g.width + glyph_gap) * lft_scale) + extra_ls;
                    continue;
                }
            }
            if (mode == TextMode::race) continue;
        }

        const u16 raster_px = static_cast<u16>(
            std::clamp<i32>(static_cast<i32>(std::lround(static_cast<f32>(req_px) * dpi_scale_)),
                            6, 256));
        const f32 inv_dpi = 1.0f / dpi_scale_;
        f32 asc = 0.0f, lh = static_cast<f32>(raster_px);
        const auto cell = (use_bevel && lft && ch >= 33 && ch <= 126)
                              ? lft->ascii[ch - 32]
                              : BevelCell{};
        if (const FtGlyphEntry* fg = get_or_raster_ft(ft_face_idx, raster_px, ch, asc, lh)) {
            max_h = std::max(max_h, lh * inv_dpi);
            if (out && cell.w) {
                emit_bevel(cell, fg->advance * inv_dpi);
            } else if (out && fg->width > 0 && fg->height > 0) {
                const f32 gx0 = std::floor((cx + static_cast<f32>(fg->bearing_x) * inv_dpi) * dpi_scale_) * inv_dpi;
                const f32 gy0 = std::floor((cy + (asc - static_cast<f32>(fg->bearing_y)) * inv_dpi) * dpi_scale_) * inv_dpi;
                out->push_back(GlyphQuad{gx0, gy0, gx0 + static_cast<f32>(fg->width) * inv_dpi,
                                        gy0 + static_cast<f32>(fg->height) * inv_dpi, fg->u0,
                                        fg->v0, fg->u1, fg->v1, ft_tex_, false});
            }
            cx += fg->advance * inv_dpi + extra_ls;
        } else {
            const f32 bmp_scale = std::max(1.0f, std::floor(static_cast<f32>(req_px) / 8.0f));
            const f32 adv = 8.0f * bmp_scale;
            int code = static_cast<int>(ch);
            if (code < 32 || code > 126) code = '?';
            const int idx = code - 32;
            const int col = idx % 16;
            const int row = idx / 16;
            const f32 u0 = static_cast<f32>(col * 8) / 128.0f;
            const f32 u1 = static_cast<f32>(col * 8 + 8) / 128.0f;
            const f32 v0 = static_cast<f32>(row * 8) / 48.0f;
            const f32 v1 = static_cast<f32>(row * 8 + 8) / 48.0f;
            max_h = std::max(max_h, adv);
            if (out && cell.w) {
                emit_bevel(cell, adv);
            } else if (out && code != 32) {
                out->push_back(
                    GlyphQuad{cx, cy, cx + adv, cy + adv, u0, v0, u1, v1, bitmap8_tex_, false});
            }
            cx += adv + extra_ls;
        }
    }
    finish_line();
    return {max_w, (line_height ? static_cast<f32>(line_height) : max_h) * lines};
}

} // namespace rd::ui
