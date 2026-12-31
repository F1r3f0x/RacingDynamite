#ifndef RD_LAUNCHER_VALIDATOR_HPP
#define RD_LAUNCHER_VALIDATOR_HPP

#include <rd/core/types.hpp>

#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::launcher {

std::string sha1_bytes(std::span<const u8> data);
bool sha1_file(const std::filesystem::path& path, std::string& hex_out,
               std::string* error = nullptr);
std::optional<std::string_view> lookup_known_hash(std::string_view sha1_hex);

struct ValidationReport {
    bool valid = false;
    bool data_dir_exists = false;
    std::filesystem::path data_dir;
    std::filesystem::path music_dir;
    std::filesystem::path toc_path;
    int tracks_found = 0;
    int music_tracks = 0;
    bool toc_valid = false;
    bool tfx_patch_valid = false;
    std::filesystem::path tfx_dir;
    int tfx_general_found = 0;
    int tfx_tracks_found = 0;
    std::vector<std::string> missing_items;
    std::vector<std::string> notes;
};

ValidationReport validate_assets(const std::filesystem::path& assets_root);

} // namespace rd::launcher

#endif // RD_LAUNCHER_VALIDATOR_HPP
