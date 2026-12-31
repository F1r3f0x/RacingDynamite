#ifndef RD_ENHANCED_PACK_RELOADER_HPP
#define RD_ENHANCED_PACK_RELOADER_HPP

#include <rd/assets/asset_registry.hpp>
#include <rd/assets/intro_clip_source.hpp>
#include <rd/enhanced/audio_override_vfs.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/enhanced/gl_texture_page_store.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>
#include <rd/ui/menu_sfx_player.hpp>
#include <headless_backend.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace rd::enhanced {

struct PackMediaTargets {
    rd::headless::TocCdAudio* cd_audio = nullptr;
    bool allow_music_overrides = true;
    AudioOverrideVfs* sfx_vfs = nullptr;
    rd::ui::MenuSfxPlayer* menu_sfx = nullptr;
    rd::assets::PngSequenceIntroSource* intro_source = nullptr;
};

struct PackCustomContentStore {
    std::vector<rd::assets::CustomTrackBundle> tracks;
    std::vector<rd::assets::CustomCarBundle> cars;
};

struct PackReloadResult {
    bool applied = false;
    bool had_warnings = false;
    std::size_t image_count = 0;
    std::size_t font_count = 0;
    std::size_t music_count = 0;
    std::size_t sfx_count = 0;
    std::size_t video_count = 0;
    std::size_t texture_count = 0;
    std::size_t custom_track_count = 0;
    std::size_t custom_car_count = 0;
    std::vector<std::string> diagnostics;
};

// Atomically loads and stages pack artwork, fonts, audio, intro video, 3D textures, and custom
// track/car bundles, then swaps the complete set into artwork_store, hd_menu, race_renderer,
// ui_renderer, and optional media/texture/custom targets. When keep_previous_on_error is true,
// any pack/asset diagnostic, GL upload error or FreeType load failure aborts the swap and leaves
// the previous set untouched.
PackReloadResult reload_enhanced_packs(const GlApi& gl, const rd::assets::PackOptions& options,
                                       GlArtworkStore& artwork_store,
                                       HdInGameMenuRenderer& hd_menu,
                                       GlRaceRenderer& race_renderer, GlUiRenderer& ui_renderer,
                                       bool keep_previous_on_error,
                                       const PackMediaTargets* media = nullptr,
                                       GlTexturePageStore* texture_store = nullptr,
                                       PackCustomContentStore* custom_out = nullptr);

// Headless-safe media-only pack loader (for --no-gl / unit tests).
PackReloadResult apply_pack_media_overrides(const rd::assets::AssetRegistry& registry,
                                            const PackMediaTargets& media,
                                            PackCustomContentStore* custom_out = nullptr);

} // namespace rd::enhanced

#endif // RD_ENHANCED_PACK_RELOADER_HPP
