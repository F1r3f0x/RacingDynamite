#include <rd/mod_tools/track_overlay_store.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <unistd.h>

namespace rd::mod_tools {
namespace {

bool write_binary_file(const std::filesystem::path& path, std::span<const u8> data,
                       std::string* error) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (error) *error = "Cannot open for write: " + path.string();
        return false;
    }
    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }
    out.flush();
    if (!out) {
        if (error) *error = "Write failed: " + path.string();
        return false;
    }
    return true;
}

bool read_binary_file(const std::filesystem::path& path, std::vector<u8>& out,
                      std::string* error) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        if (error) *error = "Cannot open for read: " + path.string();
        return false;
    }
    const auto sz = in.tellg();
    if (sz < 0) {
        if (error) *error = "Cannot measure file: " + path.string();
        return false;
    }
    out.resize(static_cast<std::size_t>(sz));
    in.seekg(0, std::ios::beg);
    if (!out.empty() && !in.read(reinterpret_cast<char*>(out.data()), sz)) {
        if (error) *error = "Read failed: " + path.string();
        return false;
    }
    return true;
}

bool write_text_file(const std::filesystem::path& path, const std::string& text,
                     std::string* error) {
    return write_binary_file(
        path,
        std::span<const u8>(reinterpret_cast<const u8*>(text.data()), text.size()),
        error);
}

bool is_inside_dir(const std::filesystem::path& target, const std::filesystem::path& root) {
    if (root.empty()) return true;
    std::error_code ec;
    const auto abs_target = std::filesystem::weakly_canonical(target, ec);
    if (ec) return true;
    ec.clear();
    const auto abs_root = std::filesystem::weakly_canonical(root, ec);
    if (ec) return true;
    const auto rel = std::filesystem::relative(abs_target, abs_root, ec);
    if (ec) return true;
    return rel.empty() || *rel.begin() != "..";
}

