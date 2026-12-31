#ifndef RD_LAUNCHER_CONFIG_HPP
#define RD_LAUNCHER_CONFIG_HPP

#include <filesystem>
#include <string>

namespace rd::launcher {

struct LauncherConfig {
    int schema_version = 1;
    std::filesystem::path assets_dir;
    std::filesystem::path music_dir;
    std::filesystem::path toc_path;
    std::string source_kind;
    std::string validated_at;
    bool data_valid = false;
    int music_tracks = 0;
    std::filesystem::path tfx_dir;
    bool tfx_valid = false;

    bool operator==(const LauncherConfig&) const = default;
};

std::string utc_timestamp_now();

bool load_launcher_config(const std::filesystem::path& path, LauncherConfig& out,
                          std::string* error = nullptr);

bool save_launcher_config(const std::filesystem::path& path, const LauncherConfig& cfg,
                          std::string* error = nullptr);

// Resolve once, independently of whether the setup UI or edition picker runs.
LauncherConfig resolve_launch_config(
    const std::filesystem::path& pref_dir,
    const std::filesystem::path& explicit_assets,
    const LauncherConfig* saved_cfg,
    const std::filesystem::path& dev_fallback = "build/port-assets");

} // namespace rd::launcher

#endif // RD_LAUNCHER_CONFIG_HPP
