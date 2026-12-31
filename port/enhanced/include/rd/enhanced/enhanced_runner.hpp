#ifndef RD_ENHANCED_RUNNER_HPP
#define RD_ENHANCED_RUNNER_HPP

#include <filesystem>
#include <functional>
#include <vector>

namespace rd::headless {
class TcpTransport;
}

namespace rd::ui {
class UiHost;
}

namespace rd::enhanced {

enum class RunPreset {
    enhanced,
    classic_3dfx,
};

struct EnhancedRunOptions {
    RunPreset preset = RunPreset::enhanced;
    std::filesystem::path assets_dir;
    std::filesystem::path tfx_dir;
    std::filesystem::path music_dir;
    std::filesystem::path toc_override;
    std::filesystem::path music_override;
    std::filesystem::path profile_path;
    std::vector<std::filesystem::path> cli_packs;
    std::vector<std::filesystem::path> cli_track_overlays;
    std::filesystem::path ghost_path;
    std::filesystem::path debug_socket;
    bool intro = true;
    bool perf_overlay = false;
    unsigned tick_limit = 0;
    rd::headless::TcpTransport* net = nullptr;
    rd::ui::UiHost* ui_host = nullptr;
    std::function<std::filesystem::path()> default_profile_fn;
};

int run_enhanced_edition(const EnhancedRunOptions& opts);

} // namespace rd::enhanced

#endif // RD_ENHANCED_RUNNER_HPP
