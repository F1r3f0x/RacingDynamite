#ifndef RD_LAUNCHER_UI_HPP
#define RD_LAUNCHER_UI_HPP

#include <rd/launcher/launcher_config.hpp>

#include <filesystem>

namespace rd::ui {
class UiHost;
}

namespace rd::launcher {

struct LauncherUiResult {
    bool ready = false;
    LauncherConfig config;
};

LauncherUiResult run_launcher_ui(rd::ui::UiHost& host,
                                 const std::filesystem::path& pref_dir,
                                 const std::filesystem::path& initial_assets_dir,
                                 const LauncherConfig* existing_config = nullptr);

} // namespace rd::launcher

#endif // RD_LAUNCHER_UI_HPP
