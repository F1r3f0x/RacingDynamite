#ifndef RD_ENHANCED_TRACK_SEAM_STITCHER_HPP
#define RD_ENHANCED_TRACK_SEAM_STITCHER_HPP

#include <rd/core/context.hpp>
#include <rd/core/types.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace rd::enhanced {

struct StitchTriangle {
    std::array<std::array<f64, 3>, 3> world_pos{}; // 3 world-space vertices (exact winding)
    u32 src_obj_idx = 0;         // parent spatial_object index (sheet + live mesh + frustum group)
    u32 src_uv_byte_offset = 0;  // byte offset of source poly's 6*i32 UVs + u32 page_offset in binding.mesh
    std::array<u8, 3> edge_vi{}; // {a, b, c}: source tri's edge vertex slots a->b and interior slot c (0..2)
    std::array<f32, 3> uv_t{};   // clamped [0, 1] projection of each stitch vertex onto source edge a->b
    i32 bucket_bias = 0;         // -80 if source tri had op==21 or extended_run, else 0
};

struct StitchObjectRange {
    u32 first = 0;
    u32 count = 0;
};

struct StitchBuildStats {
    u32 loop3_tris = 0;
    u32 loop4_tris = 0;
    u32 ribbon_tris = 0;
    u32 total_tris() const noexcept { return loop3_tris + loop4_tris + ribbon_tris; }
};

// Pure geometry-only input struct so unit tests can exercise the stitcher without EngineContext.
struct StitchInputMesh {
    u32 src_obj_idx = 0;
    std::array<i32, 3> position{};
    std::span<const u8> mesh;
    bool adaptive_batches = false;
};

class TrackSeamStitcher {
  public:
    void clear() noexcept;

    // Cache-aware entry point for GlRaceRenderer (read-only over EngineContext).
    // Returns true if rebuilt on this call.
    bool ensure_built(const EngineContext& ctx);

    // Direct build from raw static meshes (used by ensure_built and unit tests).
    void build_from_meshes(std::span<const StitchInputMesh> meshes, u32 spatial_object_count);

    const std::vector<StitchTriangle>& triangles() const noexcept { return tris_; }
    StitchObjectRange range_for_object(u32 obj_idx) const noexcept;
    const StitchBuildStats& stats() const noexcept { return stats_; }

  private:
    struct CacheKey {
        i32 track_index = -1;
        const u8* meshes_ptr = nullptr;
        std::size_t meshes_size = 0;
        std::size_t placement_count = 0;
        const gfx::LisaSpatialObject* spatial_ptr = nullptr;
        std::size_t spatial_size = 0;
        bool adaptive_batches = false;
        u64 content_hash = 0;

        bool operator==(const CacheKey&) const = default;
    };

    CacheKey key_{};
    bool valid_ = false;
    std::vector<StitchTriangle> tris_;
    std::vector<StitchObjectRange> obj_ranges_;
    StitchBuildStats stats_{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_TRACK_SEAM_STITCHER_HPP
