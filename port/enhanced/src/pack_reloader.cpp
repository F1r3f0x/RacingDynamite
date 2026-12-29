#include <rd/enhanced/pack_reloader.hpp>

#include <array>

namespace rd::enhanced {

PackReloadResult reload_enhanced_packs(const GlApi& gl, const rd::assets::PackOptions& options,
                                       GlArtworkStore& artwork_store,
                                       HdInGameMenuRenderer& hd_menu,
                                       GlRaceRenderer& race_renderer, GlUiRenderer& ui_renderer,
                                       bool keep_previous_on_error) {
    PackReloadResult result{};
    rd::assets::AssetRegistry next_registry;
    next_registry.load(options);
    result.diagnostics = next_registry.diagnostics();

    if (keep_previous_on_error &&
        (next_registry.failed_pack_count() > 0 || !next_registry.diagnostics().empty())) {
        return result;
    }

    GlArtworkStore staged_store;
    staged_store.init(gl);
    std::size_t image_count = 0;
    for (const auto& spec : rd::assets::menu_images()) {
        if (const auto* image = next_registry.find(spec.id)) {
            if (!staged_store.set(spec.id, image)) {
                result.diagnostics.push_back("GL upload failed for " + spec.id);
                return result;
            }
            ++image_count;
        }
    }

    constexpr std::size_t kFontCount = static_cast<std::size_t>(rd::ui::LftFontSlot::count);
    std::array<rd::ui::UiFontAtlas::FontSlotOverride, kFontCount> font_slots{};
    const auto font_ids = rd::assets::menu_fonts();
    std::size_t font_count = 0;
    for (std::size_t i = 0; i < font_ids.size() && i < kFontCount; ++i) {
        if (const auto* font = next_registry.find_font(font_ids[i])) {
            font_slots[i].ttf_bytes = font->ttf_bytes;
            if (font->bevel_colors) {
                rd::ui::BevelStyleOverride style{};
                style.face = font->bevel_colors->face;
                style.shine = font->bevel_colors->shine;
                style.shade = font->bevel_colors->shade;
                font_slots[i].style = style;
            }
            ++font_count;
        }
    }

    std::string font_err;
    if (!ui_renderer.replace_font_overrides(font_slots, &font_err)) {
        result.diagnostics.push_back(font_err.empty() ? "FreeType font load failed" : font_err);
        return result;
    }

    // Commit atomically: old textures are freed when staged_store goes out of scope.
    artwork_store.swap(staged_store);
    hd_menu.set_artwork_store(&artwork_store);
    race_renderer.set_artwork_store(&artwork_store);

    result.applied = true;
    result.had_warnings = !result.diagnostics.empty();
    result.image_count = image_count;
    result.font_count = font_count;
    return result;
}

} // namespace rd::enhanced
