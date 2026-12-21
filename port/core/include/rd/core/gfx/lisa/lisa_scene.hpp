#pragma once

#include <array>
#include <rd/core/types.hpp>

namespace rd::gfx {

using LisaHandle = PoolHandle<struct LisaObjectTag>;

struct LisaVertex {
    i32 x = 0, y = 0, depth = 0;
};

struct LisaSubmesh {
    LisaHandle object;
    u32 first_vertex, vertex_count, polygon_count;
};

struct LisaViewport {
    i32 left, top, right, bottom; // inclusive pixels
};

enum class LisaLookup { none, transparency, active_shade, shade };

// Resolve sheet and page when drawing. No packet points into a resizable vector.
struct LisaRasterCommand {
    u32 opcode = 0;
    std::array<LisaVertex, 3> vertices{};
    std::array<i32, 6> uv{};
    u32 payload = 0;
    u32 shading_word = 0;
    std::array<u32, 3> vertex_shades{};
    std::array<u32, 2> line_attributes{};
    i32 half_u = 0, half_v = 0, width = 0, height = 0;
    u32 sheet = 0, page_offset = 0, mip = 0;
    i32 expanded_slot = -1;
    LisaLookup lookup = LisaLookup::none;
    i32 bucket = 0;
};

} // namespace rd::gfx
