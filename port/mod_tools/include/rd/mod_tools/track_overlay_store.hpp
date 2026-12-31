#ifndef RD_MOD_TOOLS_TRACK_OVERLAY_STORE_HPP
#define RD_MOD_TOOLS_TRACK_OVERLAY_STORE_HPP

#include <rd/mod_tools/editable_track.hpp>
#include <rd/mod_tools/track_compiler.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace rd::mod_tools {

struct TrackOverlayEntry {
    TrackOverlayManifest manifest;
    std::filesystem::path directory;
    bool has_spline_json = false;
};

std::string sanitize_track_id(std::string_view raw);

std::vector<TrackOverlayEntry> list_track_overlays(const std::filesystem::path& profile_dir);

bool save_track_overlay(const std::filesystem::path& profile_dir,
                        const TrackOverlayManifest& manifest,
                        const CompiledTrackBundle& bundle,
                        const std::string* spline_json = nullptr,
                        std::filesystem::path* out_dir = nullptr,
                        std::string* error = nullptr);

bool load_track_overlay_document(const std::filesystem::path& overlay_dir,
                                 EditableTrackDocument& out_doc,
                                 std::string* out_spline_json = nullptr,
                                 std::string* error = nullptr);

bool delete_track_overlay(const std::filesystem::path& profile_dir, const std::string& id,
                          std::string* error = nullptr);

std::size_t delete_track_overlays_by_source(const std::filesystem::path& profile_dir,
                                            std::string_view source_filter = {},
                                            std::vector<std::string>* deleted_ids = nullptr,
                                            std::string* error = nullptr);

bool export_native_track(const std::filesystem::path& target_dir,
                         const std::filesystem::path& retail_data_dir,
                         const CompiledTrackBundle& bundle,
                         std::string* error = nullptr);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_OVERLAY_STORE_HPP
