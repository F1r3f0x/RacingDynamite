#ifndef RD_ENHANCED_PACK_RELOADER_HPP
#define RD_ENHANCED_PACK_RELOADER_HPP

#include <rd/assets/asset_registry.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/enhanced/gl_artwork_store.hpp>
#include <rd/enhanced/gl_race_renderer.hpp>
#include <rd/enhanced/gl_ui_renderer.hpp>
#include <rd/enhanced/hd_in_game_menu_renderer.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace rd::enhanced {

struct PackReloadResult {
    bool applied = false;
    bool had_warnings = false;
    std::size_t image_count = 0;
    std::size_t font_count = 0;
    std::vector<std::string> diagnostics;
};

// Atomically loads and stages pack artwork and fonts into temporary GL/FreeType objects,
// then swaps the complete set into artwork_store, hd_menu, race_renderer and ui_renderer.
// When keep_previous_on_error is true, any pack/asset diagnostic, GL upload error or FreeType
// load failure aborts the swap and leaves the previous active set untouched.
PackReloadResult reload_enhanced_packs(const GlApi& gl, const rd::assets::PackOptions& options,
                                       GlArtworkStore& artwork_store,
                                       HdInGameMenuRenderer& hd_menu,
                                       GlRaceRenderer& race_renderer, GlUiRenderer& ui_renderer,
                                       bool keep_previous_on_error);

} // namespace rd::enhanced

#endif // RD_ENHANCED_PACK_RELOADER_HPP
