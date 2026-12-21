#include <algorithm>
#include <rd/core/engine.hpp>

namespace rd {
namespace {
bool prepare_models(EngineContext& ctx) {
    auto models = std::make_unique<MenuModels>();
    auto& g = *models;
    auto& scene = g.scene;
    scene.init_engine_memory();
    if (!scene.init_spatial_grid(2000, 2000, 11) || !scene.init_rasterizer_tables(320, 200)) return false;
    scene.camera.target_position = {1000, 1000, 1000};
    scene.camera.render_pass_options[1] = 0;
    scene.set_camera_viewport(320, 200);
    auto read = [&](std::string name, std::vector<u8>& out) {
        ctx.world.load_error = "BALTAZAR/DATA/" + name;
        return ctx.services.vfs->read_file(ctx.world.load_error, out);
    };
    std::vector<u8> bytes;
    formats::PlcFile placements;
    if (!read("MENUCAR.TEX", bytes) || !scene.textures.generate_mipmaps(0, bytes, 0) ||
        !read("MENUCAR.PLC", bytes) || !formats::load_plc_file(bytes, placements) ||
        placements.objects.size() != g.cars.size() || !read("MENUCAR.MSH", g.meshes))
        return false;
    g.transparency.resize(65536);
    gfx::generate_transparency_table(g.transparency.data());
    std::array<bool, 11> used{};
    for (auto& p : placements.objects) {
        formats::MshSubmesh mesh;
        if (p.model_type < 0 || p.model_type >= 11 || used[p.model_type] || p.submesh_offset < 0 ||
            !formats::parse_msh_submesh(g.meshes, p.submesh_offset, mesh))
            return false;
        used[p.model_type] = true;
        auto& car = g.cars[p.model_type];
        car.position = {1000, 1000, 1000};
        auto data = std::span(g.meshes).subspan(std::size_t(p.submesh_offset) * 4);
        if (!scene.create_dynamic_object(car, {data, 0, 0, 0, 0xffff})) return false;
    }
    ctx.menu_graphics.models = std::move(models);
    return true;
}
} // namespace

// Menu_DrawCarModel submits exactly one visible object per pass. Move the
// projection center instead of offsetting the framebuffer outside its span.
bool Engine::draw_menu_models(u32 elapsed_ms) {
    if (!ctx_.menu_graphics.models && !prepare_models(ctx_)) return false;
    auto& g = *ctx_.menu_graphics.models;
    auto& m = ctx_.menu;
    auto& scene = g.scene;
    auto& camera = scene.camera;
    ctx_.world.load_error = "menu car preview";
    int count = m.available_cars;
    if (count < 1) return false;
    const double delta = elapsed_ms ? std::min(10.8, elapsed_ms * .036) : .01;
    g.pass_count = rd_preview_cars(g.passes.data(), m.car_map.data(), count, m.values[m.active_page][0],
                                   m.preview_timer, m.preview_direction, delta);
    for (int i = 0; i < g.pass_count; ++i) {
        const auto& pass = g.passes[i];
        auto& car = g.cars[pass.model];
        const double distance = pass.distance;
        car.parameter[1] = (car.parameter[1] + pass.rotation) % 3600;
        if (!scene.update_object_spatial_grid(car)) return false;
        camera.position = {1000., double(int(240 / distance + 1000)), double(int(-460 / distance + 1000))};
        camera.screen_center_x = pass.x;
        camera.screen_center_y = pass.y;
        scene.visible_objects.assign(1, car.object);
        camera.visible_object_count = 1;
        auto& shade = ctx_.menu_graphics.shade;
        gfx::LisaRasterContext frame{
            ctx_.primary_surface.pixels, {0, 0, 319, 199}, shade, shade, shade, g.transparency};
        if (!scene.render_scene(frame.clip) || !scene.execute_raster_commands(frame)) return false;
    }
    return true;
}
} // namespace rd
