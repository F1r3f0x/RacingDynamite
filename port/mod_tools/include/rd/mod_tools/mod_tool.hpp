#ifndef RD_MOD_TOOLS_MOD_TOOL_HPP
#define RD_MOD_TOOLS_MOD_TOOL_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/perf_stats.hpp>
#include <rd/mod_tools/offscreen_viewport.hpp>
#include <rd/mod_tools/track_diagnostics.hpp>

#include <memory>
#include <string_view>
#include <vector>

namespace rd::mod_tools {

struct ModToolContext {
    EngineContext* engine_ctx = nullptr;
    const TrackStats* stats = nullptr;
    FreeFlyCamera* camera = nullptr;
    enhanced::EnhancedConfig* config = nullptr;
    const enhanced::RaceRenderStats* render_stats = nullptr;
    OffscreenViewport* viewport = nullptr;
    bool* classic_preview = nullptr;
    bool* show_hud = nullptr;
    bool* sim_paused = nullptr;
    bool* step_one_tick = nullptr;
    i32* requested_track = nullptr;
    i32* selected_placement = nullptr;
    bool* viewport_hovered = nullptr;
    bool* viewport_focused = nullptr;
    i32* desired_vp_w = nullptr;
    i32* desired_vp_h = nullptr;
    f32 dt_seconds = 1.0f / 60.0f;
};

class IModTool {
  public:
    virtual ~IModTool() = default;

    virtual std::string_view id() const noexcept = 0;
    virtual std::string_view title() const noexcept = 0;

    bool visible() const noexcept { return visible_; }
    void set_visible(bool v) noexcept { visible_ = v; }

    virtual void on_track_loaded(const EngineContext& ctx, const TrackStats& stats) {
        (void)ctx;
        (void)stats;
    }
    virtual void draw_ui(ModToolContext& ctx) = 0;

  private:
    bool visible_ = true;
};

class ModToolRegistry {
  public:
    void add(std::unique_ptr<IModTool> tool);
    const std::vector<std::unique_ptr<IModTool>>& tools() const noexcept { return tools_; }
    void notify_track_loaded(const EngineContext& ctx, const TrackStats& stats);
    void draw_all(ModToolContext& ctx);

  private:
    std::vector<std::unique_ptr<IModTool>> tools_;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_MOD_TOOL_HPP
