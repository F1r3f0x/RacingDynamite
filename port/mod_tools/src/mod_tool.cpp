#include <rd/mod_tools/mod_tool.hpp>

namespace rd::mod_tools {

void ModToolRegistry::add(std::unique_ptr<IModTool> tool) {
    if (tool) tools_.push_back(std::move(tool));
}

void ModToolRegistry::notify_track_loaded(const EngineContext& ctx, const TrackStats& stats) {
    for (auto& t : tools_) {
        t->on_track_loaded(ctx, stats);
    }
}

void ModToolRegistry::draw_all(ModToolContext& ctx) {
    for (auto& t : tools_) {
        if (t->visible()) {
            t->draw_ui(ctx);
        }
    }
}

} // namespace rd::mod_tools
