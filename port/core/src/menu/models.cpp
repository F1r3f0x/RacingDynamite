#include <algorithm>
#include <rd/core/engine.hpp>

namespace rd {
bool Engine::prepare_menu_scene() {
    auto& graphics = ctx_.menu_graphics;
    if (graphics.backdrop && graphics.models) return true;
    auto backdrop = std::make_unique<gfx::MenuBackdrop>();
    ctx_.world.load_error = "menu backdrop";
    if (!backdrop->load(*ctx_.services.vfs)) return false;

    auto models = std::make_unique<MenuModels>();
    auto& g = *models;
    auto& scene = g.scene;
    scene.init_engine_memory();
    if (!scene.init_spatial_grid(2000, 2000, 11) || !scene.init_rasterizer_bridge(320, 200)) return false;
    auto read = [&](std::string name, std::vector<u8>& out) {
        ctx_.world.load_error = "BALTAZAR/DATA/" + name;
        return ctx_.services.vfs->read_file(ctx_.world.load_error, out);
    };
    std::vector<u8> bytes;
    formats::PlcFile placements;
    if (!read("MENUCAR.PLC", bytes) || !formats::load_plc_file(bytes, placements) ||
        placements.objects.size() != g.cars.size() || !read("MENUCAR.MSH", g.meshes) ||
        !read("MENUCAR.TEX", bytes) || !scene.textures.generate_mipmaps(0, bytes, 0))
        return false;
    g.transparency.resize(65536);
    gfx::generate_transparency_table(g.transparency.data());
    RdPreviewSetup setup{};
    rd_preview_setup(&setup, menu_io_.width);
    auto& camera = scene.camera;
    std::copy_n(setup.position, 3, camera.position.begin());
    std::copy_n(setup.target, 3, camera.target_position.begin());
    camera.target_roll = setup.roll;
    camera.screen_center_x = menu_io_.center;
    camera.zoom = menu_io_.zoom;
    camera.render_pass_options[1] = 0;
    ctx_.world.load_error = "BALTAZAR/DATA/MENUCAR.MSH";
    for (std::size_t i = 0; i < g.cars.size(); ++i) {
        const auto& p = placements.objects[i];
        formats::MshSubmesh mesh;
        if (p.submesh_offset < 0 || !formats::parse_msh_submesh(g.meshes, p.submesh_offset, mesh))
            return false;
        g.ids[i] = p.model_type;
        auto& car = g.cars[i];
        std::copy_n(setup.cars[i], 3, car.position.begin());
        std::copy_n(setup.cars[i] + 3, 3, car.parameter.begin());
        auto data = std::span(g.meshes).subspan(std::size_t(p.submesh_offset) * 4);
        if (!scene.create_dynamic_object(car, {data, 0, 0, 0, 0xffff})) return false;
    }
    graphics.backdrop = std::move(backdrop);
    graphics.models = std::move(models);
    ctx_.world.load_error.clear();
    return true;
}

void Engine::release_menu_scene() {
    auto& g = ctx_.menu_graphics;
    g.panel_page = -1;
    g.models.reset();
    g.backdrop.reset();
    if (g.preview) ctx_.sprites.handle_op(nullptr, g.preview);
    g.preview = 0;
    g.preview_image = -1;
    g.preview_scale = 1;
    if (on_entry) on_entry("Menu_DestroyPool", 0x00410920);
    ctx_.memory_pools.destroy_pool(0);
}

// Windows keeps projection centered and moves the framebuffer base. Moving
// the camera center instead changes fixed-point rounding on triangle edges.
bool Engine::draw_menu_models(double delta) {
    if (!ctx_.menu_graphics.models) return false;
    auto& g = *ctx_.menu_graphics.models;
    auto& m = ctx_.menu;
    auto& scene = g.scene;
    auto& camera = scene.camera;
    ctx_.world.load_error = "menu car preview";
    int count = m.available_cars;
    if (count < 1) return false;
    g.pass_count = rd_preview_cars(g.passes.data(), m.car_map.data(), count, m.values[m.active_page][0],
                                   m.motion.car, m.motion.direction, delta);
    auto& pixels = ctx_.primary_surface.pixels;
    auto& target = g.raster_target;
    const auto area = target.size();
    if (pixels.size() < area) return false;
    for (int i = 0; i < g.pass_count; ++i) {
        const auto& pass = g.passes[i];
        auto& car = g.car(pass.model);
        camera.position[0] = 1000;
        const auto offset = rd_preview_pose(&pass, &car.parameter[1], &camera.position[1], &camera.position[2]);
        if (offset >= area || !scene.update_object_spatial_grid(car)) return false;
        scene.update_camera_orientation();
        g.pass_offsets[i] = offset;
        g.pass_cam_pos[i] = camera.position;
        g.pass_cam_rot[i] = camera.rotation;
        g.pass_car_angle[i] = static_cast<u16>(car.parameter[1]);
        if (ctx_.services.skip_software_menu_3d) continue;
        // Only the intersection with the 320x200 screen is visible. Keep the
        // rest of the raster target writable for the original clipping bounds.
        std::copy_n(pixels.begin() + offset, area - offset, target.begin());
        scene.visible_objects.assign(1, car.object);
        camera.visible_object_count = 1;
        auto& shade = ctx_.menu_graphics.shade;
        gfx::LisaRasterContext frame{
            target, {0, 0, 319, 199}, shade, shade, shade, g.transparency};
        if (!scene.render_scene(frame.clip, &ctx_.world.ai_random) || !scene.execute_raster_commands(frame)) return false;
        std::copy_n(target.begin(), area - offset, pixels.begin() + offset);
    }
    return true;
}
} // namespace rd
