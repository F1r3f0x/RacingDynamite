#ifndef RD_MOD_TOOLS_TRACK_INSPECTOR_TOOL_HPP
#define RD_MOD_TOOLS_TRACK_INSPECTOR_TOOL_HPP

#include <rd/mod_tools/mod_tool.hpp>

#include <array>
#include <vector>

namespace rd::mod_tools {

class TrackSceneInspectorTool final : public IModTool {
  public:
    std::string_view id() const noexcept override { return "track_scene_inspector"; }
    std::string_view title() const noexcept override { return "Track & Scene Inspector"; }

    void on_track_loaded(const EngineContext& ctx, const TrackStats& stats) override;
    void draw_ui(ModToolContext& ctx) override;

  private:
    void draw_viewport_window(ModToolContext& ctx);
    void draw_inspector_window(ModToolContext& ctx);
    void rebuild_plc_filter(const EngineContext& ctx);

    std::array<char, 64> filter_buf_{};
    bool filter_dirty_ = true;
    std::vector<i32> filtered_indices_;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_INSPECTOR_TOOL_HPP
