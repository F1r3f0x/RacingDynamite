#pragma once

#include <array>
#include <rd/core/gfx/lisa/lisa_raster.hpp>
#include <rd/core/gfx/lisa/lisa_textures.hpp>
#include <rd/core/types.hpp>
#include <vector>

namespace rd::gfx {

struct LisaCamera {
    std::array<f64, 3> position{}, rotation{};
    f64 zoom = 1;
    std::array<i32, 9> render_pass_options{1, 1, 1, 1, 1, 1, 1, 1, 1};
    i32 transformed_vertex_count = 0, visible_object_count = 0, candidate_count = 0;
    i32 depth_command_count = 0, secondary_command_count = 0;
    std::array<i32, 3> target_position{};
    i32 target_roll = 0;
    i32 projection_scale_x = 253, projection_scale_y = 207, depth_bias = 44;
    std::array<i32, 4> settings{1, 1, 1, 10};
    i32 screen_center_x = 160, screen_center_y = 100, projection_mode = 0;
};

struct LisaObjectDescriptor {
    LisaHandle object{};
    std::array<i32, 3> position{}, parameter{};
    i32 runtime_state = 0;
};

// Borrowed streams must outlive their scene. Keep polygon payloads in their
// original variable-stride layout, including procedural meshes.
struct LisaMeshBinding {
    std::span<const u8> mesh{};
    u32 texture_sheet = 0;
    u16 option_a = 0, option_b = 0, radius = 0, option_c = 0;
};

struct LisaSpatialObject {
    LisaHandle self{}, spatial_link{};
    LisaMeshBinding binding{};
    std::array<i32, 3> position{};
    std::array<u16, 3> parameter{};
    bool released = false;
    bool linked = false; // Detached objects retain their old spatial_link.
    bool in_grid = false; // False when render-only objects skip cells_.
};

struct LisaSystem {
    LisaCamera camera{};
    LisaTextures textures{};
    std::vector<f32> sine;
    std::vector<LisaSpatialObject> spatial_objects;
    std::vector<LisaHandle> free_object_slots, visible_objects;
    i32 visibility_region = 0;
    // Raster bounds in 24.8 fixed point.
    i32 raster_clip_left_fixed = 0, raster_clip_right_bound = 0;
    i32 raster_clip_top_bound = 0, raster_clip_bottom_bound = 0;
    std::array<f32, 9> camera_matrix{};

    std::vector<LisaVertex> vertices;
    std::vector<LisaSubmesh> visible_submeshes;
    std::vector<LisaRasterCommand> raster_packet_storage;
    std::vector<u32> draw_commands; // indices into raster_packet_storage

    bool init_rasterizer_tables(i32 width, i32 height, i32 mode = 0);
    bool init_rasterizer_bridge(i32 width, i32 height, i32 mode = 0);
    // Scene submission follows draw_commands. HUD packets use their supplied order.
    bool execute_raster_commands(const LisaRasterContext&);
    bool execute_raster_commands(const LisaRasterContext&, std::span<const LisaRasterCommand> packets);


    // Immediate draws reuse the packet backing, including untouched shading words.
    std::array<u32, 10> immediate_packet{};
    bool draw_immediate_point(const LisaRasterContext&, i32 x, i32 y, u32 color);
    bool draw_immediate_line(const LisaRasterContext&, i32 x1, i32 y1, i32 x2, i32 y2, u32 color);
    bool mirror_viewport(const LisaRasterContext&);
    bool reset_scene(const LisaRasterContext&);
    bool transform_vertices();
    bool render_visible_submeshes();
    void flatten_depth_buckets();
    bool render_scene(LisaViewport viewport, u32* seed = nullptr);
    u32 touch_checksum = 0;
    std::span<const u8> texture_page(const LisaRasterCommand&) const;
    void init_engine_memory();
    void free_engine_memory();
    void set_camera_viewport(i32 width, i32 height);
    void update_camera_orientation();
    bool init_spatial_grid(i32 width, i32 height, u32 count);
    bool create_dynamic_object(LisaObjectDescriptor&, LisaMeshBinding);
    bool set_dynamic_object_mesh(const LisaObjectDescriptor&, LisaMeshBinding);
    bool move_dynamic_object(LisaObjectDescriptor&);
    bool update_object_spatial_grid(const LisaObjectDescriptor&);
    bool remove_object_from_cell(LisaObjectDescriptor&);
    bool return_dynamic_object_slot(const LisaObjectDescriptor&);
    void collect_orthographic_visible_objects();
    void collect_visible_objects();
    void cull_objects();
    void set_skip_render_only_grid_links(bool enabled);
    bool skip_render_only_grid_links() const noexcept { return skip_render_only_grid_links_; }

  private:
    LisaRasterTables raster_;
    bool execute_immediate(const LisaRasterContext&);
    bool valid_frame(const LisaRasterContext&) const;
    bool begin_raster(const LisaRasterContext&);
    bool submit(const LisaRasterContext&, std::span<const LisaRasterCommand>, bool indexed);
    bool draw_packet(const LisaRasterContext&, const LisaRasterCommand&, RdRasterHandler) const;
    bool draw_perspective(const LisaRasterContext&, const LisaRasterCommand&, std::span<const u8> lookup) const;
    bool draw_affine(const LisaRasterContext&, const LisaRasterCommand&, std::span<const u8> lookup) const;
    bool mirrored_ = false;
    bool buckets_pending_ = false;
    bool skip_render_only_grid_links_ = false;
    std::vector<u32> bucket_links_;
    void finish_scene(u32& seed);
    bool emit_primitive(LisaRasterCommand, u32 header, i16 material, BinaryReader&);
    bool emit_textured_triangle(LisaRasterCommand, u32 flags, i16 material);
    i32 width_ = 0, height_ = 0, columns_ = 0;
    std::vector<LisaHandle> cells_;
    std::size_t next_slot_ = 0;
    LisaSpatialObject* lookup(LisaHandle);
    LisaHandle* cell(const std::array<i32, 3>&);
    bool unlink(LisaSpatialObject&);
    void collect_candidates(i32 side);
};

} // namespace rd::gfx
