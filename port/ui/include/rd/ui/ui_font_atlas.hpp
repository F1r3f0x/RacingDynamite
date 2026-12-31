#ifndef RD_UI_FONT_ATLAS_HPP
#define RD_UI_FONT_ATLAS_HPP

#include <clay.h>

#include <rd/core/types.hpp>
#include <rd/ui/beveled_font.hpp>
#include <rd/ui/gl_api.hpp>
#include <rd/ui/menu_assets.hpp>
#include <rd/ui/ui_font_ids.hpp>

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rd::ui {

// UI strings have normal lowercase. Menu and race strings use the game's accent slots.
// Race panels use rd_font_menu advances and skip missing characters.
enum class TextMode { ui, menu, race };

// Visual size of HD lettering inside the original menu layout and artwork.
inline constexpr f32 kHdMenuFontScale = 0.92f;

struct GlyphQuad {
    f32 x0 = 0.0f;
    f32 y0 = 0.0f;
    f32 x1 = 0.0f;
    f32 y1 = 0.0f;
    f32 u0 = 0.0f;
    f32 v0 = 0.0f;
    f32 u1 = 0.0f;
    f32 v1 = 0.0f;
    GLuint texture = 0;
    bool is_rgba = false;
};

class UiFontAtlas {
  public:
    UiFontAtlas();
    ~UiFontAtlas();

    UiFontAtlas(const UiFontAtlas&) = delete;
    UiFontAtlas& operator=(const UiFontAtlas&) = delete;

    // CPU-only init (FreeType2 + optional retail .LFT metrics; works without GL).
    bool init_cpu(const MenuAssetBundle* assets = nullptr, std::string_view sans_ttf_path = {},
                  std::string_view mono_ttf_path = {}, std::string_view bold_ttf_path = {});
    void set_menu_assets(const MenuAssetBundle* assets);
    void set_dpi_scale(f32 scale) noexcept;
    f32 dpi_scale() const noexcept { return dpi_scale_; }

    // Per-slot pack font overrides for beveled menu/UI fonts (UiFontId 0..8) and
    // in-race HUD fonts (slots 9..11: hud.pos, hud.speed, hud.yellow).
    // Empty ttf_bytes clears the override for id. Returns false on invalid/non-scalable font
    // without disturbing the previous valid override.
    static constexpr std::size_t kHudFontOverrideCount = 3;
    static constexpr std::size_t kTotalFontOverrideCount =
        static_cast<std::size_t>(LftFontSlot::count) + kHudFontOverrideCount;

    struct FontSlotOverride {
        std::span<const u8> ttf_bytes;
        std::optional<BevelStyleOverride> style;
    };
    bool set_beveled_font_override(UiFontId id, std::span<const u8> ttf_bytes,
                                   const BevelStyleOverride* style = nullptr);
    bool set_hud_font_override(i32 hud_slot, std::span<const u8> ttf_bytes,
                               const BevelStyleOverride* style = nullptr);
    bool replace_beveled_font_overrides(std::span<const FontSlotOverride> slots,
                                        std::string* error = nullptr);
    void clear_beveled_font_overrides();
    void set_font_overrides_enabled(bool enabled) noexcept;
    bool has_font_overrides() const noexcept;
    bool has_hud_font_override(i32 hud_slot) const noexcept;
    u64 font_override_generation() const noexcept { return font_override_gen_; }

    // Rasterize a single-line in-race HUD text string using the overridden HUD TTF
    // (hud_slot: 0 = pos, 1 = speed, 2 = yellow) into premultiplied RGBA8 pixels.
    bool render_hud_text_rgba(i32 hud_slot, std::string_view text, i32 target_w, i32 target_h,
                              i32 raster_scale, std::vector<u8>& out_rgba, i32& out_w,
                              i32& out_h) const;

    // Optional GPU atlas initialization & upload.
    bool init_gl(const GlApi& api, std::string* error = nullptr);
    void sync_gpu();
    void shutdown();

    Clay_Dimensions measure_text(UiFontId font_id, u16 font_size, u16 letter_spacing,
                                 u16 line_height, std::string_view text,
                                 TextMode mode = TextMode::ui);

    static Clay_Dimensions clay_measure_text(Clay_StringSlice text, Clay_TextElementConfig* config,
                                             void* user_data);

    void layout_glyphs(UiFontId font_id, u16 font_size, u16 letter_spacing, f32 x, f32 y,
                       std::string_view text, std::vector<GlyphQuad>& out,
                       TextMode mode = TextMode::ui, bool beveled = false);

    bool has_freetype_sans() const noexcept;
    bool has_freetype_mono() const noexcept;
    bool has_lft_fonts() const noexcept { return lft_loaded_; }
    bool has_beveled_fonts() const noexcept;
    u16 menu_font_size(UiFontId id) const noexcept;
    GLuint lft_texture() const noexcept { return lft_tex_; }
    GLuint bevel_texture() const noexcept { return bevel_tex_; }
    GLuint ft_texture() const noexcept { return ft_tex_; }
    GLuint bitmap8_texture() const noexcept { return bitmap8_tex_; }
    u64 ft_atlas_generation() const noexcept { return ft_atlas_gen_; }

  private:
    struct FtState;
    Clay_Dimensions text_run(UiFontId id, u16 size, u16 spacing, u16 line_height, f32 x, f32 y,
                             std::string_view text, TextMode mode, bool beveled,
                             std::vector<GlyphQuad>* output);

    struct BevelCell {
        u16 x = 0, y = 0, w = 0, h = 0;
    };
    struct LftGlyphEntry {
        bool present = false;
        u16 width = 0;
        u16 height = 0;
        BevelCell bevel{};
        f32 u0 = 0.0f;
        f32 v0 = 0.0f;
        f32 u1 = 0.0f;
        f32 v1 = 0.0f;
    };

    struct LftFontEntry {
        bool loaded = false;
        u16 height_ref = 0;
        u16 row_height = 0;
        std::array<LftGlyphEntry, formats::kLftGlyphCount> glyphs{};
        std::array<BevelCell, 95> ascii{}; // UI punctuation and true lowercase in text fields
    };

    struct FtGlyphEntry {
        bool valid = false;
        i32 width = 0;
        i32 height = 0;
        i32 bearing_x = 0;
        i32 bearing_y = 0;
        f32 advance = 0.0f;
        f32 u0 = 0.0f;
        f32 v0 = 0.0f;
        f32 u1 = 0.0f;
        f32 v1 = 0.0f;
    };

    static constexpr i32 kLftAtlasSize = 1024;
    static constexpr i32 kFtAtlasSize = 1024;

    static constexpr i32 kBevelAtlasSize = 2048;
    static constexpr i32 kBevelScale = 6;
    void pack_beveled_fonts();
    void pack_lft_assets(const MenuAssetBundle* assets);
    const FtGlyphEntry* get_or_raster_ft(u8 face_idx, u16 px_size, u32 codepoint, f32& out_ascender,
                                         f32& out_line_h);
    void reset_ft_atlas();

    std::unique_ptr<FtState> ft_;
    const GlApi* gl_ = nullptr;

    // Retail .LFT RGBA8 atlas
    bool lft_loaded_ = false;
    bool lft_dirty_ = false;
    GLuint lft_tex_ = 0;
    std::vector<u8> lft_rgba_;
    std::array<LftFontEntry, static_cast<std::size_t>(LftFontSlot::count)> lft_fonts_{};

    // Generated only when the player requests HD text. Each cell uses the retail advance.
    GLuint bevel_tex_ = 0;
    bool bevel_packed_ = false;
    bool font_overrides_enabled_ = true;
    u64 font_override_gen_ = 1;
    i32 bevel_atlas_size_ = kBevelAtlasSize;
    std::vector<u8> bevel_rgba_;

    // FreeType2 R8 atlas
    bool ft_dirty_ = false;
    u64 ft_atlas_gen_ = 1;
    GLuint ft_tex_ = 0;
    std::vector<u8> ft_r8_;
    i32 ft_pen_x_ = 1;
    i32 ft_pen_y_ = 1;
    i32 ft_row_h_ = 0;
    std::unordered_map<u64, FtGlyphEntry> ft_cache_;

    // Embedded 8x8 R8 zero-failure backup atlas
    GLuint bitmap8_tex_ = 0;
    f32 dpi_scale_ = 1.0f;
};

} // namespace rd::ui

#endif // RD_UI_FONT_ATLAS_HPP
