#include <rd/mod_tools/asset_pack_inspector_tool.hpp>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>

namespace rd::mod_tools {
namespace {

bool contains_ci(std::string_view haystack, std::string_view needle) noexcept {
    if (needle.empty()) return true;
    auto it = std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end(),
                          [](char a, char b) {
                              return std::tolower(static_cast<unsigned char>(a)) ==
                                     std::tolower(static_cast<unsigned char>(b));
                          });
    return it != haystack.end();
}

const char* source_label(assets::PackSource src) noexcept {
    switch (src) {
    case assets::PackSource::app: return "App";
    case assets::PackSource::profile: return "Profile";
    case assets::PackSource::cli: return "CLI";
    }
    return "App";
}

} // namespace

void AssetPackInspectorTool::init(const enhanced::GlApi& gl, const assets::PackOptions& options) {
    shutdown();
    gl_ = &gl;
    options_ = options;
    preview_store_.init(gl);
}

void AssetPackInspectorTool::shutdown() {
    preview_store_.shutdown();
    gl_ = nullptr;
}

void AssetPackInspectorTool::set_pack_options(const assets::PackOptions& options) {
    options_ = options;
}

bool AssetPackInspectorTool::reload(bool keep_previous_on_error) {
    std::vector<std::string> disc_diag;
    auto discovered = assets::discover_packs(options_, &disc_diag);

    assets::AssetRegistry next;
    next.load(options_);

    std::vector<std::string> combined = disc_diag;
    combined.insert(combined.end(), next.diagnostics().begin(), next.diagnostics().end());

    if (keep_previous_on_error && next.failed_pack_count() > 0) {
        discovered_packs_ = std::move(discovered);
        diagnostics_ = std::move(combined);
        last_reload_ok_ = false;
        last_status_ = "Reload failed - kept previous valid packs";
        return false;
    }

    enhanced::GlArtworkStore staged;
    if (gl_) staged.init(*gl_);

    std::size_t img_count = 0;
    for (const auto& spec : assets::menu_images()) {
        if (const auto* image = next.find(spec.id)) {
            if (gl_ && !staged.set(spec.id, image)) {
                combined.push_back("GL preview upload failed for " + spec.id);
                discovered_packs_ = std::move(discovered);
                diagnostics_ = std::move(combined);
                last_reload_ok_ = false;
                last_status_ = "GL upload failed - kept previous valid packs";
                return false;
            }
            ++img_count;
        }
    }

    std::size_t font_count = 0;
    for (const auto id : assets::menu_fonts()) {
        if (next.find_font(id)) ++font_count;
    }

    std::size_t music_count = 0;
    for (const auto id : assets::music_tracks()) {
        if (next.find_music(id)) ++music_count;
    }

    std::size_t sfx_count = 0;
    for (const auto& spec : assets::sfx_samples()) {
        if (next.find_sfx(spec.id)) ++sfx_count;
    }

    std::size_t video_count = 0;
    for (const auto& spec : assets::intro_clips()) {
        if (next.find_intro_video(spec.id)) ++video_count;
    }

    std::size_t texture_count = 0;
    for (const auto& spec : assets::texture_pages()) {
        if (next.find_texture(spec.id)) ++texture_count;
    }
    const std::size_t custom_track_count = next.custom_tracks().size();
    const std::size_t custom_car_count = next.custom_cars().size();

    if (gl_) preview_store_.swap(staged);
    tex_preview_id_.clear();
    tex_preview_error_.clear();
    tex_preview_w_ = tex_preview_h_ = 0;
    registry_ = std::move(next);
    discovered_packs_ = std::move(discovered);
    diagnostics_ = std::move(combined);
    active_image_count_ = img_count;
    active_font_count_ = font_count;
    active_music_count_ = music_count;
    active_sfx_count_ = sfx_count;
    active_video_count_ = video_count;
    active_texture_count_ = texture_count;
    active_custom_track_count_ = custom_track_count;
    active_custom_car_count_ = custom_car_count;
    last_reload_ok_ = true;
    last_status_ = "Loaded " + std::to_string(img_count) + " img, " +
                   std::to_string(font_count) + " font, " +
                   std::to_string(texture_count) + " tex, " +
                   std::to_string(music_count) + " mus, " +
                   std::to_string(sfx_count) + " sfx, " +
                   std::to_string(video_count) + " vid, " +
                   std::to_string(custom_track_count) + " trk, " +
                   std::to_string(custom_car_count) + " car" +
                   (diagnostics_.empty() ? "" : " (warnings)");
    return true;
}