bool load_manifest_file(const std::filesystem::path& path, TrackOverlayManifest& out) {
    std::ifstream in(path);
    if (!in) return false;
    try {
        const auto j = nlohmann::json::parse(in);
        if (!j.is_object()) return false;
        TrackOverlayManifest m{};
        m.schema_version = j.value("schema_version", 1);
        m.id = j.value("id", "");
        m.display_name = j.value("display_name", m.id);
        m.base_track = j.value("base_track", 0);
        m.source = j.value("source", "retail_override");
        if (m.id.empty() || m.id != sanitize_track_id(m.id) || m.base_track < 0 || m.base_track >= 7) {
            return false;
        }
        out = std::move(m);
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

std::string sanitize_track_id(std::string_view raw) {
    std::string out;
    out.reserve(raw.size());
    for (char ch : raw) {
        const unsigned char u = static_cast<unsigned char>(ch);
        if (std::isalnum(u) || ch == '_' || ch == '-') {
            out.push_back(static_cast<char>(std::tolower(u)));
        } else if (ch == ' ' || ch == '.') {
            if (!out.empty() && out.back() != '_') out.push_back('_');
        }
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    if (out.empty()) out = "custom_track";
    return out;
}

std::vector<TrackOverlayEntry> list_track_overlays(const std::filesystem::path& profile_dir) {
    std::vector<TrackOverlayEntry> out;
    if (profile_dir.empty()) return out;
    const auto tracks_root = profile_dir / "tracks";
    std::error_code ec;
    if (!std::filesystem::is_directory(tracks_root, ec)) return out;
    for (const auto& entry : std::filesystem::directory_iterator(tracks_root, ec)) {
        if (!entry.is_directory()) continue;
        const auto manifest_path = entry.path() / "track.json";
        TrackOverlayManifest m{};
        if (!load_manifest_file(manifest_path, m)) continue;
        std::error_code sec;
        const bool has_spline = std::filesystem::is_regular_file(entry.path() / "spline.json", sec);
        out.push_back({std::move(m), entry.path(), has_spline});
    }
    std::sort(out.begin(), out.end(), [](const TrackOverlayEntry& a, const TrackOverlayEntry& b) {
        return a.manifest.id < b.manifest.id;
    });
    return out;
}

bool save_track_overlay(const std::filesystem::path& profile_dir,
                        const TrackOverlayManifest& manifest,
                        const CompiledTrackBundle& bundle,
                        const std::string* spline_json,
                        std::filesystem::path* out_dir,
                        std::string* error) {
    if (profile_dir.empty()) {
        if (error) *error = "Profile directory is empty";
        return false;
    }
    if (manifest.base_track < 0 || manifest.base_track >= 7) {
        if (error) *error = "Invalid base track index";
        return false;
    }
    const std::string id = sanitize_track_id(manifest.id.empty() ? manifest.display_name : manifest.id);
    const std::string base(kRetailTrackBaseNames[static_cast<std::size_t>(manifest.base_track)]);

    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path tracks_root = profile_dir / "tracks";
    fs::create_directories(tracks_root, ec);
    if (ec) {
        if (error) *error = "Cannot create tracks dir: " + ec.message();
        return false;
    }
    const fs::path target = tracks_root / id;
    const fs::path staging = tracks_root / (".tmp-" + id + "-" + std::to_string(getpid()));
    fs::remove_all(staging, ec);
    ec.clear();
    fs::create_directory(staging, ec);
    if (ec) {
        if (error) *error = "Cannot create staging dir: " + ec.message();
        return false;
    }

    auto cleanup = [&] {
        std::error_code rm_ec;
        fs::remove_all(staging, rm_ec);
    };

    nlohmann::ordered_json j;
    j["schema_version"] = 1;
    j["id"] = id;
    j["display_name"] = manifest.display_name.empty() ? id : manifest.display_name;
    j["base_track"] = manifest.base_track;
    j["base_name"] = base;
    j["source"] = manifest.source.empty() ? "retail_override" : manifest.source;

    if (!write_text_file(staging / "track.json", j.dump(2) + "\n", error) ||
        !write_binary_file(staging / (base + ".PLC"), bundle.plc_bytes, error) ||
        !write_binary_file(staging / (base + ".MSH"), bundle.msh_bytes, error) ||
        !write_binary_file(staging / (base + ".SRF"), bundle.srf_bytes, error) ||
        !write_binary_file(staging / (base + ".TRI"), bundle.tri_bytes, error) ||
        !write_binary_file(staging / (base + ".POS"), bundle.pos_bytes, error)) {
        cleanup();
        return false;
    }
    if (spline_json && !spline_json->empty()) {
        if (!write_text_file(staging / "spline.json", *spline_json, error)) {
            cleanup();
            return false;
        }
    }

    const fs::path backup = tracks_root / (".bak-" + id + "-" + std::to_string(getpid()));
    fs::remove_all(backup, ec);
    ec.clear();
    const bool had_old = fs::exists(target, ec);
    if (had_old) {
        fs::rename(target, backup, ec);
        if (ec) {
            cleanup();
            if (error) *error = "Cannot replace existing overlay: " + ec.message();
            return false;
        }
    }
    fs::rename(staging, target, ec);
    if (ec) {
        std::error_code restore_ec;
        if (had_old) fs::rename(backup, target, restore_ec);
        cleanup();
        if (error) *error = "Cannot commit track overlay: " + ec.message();
        return false;
    }
    if (had_old) {
        std::error_code rm_ec;
        fs::remove_all(backup, rm_ec);
    }
    if (out_dir) *out_dir = target;
    return true;
}

bool load_track_overlay_document(const std::filesystem::path& overlay_dir,
                                 EditableTrackDocument& out_doc,
                                 std::string* out_spline_json,
                                 std::string* error) {
    TrackOverlayManifest manifest{};
    if (!load_manifest_file(overlay_dir / "track.json", manifest)) {
        if (error) *error = "Invalid track.json in " + overlay_dir.string();
        return false;
    }
    const std::string base(kRetailTrackBaseNames[static_cast<std::size_t>(manifest.base_track)]);
    std::vector<u8> plc, msh, tri, pos;
    if (!read_binary_file(overlay_dir / (base + ".PLC"), plc, error) ||
        !read_binary_file(overlay_dir / (base + ".MSH"), msh, error) ||
        !read_binary_file(overlay_dir / (base + ".TRI"), tri, error) ||
        !read_binary_file(overlay_dir / (base + ".POS"), pos, error)) {
        return false;
    }
    if (!out_doc.load_from_raw_bytes(manifest.base_track, plc, msh, tri, pos, error)) {
        return false;
    }
    out_doc.manifest = std::move(manifest);
    if (out_spline_json) {
        out_spline_json->clear();
        std::ifstream sf(overlay_dir / "spline.json");
        if (sf) {
            out_spline_json->assign(std::istreambuf_iterator<char>(sf),
                                    std::istreambuf_iterator<char>());
        }
    }
    return true;
}

bool delete_track_overlay(const std::filesystem::path& profile_dir, const std::string& id,
                          std::string* error) {
    if (profile_dir.empty() || id.empty()) {
        if (error) *error = "Invalid overlay id";
        return false;
    }
    const std::string safe = sanitize_track_id(id);
    std::error_code ec;
    const auto target = profile_dir / "tracks" / safe;
    if (!std::filesystem::exists(target, ec)) return true;
    std::filesystem::remove_all(target, ec);
    if (ec) {
        if (error) *error = "Cannot delete track overlay: " + ec.message();
        return false;
    }
    return true;
}

std::size_t delete_track_overlays_by_source(const std::filesystem::path& profile_dir,
                                            std::string_view source_filter,
                                            std::vector<std::string>* deleted_ids,
                                            std::string* error) {
    if (deleted_ids) deleted_ids->clear();
    if (profile_dir.empty()) return 0;
    const auto entries = list_track_overlays(profile_dir);
    std::size_t removed = 0;
    for (const auto& entry : entries) {
        if (!source_filter.empty() && entry.manifest.source != source_filter) continue;
        if (delete_track_overlay(profile_dir, entry.manifest.id, error)) {
            ++removed;
            if (deleted_ids) deleted_ids->push_back(entry.manifest.id);
        }
    }
    return removed;
}

bool export_native_track(const std::filesystem::path& target_dir,
                         const std::filesystem::path& retail_data_dir,
                         const CompiledTrackBundle& bundle,
                         std::string* error) {
    if (target_dir.empty()) {
        if (error) *error = "Export directory is empty";
        return false;
    }
    if (is_inside_dir(target_dir, retail_data_dir)) {
        if (error) *error = "Refusing to export inside the read-only retail data directory";
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(target_dir, ec);
    if (ec) {
        if (error) *error = "Cannot create export directory: " + ec.message();
        return false;
    }
    const std::string base = bundle.base_name;
    return write_binary_file(target_dir / (base + ".PLC"), bundle.plc_bytes, error) &&
           write_binary_file(target_dir / (base + ".MSH"), bundle.msh_bytes, error) &&
           write_binary_file(target_dir / (base + ".SRF"), bundle.srf_bytes, error) &&
           write_binary_file(target_dir / (base + ".TRI"), bundle.tri_bytes, error) &&
           write_binary_file(target_dir / (base + ".POS"), bundle.pos_bytes, error);
}

} // namespace rd::mod_tools
