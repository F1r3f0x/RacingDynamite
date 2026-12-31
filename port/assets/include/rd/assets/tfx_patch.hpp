#ifndef RD_ASSETS_TFX_PATCH_HPP
#define RD_ASSETS_TFX_PATCH_HPP

#include <rd/core/gfx/lisa/lisa_textures.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::assets {

inline constexpr std::size_t kTfxGeneralCount = 6;
inline constexpr std::size_t kTfxTrackCount = 7;
inline constexpr std::size_t kTfxGeneralSheetBytes = 65536u;
inline constexpr std::size_t kTfxTileBytes = 4096u;
inline constexpr std::size_t kTfxMaxFileBytes = 262144u;

struct TfxTrackSpec {
    std::string_view dir_name;
    std::string_view file_name;
    std::size_t min_tiles = 0;
};

inline constexpr std::array<std::string_view, kTfxGeneralCount> kTfxGeneralNames = {
    "DIVSPR.TFX",
    "LIGHT.TFX",
    "SMOKE.TFX",
    "DARKSMOK.TFX",
    "BOOM.TFX",
    "EXSMOKE.TFX",
};

inline constexpr std::array<TfxTrackSpec, kTfxTrackCount> kTfxTrackSpecs = {{
    {"CANADA", "CANADA.TFX", 4},
    {"USA", "USA.TFX", 14},
    {"CARIB", "CARIB.TFX", 20},
    {"BRAZIL", "BRAZIL.TFX", 22},
    {"AUSTRIA", "AUSTRIA.TFX", 7},
    {"ICELAND", "ICELAND.TFX", 8},
    {"JAPAN", "JAPAN.TFX", 3},
}};

struct TfxValidationReport {
    bool valid = false;
    std::filesystem::path root_dir;
    int general_found = 0;
    int tracks_found = 0;
    std::array<std::filesystem::path, kTfxGeneralCount> general_paths{};
    std::array<std::filesystem::path, kTfxTrackCount> track_paths{};
    std::vector<std::string> missing_items;
    std::vector<std::string> invalid_items;
};

TfxValidationReport validate_tfx_patch(const std::filesystem::path& dir);

// Priority:
//   1. explicit_dir (if non-empty, fails closed if invalid)
//   2. saved_tfx_dir
//   3. assets_dir / "3dfx", then assets_dir / "data"
//   4. optional local dev fallbacks (../3DFX, ./3DFX, etc.)
std::filesystem::path discover_tfx_root(const std::filesystem::path& explicit_dir,
                                        const std::filesystem::path& assets_dir,
                                        const std::filesystem::path& saved_tfx_dir = {},
                                        bool include_dev_fallbacks = true);

struct TfxPatchBundle {
    bool loaded = false;
    u64 generation = 0;
    std::filesystem::path source_root;
    std::array<std::vector<u8>, kTfxGeneralCount> general{};
    std::array<std::vector<u8>, kTfxTrackCount> tracks{};

    bool load_from_dir(const std::filesystem::path& dir, std::string* error = nullptr);
    void clear() noexcept;
};

// Mirrors Ign3dfx_CopySubTile64x64 (0x00409CE0) with bounds checking.
bool copy_tfx_subtile_64x64(std::span<u8> dst_tex, i32 dst_tile, std::span<const u8> src_tfx,
                            i32 src_tile) noexcept;

// Mirrors Ign3dfx_ApplyTrackTfxOverlays (0x004149F8..0x00414FC4) for tracks 0..6.
bool apply_track_tfx_overlays(i32 track_id, std::span<u8> track_tex,
                              std::span<const u8> track_tfx) noexcept;

// Non-destructively clones base into out, patching sheet 0 with track_id's .TFX
// sub-tiles and replacing sheets 2..7 with general .TFX sheets. Leaves base,
// sheet 1 (CARS.TEX), and sheet 8 (multiplayer names, if present) untouched.
bool compose_race_tfx_textures(const gfx::LisaTextures& base, i32 track_id,
                               const TfxPatchBundle& bundle, gfx::LisaTextures& out);

// Non-destructively clones TEST.PFM's 29-sheet bank into out, patching CANADA
// page 5 (tiles 0x55..0x58 -> local 5..8) and replacing sheets 23..28 with
// general .TFX sheets. Leaves base, CANADA pages 0..4/6..15, and CARS 16..22 untouched.
bool compose_menu_tfx_textures(const gfx::LisaTextures& base, const TfxPatchBundle& bundle,
                               gfx::LisaTextures& out);

} // namespace rd::assets

#endif // RD_ASSETS_TFX_PATCH_HPP
