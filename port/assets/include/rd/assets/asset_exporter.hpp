#ifndef RD_ASSETS_ASSET_EXPORTER_HPP
#define RD_ASSETS_ASSET_EXPORTER_HPP

#include <rd/core/hal/vfs.hpp>

#include <cstddef>
#include <filesystem>
#include <string>

namespace rd::assets {

struct MediaExportOptions {
    bool include_sfx = true;
    bool include_intro_videos = true;
};

struct MediaExportSummary {
    std::size_t sfx_count = 0;
    std::size_t video_clip_count = 0;
    std::size_t video_frame_count = 0;
};

bool export_menu_assets(hal::IFileSystem& files, const std::filesystem::path& out, std::string& error);
bool export_media_assets(hal::IFileSystem& files, const std::filesystem::path& out,
                         std::string& error, const MediaExportOptions& options = {},
                         MediaExportSummary* summary = nullptr);
bool export_texture_assets(hal::IFileSystem& files, const std::filesystem::path& out,
                           std::string& error, std::size_t* exported_pages = nullptr);
bool export_car_assets(hal::IFileSystem& files, const std::filesystem::path& out,
                       std::string& error, std::size_t* exported_cars = nullptr);

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_EXPORTER_HPP
