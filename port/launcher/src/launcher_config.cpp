#include <rd/launcher/launcher_config.hpp>

#include <rd/assets/tfx_patch.hpp>
#include <rd/launcher/validator.hpp>

#include <cerrno>
#include <ctime>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string_view>

#include <fcntl.h>
#include <unistd.h>

namespace rd::launcher {
namespace {

void atomic_write_text(const std::filesystem::path& path, std::string_view text) {
    const auto parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
    std::string temp = path.string() + ".tmp.XXXXXX";
    const int fd = mkstemp(temp.data());
    if (fd < 0) {
        throw std::runtime_error("Cannot create temporary file for " + path.string());
    }
    std::size_t offset = 0;
    while (offset < text.size()) {
        const ssize_t written = write(fd, text.data() + offset, text.size() - offset);
        if (written < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (written == 0) break;
        offset += static_cast<std::size_t>(written);
    }
    const int close_rc = close(fd);
    if (close_rc != 0 || offset != text.size() || rename(temp.c_str(), path.c_str()) != 0) {
        unlink(temp.c_str());
        throw std::runtime_error("Cannot save " + path.string());
    }
}

} // namespace

std::string utc_timestamp_now() {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
    gmtime_r(&now, &utc);
    char buf[32]{};
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc) == 0) {
        return "1970-01-01T00:00:00Z";
    }
    return buf;
}

bool load_launcher_config(const std::filesystem::path& path, LauncherConfig& out,
                          std::string* error) {
    out = LauncherConfig{};
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        return true;
    }
    std::ifstream input(path);
    if (!input) {
        if (error) *error = "Cannot open launcher config: " + path.string();
        return false;
    }
    try {
        const auto doc = nlohmann::json::parse(input);
        if (!doc.is_object()) {
            if (error) *error = "Launcher config must be a JSON object: " + path.string();
            return false;
        }
        LauncherConfig cfg{};
        if (doc.contains("schema_version") && doc["schema_version"].is_number_integer()) {
            cfg.schema_version = doc["schema_version"].get<int>();
        }
        if (doc.contains("assets_dir") && doc["assets_dir"].is_string()) {
            cfg.assets_dir = doc["assets_dir"].get<std::string>();
        }
        if (doc.contains("music_dir") && doc["music_dir"].is_string()) {
            cfg.music_dir = doc["music_dir"].get<std::string>();
        }
        if (doc.contains("toc_path") && doc["toc_path"].is_string()) {
            cfg.toc_path = doc["toc_path"].get<std::string>();
        }
        if (doc.contains("source_kind") && doc["source_kind"].is_string()) {
            cfg.source_kind = doc["source_kind"].get<std::string>();
        }
        if (doc.contains("validated_at") && doc["validated_at"].is_string()) {
            cfg.validated_at = doc["validated_at"].get<std::string>();
        }
        if (doc.contains("data_valid") && doc["data_valid"].is_boolean()) {
            cfg.data_valid = doc["data_valid"].get<bool>();
        }
        if (doc.contains("music_tracks") && doc["music_tracks"].is_number_integer()) {
            cfg.music_tracks = doc["music_tracks"].get<int>();
        }
        if (doc.contains("tfx_dir") && doc["tfx_dir"].is_string()) {
            cfg.tfx_dir = doc["tfx_dir"].get<std::string>();
        }
        if (doc.contains("tfx_valid") && doc["tfx_valid"].is_boolean()) {
            cfg.tfx_valid = doc["tfx_valid"].get<bool>();
        }
        cfg.schema_version = 1;
        out = std::move(cfg);
        return true;
    } catch (const nlohmann::json::exception& e) {
        if (error) *error = std::string("Invalid launcher config JSON: ") + e.what();
        return false;
    }
}

bool save_launcher_config(const std::filesystem::path& path, const LauncherConfig& cfg,
                          std::string* error) {
    try {
        const auto absolute_name = [](const std::filesystem::path& p) {
            return p.empty() ? std::string{} : std::filesystem::absolute(p).string();
        };
        nlohmann::ordered_json doc;
        doc["schema_version"] = 1;
        doc["assets_dir"] = absolute_name(cfg.assets_dir);
        doc["music_dir"] = absolute_name(cfg.music_dir);
        doc["toc_path"] = absolute_name(cfg.toc_path);
        doc["source_kind"] = cfg.source_kind;
        doc["validated_at"] = cfg.validated_at;
        doc["data_valid"] = cfg.data_valid;
        doc["music_tracks"] = cfg.music_tracks;
        doc["tfx_dir"] = absolute_name(cfg.tfx_dir);
        doc["tfx_valid"] = cfg.tfx_valid;
        atomic_write_text(path, doc.dump(2) + "\n");
        return true;
    } catch (const std::exception& e) {
        if (error) *error = e.what();
        return false;
    }
}

LauncherConfig resolve_launch_config(const std::filesystem::path& pref_dir,
                                     const std::filesystem::path& explicit_assets,
                                     const LauncherConfig* saved_cfg,
                                     const std::filesystem::path& dev_fallback) {
    LauncherConfig config;
    ValidationReport report;
    auto select = [&](const std::filesystem::path& root) {
        config.assets_dir = root;
        report = validate_assets(root);
        return report.valid;
    };
    bool used_saved = false;
    if (!explicit_assets.empty()) {
        select(explicit_assets);
    } else if (saved_cfg && !saved_cfg->assets_dir.empty() && select(saved_cfg->assets_dir)) {
        config = *saved_cfg;
        used_saved = true;
    } else if (dev_fallback.empty() || !select(dev_fallback)) {
        select(pref_dir / "assets");
    }
    config.data_valid = report.valid;
    config.music_tracks = report.music_tracks;

    // Resolve optional 3Dfx .TFX directory without probing workspace dev paths.
    auto check_tfx = [](const std::filesystem::path& p) -> std::filesystem::path {
        if (p.empty()) return {};
        const auto rep = rd::assets::validate_tfx_patch(p);
        return rep.valid ? rep.root_dir : std::filesystem::path{};
    };
    std::filesystem::path resolved_tfx;
    if (used_saved && !config.tfx_dir.empty()) {
        resolved_tfx = check_tfx(config.tfx_dir);
    }
    if (resolved_tfx.empty() && report.tfx_patch_valid) {
        resolved_tfx = report.tfx_dir;
    }
    if (resolved_tfx.empty() && !pref_dir.empty()) {
        resolved_tfx = check_tfx(pref_dir / "3dfx");
    }
    config.tfx_dir = resolved_tfx;
    config.tfx_valid = !resolved_tfx.empty();
    // Leave overrides empty for other roots. Both editions watch their
    // assets/toc.json for media insertion unless --music-dir was supplied.
    return config;
}

} // namespace rd::launcher
