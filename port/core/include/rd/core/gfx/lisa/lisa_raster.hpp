#pragma once

#include <rd/core/gfx/lisa/lisa_scene.hpp>
#include <vector>

namespace rd::gfx {

struct LisaRasterContext {
    std::span<u8> framebuffer;
    LisaViewport clip;
    std::span<const u8> lookup{}, active_shade{}, shade{}, transparency{};
};

struct LisaRasterTables {
    i32 width = 0, height = 0;
    std::array<i32, 600> rows{};
    std::vector<u32> reciprocals;
    std::array<i32, 17> perspective_steps{};
    std::array<f32, 17> perspective_reciprocals{};
};

} // namespace rd::gfx
