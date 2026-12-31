#ifndef RD_UI_GLIDE_MATERIALS_HPP
#define RD_UI_GLIDE_MATERIALS_HPP

#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <span>

namespace rd::ui {

enum class GlideBlendKind : u8 {
    none = 0,
    opaque = 1,
    cutout = 2,
    translucent = 3,
    additive = 4,
    darken = 5,
};

struct GlideMaterial {
    GlideBlendKind kind = GlideBlendKind::opaque;
    u8 alpha = 0xFFu;
};

// Exact packed ARGB8 constants from Ign_3dfx.exe @ 0x00450940 (rain streaks).
inline constexpr i32 kGlideRainTopArgb = static_cast<i32>(0x800000FFu);
inline constexpr i32 kGlideRainBottomArgb = static_cast<i32>(0x80FFFFFFu);

// Extracted byte-for-byte from Ign_3dfx.exe (.data):
extern const std::array<std::array<u16, 16>, 8> kGlideRaceSpriteBlend;   // VA 0x004843A8 (256 B)
extern const std::array<std::array<u16, 256>, 7> kGlideRaceTrackBlend;  // VA 0x004844A8 (3584 B)
extern const std::array<std::array<u16, 16>, 8> kGlideMenuSpriteBlend;   // VA 0x0048ACD8 (256 B)
extern const std::array<u16, 256> kGlideMenuTrackBlend;                 // VA 0x0048ADD8 (512 B)

// Mirrors Ign3dfx_ClassifyTile64x64 (0x00417590).
i32 classify_glide_tile_64x64(i32 u_px, i32 v_px, i32 page) noexcept;

// Mirrors Ign3dfx_ClassifyDivsprTile42x42 (0x0042C000).
i32 classify_glide_divspr_42x42(i32 u_px, i32 v_px, i32 page = 0) noexcept;

// Mirrors Ign3dfx_RemapTrackPolyOpcode (0x00417246), including Japan tile 0x20 neon glow.
GlideMaterial classify_glide_race_triangle(i32 track_id, i32 sheet_id, u8 orig_op,
                                           i32 u0_fp8, i32 v0_fp8,
                                           i32 u1_fp8, i32 v1_fp8,
                                           i32 u2_fp8, i32 v2_fp8,
                                           i32 page_offset) noexcept;

// Mirrors Ign3dfx_ClassifyParticleBillboard (0x0042BCE0 / 0x0042C0B5).
GlideMaterial classify_glide_race_billboard(i32 sheet_id, i32 u_px, i32 v_px) noexcept;

// Mirrors Ign3dfx_ClassifyMenuPfmTriangle (0x004490E2).
GlideMaterial classify_glide_menu_triangle(i32 page_index, i32 u_fp8, i32 v_fp8,
                                           u8 orig_op, u8 orig_table) noexcept;

// Mirrors Ign3dfx_ClassifyMenuPfmQuad (0x00449296).
GlideMaterial classify_glide_menu_quad(i32 sheet_index, i32 u_fp8, i32 v_fp8) noexcept;

constexpr i32 pack_glide_argb(u8 a, u8 r, u8 g, u8 b) noexcept {
    return static_cast<i32>((static_cast<u32>(a) << 24) |
                            (static_cast<u32>(r) << 16) |
                            (static_cast<u32>(g) << 8) |
                            static_cast<u32>(b));
}

// Mirrors Ign3dfx_DispatchPackets case 0x14 (translucent shadow triangle).
bool glide_shadow_translucent_color(u8 shade, const hal::Palette256& pal, i32& out_argb) noexcept;

// Mirrors Ign3dfx_DispatchPackets case 0x1C (additive glowing Time-Trial ghost car).
bool glide_ghost_additive_color(u8 shade, const hal::Palette256& pal, i32& out_argb) noexcept;

// Mirrors Ign3dfx_DispatchPackets case 0x1D (multiplicative-darken skidmarks/shadows).
bool glide_skid_darken_color(u8 shade, i32& out_argb) noexcept;

// Mirrors Ign3dfx_DispatchPackets case 0x02 (50% translucent point).
i32 glide_point_translucent_color(u8 idx, std::span<const u8> shd,
                                  const hal::Palette256& pal) noexcept;

} // namespace rd::ui

#endif // RD_UI_GLIDE_MATERIALS_HPP
