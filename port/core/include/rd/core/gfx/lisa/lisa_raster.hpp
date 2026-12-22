#pragma once

#include <rd/core/gfx/lisa/lisa_packets.h>
#include <rd/core/gfx/lisa/lisa_scene.hpp>
#include <vector>

namespace rd::gfx {

struct LisaRasterContext {
    std::span<u8> framebuffer;
    LisaViewport clip;
    std::span<const u8> lookup{}, active_shade{}, shade{}, transparency{};
};

struct LisaRasterTables : RdRasterState {
    LisaRasterTables() : RdRasterState{} {}
    std::vector<u32> reciprocals;
};

} // namespace rd::gfx