void AssetPackInspectorTool::draw_ui(ModToolContext& /*ctx*/) {
    bool open = visible();
    ImGui::SetNextWindowSize(ImVec2(820.0f, 560.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Asset Pack Inspector", &open)) {
        set_visible(open);
        ImGui::End();
        return;
    }
    set_visible(open);

    if (ImGui::Button("Reload Packs")) {
        reload(true);
    }
    ImGui::SameLine();
    ImGui::Checkbox("Overrides Only", &overrides_only_);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##asset_filter", "Filter asset ID...", filter_buf_.data(),
                             filter_buf_.size());
    ImGui::SameLine();
    const ImVec4 status_col = last_reload_ok_
                                  ? (diagnostics_.empty() ? ImVec4(0.45f, 0.90f, 0.55f, 1.0f)
                                                          : ImVec4(1.0f, 0.80f, 0.30f, 1.0f))
                                  : ImVec4(1.0f, 0.40f, 0.40f, 1.0f);
    ImGui::TextColored(status_col, "%s", last_status_.c_str());

    // 1. Pack Stack
    if (ImGui::CollapsingHeader("Discovered Packs", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (discovered_packs_.empty()) {
            ImGui::TextDisabled("No packs discovered in profile/app packs/ or --pack CLI dirs.");
        } else {
            bool stack_changed = false;
            for (std::size_t idx = 0; idx < discovered_packs_.size(); ++idx) {
                const auto& p = discovered_packs_[idx];
                ImGui::PushID(static_cast<int>(idx));
                if (p.source == assets::PackSource::cli) {
                    bool always_on = true;
                    ImGui::BeginDisabled();
                    ImGui::Checkbox("##cli", &always_on);
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::Text("[%s] %s (%zu overrides)", source_label(p.source), p.name.c_str(),
                                p.override_count);
                } else {
                    auto it = std::find(options_.enabled_packs.begin(), options_.enabled_packs.end(),
                                        p.id);
                    bool enabled = (it != options_.enabled_packs.end());
                    if (ImGui::Checkbox("##en", &enabled)) {
                        if (enabled) {
                            if (it == options_.enabled_packs.end()) {
                                options_.enabled_packs.push_back(p.id);
                            }
                        } else if (it != options_.enabled_packs.end()) {
                            options_.enabled_packs.erase(it);
                        }
                        stack_changed = true;
                    }
                    it = std::find(options_.enabled_packs.begin(), options_.enabled_packs.end(),
                                   p.id);
                    ImGui::SameLine();
                    if (enabled && it != options_.enabled_packs.end()) {
                        const std::size_t pos =
                            static_cast<std::size_t>(it - options_.enabled_packs.begin());
                        ImGui::BeginDisabled(pos == 0);
                        if (ImGui::SmallButton("Up")) {
                            std::swap(options_.enabled_packs[pos - 1], options_.enabled_packs[pos]);
                            stack_changed = true;
                        }
                        ImGui::EndDisabled();
                        ImGui::SameLine();
                        ImGui::BeginDisabled(pos + 1 >= options_.enabled_packs.size());
                        if (ImGui::SmallButton("Dn")) {
                            std::swap(options_.enabled_packs[pos], options_.enabled_packs[pos + 1]);
                            stack_changed = true;
                        }
                        ImGui::EndDisabled();
                        ImGui::SameLine();
                        ImGui::Text("#%zu [%s] %s (%zu overrides)", pos + 1, source_label(p.source),
                                    p.name.c_str(), p.override_count);
                    } else {
                        ImGui::TextDisabled("[%s] %s (%zu overrides)", source_label(p.source),
                                            p.name.c_str(), p.override_count);
                    }
                }
                ImGui::PopID();
            }
            if (stack_changed) {
                reload(false);
            }
        }
    }

    // 2. Diagnostics
    if (!diagnostics_.empty()) {
        const std::string hdr =
            "Diagnostics (" + std::to_string(diagnostics_.size()) + ")###pack_diag";
        if (ImGui::CollapsingHeader(hdr.c_str())) {
            for (const auto& msg : diagnostics_) {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.30f, 1.0f), "- %s", msg.c_str());
            }
        }
    }

    ImGui::Separator();

    // 3. Asset Table (left) + Live Preview (right)
    const std::string_view filter(filter_buf_.data());
    const float avail_w = ImGui::GetContentRegionAvail().x;
    const float left_w = std::max(320.0f, avail_w * 0.58f);

    if (ImGui::BeginChild("##asset_catalog", ImVec2(left_w, 0.0f), true)) {
        constexpr ImGuiTableFlags kFlags =
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_Resizable;
        if (ImGui::BeginTable("##assets_table", 4, kFlags)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Asset ID", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthFixed, 46.0f);
            ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthFixed, 110.0f);
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed, 86.0f);
            ImGui::TableHeadersRow();

            for (const auto& spec : assets::menu_images()) {
                const auto* img = registry_.find(spec.id);
                if (overrides_only_ && !img) continue;
                if (!contains_ci(spec.id, filter)) continue;
                const auto* origin = registry_.find_origin(spec.id);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == spec.id);
                if (ImGui::Selectable(spec.id.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = spec.id;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Image");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.55f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                if (img) ImGui::Text("%dx%d", img->width, img->height);
                else ImGui::TextDisabled("%dx%d", spec.width, spec.height);
            }

            for (const auto fid : assets::menu_fonts()) {
                const std::string id_str(fid);
                const auto* font = registry_.find_font(fid);
                if (overrides_only_ && !font) continue;
                if (!contains_ci(fid, filter)) continue;
                const auto* origin = registry_.find_origin(fid);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == id_str);
                if (ImGui::Selectable(id_str.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = id_str;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Font");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.50f, 0.85f, 1.0f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                if (font) ImGui::Text("%.1f KiB", static_cast<double>(font->ttf_bytes.size()) / 1024.0);
                else ImGui::TextDisabled("default");
            }

            for (const auto mid : assets::music_tracks()) {
                const std::string id_str(mid);
                const auto* mus = registry_.find_music(mid);
                if (overrides_only_ && !mus) continue;
                if (!contains_ci(mid, filter)) continue;
                const auto* origin = registry_.find_origin(mid);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == id_str);
                if (ImGui::Selectable(id_str.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = id_str;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Music");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.95f, 0.78f, 0.35f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                if (mus && mus->sample_rate > 0)
                    ImGui::Text("%.1fs", static_cast<double>(mus->frames) / mus->sample_rate);
                else ImGui::TextDisabled("CD/TOC");
            }

            for (const auto& spec : assets::sfx_samples()) {
                const std::string id_str(spec.id);
                const auto* sfx = registry_.find_sfx(spec.id);
                if (overrides_only_ && !sfx) continue;
                if (!contains_ci(spec.id, filter)) continue;
                const auto* origin = registry_.find_origin(spec.id);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == id_str);
                if (ImGui::Selectable(id_str.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = id_str;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("SFX");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.95f, 0.65f, 0.45f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                if (sfx) ImGui::Text("%d Hz", sfx->sample_rate);
                else ImGui::TextDisabled("retail");
            }

            for (const auto& spec : assets::intro_clips()) {
                const std::string id_str(spec.id);
                const auto* vid = registry_.find_intro_video(spec.id);
                if (overrides_only_ && !vid) continue;
                if (!contains_ci(spec.id, filter)) continue;
                const auto* origin = registry_.find_origin(spec.id);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == id_str);
                if (ImGui::Selectable(id_str.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = id_str;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Video");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.85f, 0.55f, 0.98f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%d fr", spec.frame_count);
            }

            for (const auto& spec : assets::texture_pages()) {
                const std::string id_str(spec.id);
                const auto* tex = registry_.find_texture(spec.id);
                if (overrides_only_ && !tex) continue;
                if (!contains_ci(spec.id, filter)) continue;
                const auto* origin = registry_.find_origin(spec.id);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == id_str);
                if (ImGui::Selectable(id_str.c_str(), sel, ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = id_str;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("3D Tex");
                ImGui::TableSetColumnIndex(2);
                if (origin) ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.85f, 1.0f), "%s", origin->pack_id.c_str());
                else ImGui::TextDisabled("retail fallback");
                ImGui::TableSetColumnIndex(3);
                if (tex && tex->base_width > 0)
                    ImGui::Text("%dx%d", tex->base_width, tex->base_height);
                else if (tex && !tex->patches.empty())
                    ImGui::Text("%zu patch%s", tex->patches.size(), tex->patches.size() == 1 ? "" : "es");
                else ImGui::TextDisabled("256x256");
            }

            for (const auto& trk : registry_.custom_tracks()) {
                const std::string key = "track:" + trk.selector();
                if (!contains_ci(trk.selector(), filter) && !contains_ci(trk.name, filter))
                    continue;
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == key);
                if (ImGui::Selectable(trk.selector().c_str(), sel,
                                      ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = key;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Track");
                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(ImVec4(0.65f, 0.95f, 0.45f, 1.0f), "%s", trk.pack_id.c_str());
                ImGui::TableSetColumnIndex(3);
                ImGui::Text("T%d (%zu)", trk.base_theme, trk.plc_object_count);
            }

            for (const auto& car : registry_.custom_cars()) {
                const std::string key = "car:" + car.selector();
                if (!contains_ci(car.selector(), filter) && !contains_ci(car.name, filter))
                    continue;
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool sel = (selected_asset_id_ == key);
                if (ImGui::Selectable(car.selector().c_str(), sel,
                                      ImGuiSelectableFlags_SpanAllColumns)) {
                    selected_asset_id_ = key;
                }
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted("Car");
                ImGui::TableSetColumnIndex(2);
                ImGui::TextColored(ImVec4(0.95f, 0.65f, 0.95f, 1.0f), "%s", car.pack_id.c_str());
                ImGui::TableSetColumnIndex(3);
                ImGui::Text("Slot %d", car.base_slot);
            }
            ImGui::EndTable();
        }
    }
    ImGui::EndChild();

    ImGui::SameLine();

    if (ImGui::BeginChild("##asset_preview", ImVec2(0.0f, 0.0f), true)) {
        if (selected_asset_id_.empty()) {
            ImGui::TextDisabled("Select an asset ID to inspect details and live RGBA preview.");
        } else {
            ImGui::Text("%s", selected_asset_id_.c_str());
            ImGui::Separator();
            const auto* origin = registry_.find_origin(selected_asset_id_);
            if (const auto* img = registry_.find(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("File: %s", origin->relative_path.c_str());
                ImGui::Text("Decoded Size: %dx%d RGBA8 (%.1f KiB)", img->width, img->height,
                            static_cast<double>(img->pixels.size()) / 1024.0);
                for (const auto& spec : assets::menu_images()) {
                    if (spec.id == selected_asset_id_) {
                        ImGui::Text("Logical Size: %dx%d", spec.width, spec.height);
                        break;
                    }
                }
                if (const GLuint tex = preview_store_.find(selected_asset_id_)) {
                    ImGui::Spacing();
                    const ImVec2 avail = ImGui::GetContentRegionAvail();
                    const float max_w = std::max(64.0f, avail.x - 8.0f);
                    const float max_h = std::max(64.0f, avail.y - 8.0f);
                    const float scale = std::min(max_w / static_cast<float>(img->width),
                                                 max_h / static_cast<float>(img->height));
                    const ImVec2 draw_sz(static_cast<float>(img->width) * scale,
                                         static_cast<float>(img->height) * scale);
                    const ImTextureID tid =
                        static_cast<ImTextureID>(static_cast<std::uintptr_t>(tex));
                    ImGui::Image(tid, draw_sz);
                }
            } else if (const auto* font = registry_.find_font(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("File: %s", origin->relative_path.c_str());
                ImGui::Text("Font Size: %zu bytes (%.1f KiB)", font->ttf_bytes.size(),
                            static_cast<double>(font->ttf_bytes.size()) / 1024.0);
                if (font->bevel_colors) {
                    const auto& b = *font->bevel_colors;
                    auto swatch = [](const char* label, const std::array<std::uint8_t, 3>& rgb) {
                        const ImVec4 c(rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f, 1.0f);
                        ImGui::ColorButton(label, c, ImGuiColorEditFlags_NoTooltip, ImVec2(18, 18));
                        ImGui::SameLine();
                        ImGui::Text("%s (%u, %u, %u)", label, rgb[0], rgb[1], rgb[2]);
                    };
                    ImGui::Spacing();
                    ImGui::TextUnformatted("Custom Bevel Colors:");
                    swatch("Face", b.face);
                    swatch("Shine", b.shine);
                    swatch("Shade", b.shade);
                } else {
                    ImGui::TextDisabled("Bevel Colors: default slot palette");
                }
            } else if (const auto* mus = registry_.find_music(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("File: %s", origin->relative_path.c_str());
                ImGui::Text("Format: %d Hz, %d ch", mus->sample_rate, mus->channels);
                ImGui::Text("Duration: %.2f s (%lld frames)",
                            mus->sample_rate > 0 ? static_cast<double>(mus->frames) / mus->sample_rate
                                                 : 0.0,
                            static_cast<long long>(mus->frames));
            } else if (const auto* sfx = registry_.find_sfx(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("File: %s", origin->relative_path.c_str());
                ImGui::Text("Decoded: %d Hz mono 8-bit (%d samples, %.1f KiB WAV)",
                            sfx->sample_rate, sfx->length,
                            static_cast<double>(sfx->wav_bytes.size()) / 1024.0);
                if (sfx->looped) {
                    ImGui::Text("Loop: %d .. %d", sfx->loop_start,
                                sfx->loop_start + sfx->loop_length);
                } else {
                    ImGui::TextDisabled("Loop: one-shot");
                }
            } else if (const auto* vid = registry_.find_intro_video(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("Directory: %s", origin->relative_path.c_str());
                ImGui::Text("Pattern: %s", vid->pattern.c_str());
                ImGui::Text("Frames: %d @ %.1f fps", vid->frame_count, vid->fps);
            } else if (const auto* tex_ov = registry_.find_texture(selected_asset_id_)) {
                ImGui::Text("Winning Pack: %s", origin ? origin->pack_id.c_str() : "(unknown)");
                if (origin) ImGui::TextWrapped("File: %s", origin->relative_path.c_str());
                if (tex_ov->base_width > 0) {
                    ImGui::Text("Whole Page: %dx%d", tex_ov->base_width, tex_ov->base_height);
                } else {
                    ImGui::TextDisabled("Whole Page: retail 256x256 base");
                }
                ImGui::Text("Filtering: %s | Mipmaps: %s | Aniso: %dx",
                            tex_ov->linear_filter ? "Linear" : "Nearest",
                            tex_ov->mipmaps ? "On" : "Off", tex_ov->anisotropy);
                if (!tex_ov->patches.empty()) {
                    ImGui::Text("Sub-Rect Patches: %zu", tex_ov->patches.size());
                    for (std::size_t i = 0; i < tex_ov->patches.size() && i < 8; ++i) {
                        const auto& p = tex_ov->patches[i];
                        ImGui::BulletText("[%d,%d %dx%d] <- %s (%dx%d)", p.x, p.y, p.w, p.h,
                                          p.relative_path.c_str(), p.width, p.height);
                    }
                }
                if (gl_ && tex_preview_id_ != selected_asset_id_) {
                    if (!tex_preview_id_.empty()) {
                        (void)preview_store_.set(tex_preview_id_, nullptr);
                    }
                    tex_preview_id_ = selected_asset_id_;
                    tex_preview_w_ = 0;
                    tex_preview_h_ = 0;
                    tex_preview_error_.clear();

                    assets::RgbaImage decoded;
                    bool loaded = false;
                    std::string dec_err;
                    if (tex_ov->base_width > 0) {
                        loaded = assets::decode_texture_image(
                            tex_ov->base_pack_root, tex_ov->base_relative_path, decoded, &dec_err);
                    } else if (!tex_ov->patches.empty()) {
                        loaded = assets::decode_texture_image(
                            tex_ov->patches.back().pack_root,
                            tex_ov->patches.back().relative_path, decoded, &dec_err);
                    }
                    if (!loaded) {
                        tex_preview_error_ =
                            dec_err.empty() ? "Preview decode failed." : std::move(dec_err);
                    } else if (!preview_store_.set(selected_asset_id_, &decoded)) {
                        tex_preview_error_ = "GL preview texture upload failed.";
                    } else {
                        tex_preview_w_ = decoded.width;
                        tex_preview_h_ = decoded.height;
                    }
                }
                if (!tex_preview_error_.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "Preview error: %s",
                                       tex_preview_error_.c_str());
                }
                if (const GLuint ptex = preview_store_.find(selected_asset_id_);
                    ptex && tex_preview_w_ > 0 && tex_preview_h_ > 0) {
                    ImGui::Spacing();
                    const ImVec2 avail = ImGui::GetContentRegionAvail();
                    const float max_w = std::max(64.0f, avail.x - 8.0f);
                    const float max_h = std::max(64.0f, avail.y - 8.0f);
                    const float scale = std::min(max_w / static_cast<float>(tex_preview_w_),
                                                 max_h / static_cast<float>(tex_preview_h_));
                    const ImVec2 draw_sz(static_cast<float>(tex_preview_w_) * scale,
                                         static_cast<float>(tex_preview_h_) * scale);
                    ImGui::Image(static_cast<ImTextureID>(static_cast<std::uintptr_t>(ptex)),
                                 draw_sz);
                }
            } else if (selected_asset_id_.starts_with("track:")) {
                const std::string_view sel_key = std::string_view(selected_asset_id_).substr(6);
                if (const auto* trk = registry_.find_custom_track(sel_key)) {
                    ImGui::Text("Pack: %s", trk->pack_id.c_str());
                    ImGui::Text("Display Name: %s", trk->name.c_str());
                    ImGui::Text("Version: %s", trk->version.c_str());
                    const std::string mount_str =
                        trk->mount_slot ? std::to_string(*trk->mount_slot) : std::string("manual");
                    ImGui::Text("Base Theme: %d | Mount Slot: %s", trk->base_theme,
                                mount_str.c_str());
                    ImGui::Text("Objects: %zu | Polygons: %zu | Road Steps: %zu",
                                trk->plc_object_count, trk->polygon_count, trk->road_step_count);
                } else {
                    ImGui::TextDisabled("Custom track no longer active.");
                }
            } else if (selected_asset_id_.starts_with("car:")) {
                const std::string_view sel_key = std::string_view(selected_asset_id_).substr(4);
                if (const auto* car = registry_.find_custom_car(sel_key)) {
                    ImGui::Text("Pack: %s", car->pack_id.c_str());
                    ImGui::Text("Display Name: %s", car->name.c_str());
                    ImGui::Text("Version: %s", car->version.c_str());
                    const std::string mount_str =
                        car->mount_slot ? std::to_string(*car->mount_slot) : std::string("manual");
                    ImGui::Text("Base Slot: %d | Mount Slot: %s", car->base_slot,
                                mount_str.c_str());
                    ImGui::Text("Body Polys: %zu | Wheel Polys: %zu | Menu Preview: %s",
                                car->body_polygons, car->wheel_polygons,
                                !car->menucar_msh_bytes.empty() ? "yes" : "fallback");
                } else {
                    ImGui::TextDisabled("Custom car no longer active.");
                }
            } else {
                ImGui::TextDisabled("Status: retail fallback (no active override)");
                for (const auto& spec : assets::menu_images()) {
                    if (spec.id == selected_asset_id_) {
                        ImGui::Text("Logical Size: %dx%d", spec.width, spec.height);
                        break;
                    }
                }
            }
        }
    }
    ImGui::EndChild();

    ImGui::End();
}

} // namespace rd::mod_tools
