#ifndef RD_ASSETS_ASSET_EXPORTER_HPP
#define RD_ASSETS_ASSET_EXPORTER_HPP

#include <rd/core/hal/vfs.hpp>

#include <filesystem>
#include <string>

namespace rd::assets {

bool export_menu_assets(hal::IFileSystem& files, const std::filesystem::path& out, std::string& error);

} // namespace rd::assets

#endif // RD_ASSETS_ASSET_EXPORTER_HPP
