#include <rd/enhanced/pack_reloader.hpp>

#include <array>

namespace rd::enhanced {

PackReloadResult apply_pack_media_overrides(const rd::assets::AssetRegistry& registry,
                                            const PackMediaTargets& media,
                                            PackCustomContentStore* custom_out) {
    PackReloadResult result{};
    result.diagnostics = registry.diagnostics();

    if (media.cd_audio && media.allow_music_overrides) {
        media.cd_audio->clear_track_overrides();
        const auto tracks = rd::assets::music_tracks();
        for (std::size_t i = 0; i < tracks.size(); ++i) {
            if (const auto* m = registry.find_music(tracks[i])) {
                if (!m->pack_root.empty() && !m->relative_path.empty()) {
                    media.cd_audio->set_track_override(static_cast<i32>(i + 2), m->pack_root,
                                                       m->relative_path);
                } else {
                    media.cd_audio->set_track_override(static_cast<i32>(i + 2), m->file_path);
                }
                ++result.music_count;
            }
        }
        (void)media.cd_audio->probe_media();
    } else {
        for (const auto id : rd::assets::music_tracks()) {
            if (registry.find_music(id)) ++result.music_count;
        }
    }

    if (media.sfx_vfs) {
        media.sfx_vfs->clear_overrides();
        for (const auto& spec : rd::assets::sfx_samples()) {
            if (const auto* s = registry.find_sfx(spec.id)) {
                media.sfx_vfs->set_override(spec.retail_dir, spec.retail_file, s->wav_bytes);
                ++result.sfx_count;
            }
        }
        if (media.menu_sfx) (void)media.menu_sfx->load(*media.sfx_vfs);
    } else {
        for (const auto& spec : rd::assets::sfx_samples()) {
            if (registry.find_sfx(spec.id)) ++result.sfx_count;
        }
    }

    if (media.intro_source) {
        media.intro_source->configure_from_registry(registry);
    }
    for (const auto& spec : rd::assets::intro_clips()) {
        if (registry.find_intro_video(spec.id)) ++result.video_count;
    }

    if (custom_out) {
        const auto trks = registry.custom_tracks();
        const auto cars = registry.custom_cars();
        custom_out->tracks.assign(trks.begin(), trks.end());
        custom_out->cars.assign(cars.begin(), cars.end());
    }
    result.custom_track_count = registry.custom_tracks().size();
    result.custom_car_count = registry.custom_cars().size();
    result.applied = true;
    result.had_warnings = !result.diagnostics.empty();
    return result;
}

PackReloadResult reload_enhanced_packs(const GlApi& gl, const rd::assets::PackOptions& options,
                                       GlArtworkStore& artwork_store,
                                       HdInGameMenuRenderer& hd_menu,
                                       GlRaceRenderer& race_renderer, GlUiRenderer& ui_renderer,
                                       bool keep_previous_on_error,
                                       const PackMediaTargets* media,
                                       GlTexturePageStore* texture_store,
                                       PackCustomContentStore* custom_out) {
    PackReloadResult result{};
    rd::assets::AssetRegistry next_registry;
    next_registry.load(options);
    result.diagnostics = next_registry.diagnostics();

    if (keep_previous_on_error && next_registry.failed_pack_count() > 0) {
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

    constexpr std::size_t kFontCount = rd::ui::UiFontAtlas::kTotalFontOverrideCount;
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

    GlTexturePageStore staged_textures;
    std::size_t texture_count = 0;
    if (texture_store) {
        staged_textures.init(gl);
        staged_textures.stage_from_registry(next_registry, result.diagnostics);
        texture_count = staged_textures.active_page_count();
    } else {
        for (const auto& spec : rd::assets::texture_pages()) {
            if (next_registry.find_texture(spec.id)) ++texture_count;
        }
    }

    // Commit atomically: old textures are freed when staged_store goes out of scope.
    artwork_store.swap(staged_store);
    hd_menu.set_artwork_store(&artwork_store);
    race_renderer.set_artwork_store(&artwork_store);
    if (texture_store) {
        texture_store->swap(staged_textures);
        hd_menu.set_texture_store(texture_store);
        race_renderer.set_texture_store(texture_store);
    }

    if (media) {
        const auto media_res = apply_pack_media_overrides(next_registry, *media);
        result.music_count = media_res.music_count;
        result.sfx_count = media_res.sfx_count;
        result.video_count = media_res.video_count;
    } else {
        for (const auto id : rd::assets::music_tracks()) {
            if (next_registry.find_music(id)) ++result.music_count;
        }
        for (const auto& spec : rd::assets::sfx_samples()) {
            if (next_registry.find_sfx(spec.id)) ++result.sfx_count;
        }
        for (const auto& spec : rd::assets::intro_clips()) {
            if (next_registry.find_intro_video(spec.id)) ++result.video_count;
        }
    }

    if (custom_out) {
        const auto trks = next_registry.custom_tracks();
        const auto cars = next_registry.custom_cars();
        custom_out->tracks.assign(trks.begin(), trks.end());
        custom_out->cars.assign(cars.begin(), cars.end());
    }

    result.applied = true;
    result.had_warnings = !result.diagnostics.empty();
    result.image_count = image_count;
    result.font_count = font_count;
    result.texture_count = texture_count;
    result.custom_track_count = next_registry.custom_tracks().size();
    result.custom_car_count = next_registry.custom_cars().size();
    return result;
}

} // namespace rd::enhanced
