#include <rd/core/hal/game_time.h>
#include "particle_c.h"
#include <algorithm>
#include <cstdio>
#include <rd/core/hal/vehicle_pose.h>
#include <rd/core/context.hpp>
#include <rd/core/race/texture_groups.h>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
namespace {
using namespace gfx;
using Descriptor = LisaObjectDescriptor;

std::vector<u8> pack(const formats::MshSubmesh& mesh) {
    std::vector<u8> bytes(8 + mesh.vertices.size() * 12 + mesh.polygons.size() * 44);
    BinaryWriter w(bytes);
    w.write_u32_le(mesh.vertices.size());
    w.write_u32_le(mesh.polygons.size());
    for (auto v : mesh.vertices) {
        w.write_i32_le(v.x);
        w.write_i32_le(v.y);
        w.write_i32_le(v.z);
    }
    for (const auto& f : mesh.polygons) {
        for (auto v : {f.header, f.vi0, f.vi1, f.vi2})
            w.write_u32_le(v);
        for (auto v : {f.tu0, f.tv0, f.tu1, f.tv1, f.tu2, f.tv2})
            w.write_i32_le(v);
        w.write_u32_le(f.page_offset);
    }
    return bytes;
}

std::vector<u8> words(std::initializer_list<i32> values) {
    std::vector<u8> bytes(values.size() * 4);
    BinaryWriter w(bytes);
    for (auto v : values)
        w.write_i32_le(v);
    return bytes;
}

struct Builder {
    RaceScene scene;
    LisaSystem grid;
    std::span<const u8> own(std::vector<u8> data) { return scene.streams.emplace_back(std::move(data)); }
    bool create(Descriptor& d, LisaMeshBinding binding, bool link = true) {
        if (!grid.create_dynamic_object(d, binding)) return false;
        ++scene.object_count;
        return !link || grid.move_dynamic_object(d);
    }

    bool world_objects(const TrackData& t, bool detail) {
        const auto n = t.placements.objects.size();
        if (t.lookup.size() != n || t.attributes.size() != n || t.animations.offsets.size() != n)
            return false;
        scene.placements.resize(n);
        int checkpoint_phase = 0, particle_phase = 0;
        bool first357 = true;
        std::size_t silent_slots = 0;
        // Windows allocates all road slots before filtered scenery, retaining PLC indices.
        for (int pass = 0; pass < 2; ++pass)
            for (std::size_t i = 0; i < n; ++i) {
                const auto& p = t.placements.objects[i];
                const auto tag = p.model_type;
                if ((tag >= 100) != bool(pass)) continue;
                bool checkpoint = tag >= 150 && tag < 200, particle = tag >= 300 && tag < 350;
                if (!detail && (checkpoint || particle || tag == 357 ||
                                ((tag == 350 || tag == 351) && t.animations.offsets[i] != -1)))
                    continue;
                auto& d = scene.placements[i];
                d.position = {i32(u32(p.pos_x) + 25600), p.pos_y, i32(u32(p.pos_z) + 25600)};
                const auto start = std::size_t(p.submesh_offset) * 4;
                if (start >= t.meshes.size() ||
                    !create(d, {std::span(t.meshes).subspan(start), 0, u16(tag), u16(t.lookup[i].step),
                                0xffff, u16(t.attributes[i].nibble_12_15)}))
                    return false;
                const auto index = i32(i);
                if (checkpoint) {
                    Checkpoint c{index, tag - 150};
                    std::ranges::copy(d.position, c.position.begin());
                    if (tag == 150 || tag == 154) {
                        c.mass = 0.3f;
                        c.inertia = 100;
                        c.timer = checkpoint_phase;
                        c.ticks = 30;
                        checkpoint_phase = (checkpoint_phase + 4) % 32;
                    } else if (tag == 152) {
                        c.mass = 25;
                        c.inertia = 8000;
                    } else if (tag == 153) {
                        c.mass = 2;
                        c.inertia = 1500;
                    } else
                        return false;
                    scene.checkpoints.push_back(c);
                }
                if (tag == 357 && first357) {
                    scene.doppler.push_back({index, 0});
                    first357 = false;
                }
                if (tag == 499) ++silent_slots;
                if (tag >= 400 && tag < 499 && (tag != 406 || t.index != 1 || detail))
                    scene.doppler.push_back({index, tag - 400});
                if ((tag >= 350 && tag < 360) || tag == 304)
                    scene.environment.push_back({index, tag - 350});
                if (particle) {
                    scene.particles.push_back({index, tag, tag == 305 ? particle_phase : 0});
                    if (tag == 305) particle_phase = (particle_phase + 8) % 40;
                }
            }
        // Windows reserves trailing entries for tag 499 without starting a voice.
        scene.doppler.resize(scene.doppler.size() + silent_slots, {-1, -1});
        for (auto src : scene.environment)
            if (src.kind == 4) {
                auto& flare = scene.flares.emplace_back();
                flare.position = scene.placements[src.placement].position;
                flare.position[1] = i32(u32(flare.position[1]) + 80);
                if (scene.flare_mesh.empty())
                    scene.flare_mesh = words({1, 1, 0, 0, 0, 7, 0, 0, 0, 16384, 16384, 0, 6553500, 6553500});
                if (!create(flare, {scene.flare_mesh, 3, 200, 0, 0xffff})) return false;
            }
        return true;
    }

    bool effects(const RaceWorldState& w) {
        // Race_InitSkidObjects binds every slot to the first mesh until a mark is emitted.
        scene.skids.resize(700);
        scene.skid_geometry.resize(700 * 0xc4);
        for (auto& d : scene.skids)
            if (!create(d, {std::span(scene.skid_geometry).first(0xc4), 0, 0, 0, 0xffff}, false))
                return false;
        scene.scenery_particles.resize(200);
        scene.particle_geometry.resize(200 * 0x320);
        for (std::size_t i = 0; i < scene.scenery_particles.size(); ++i) {
            auto mesh = std::span(scene.particle_geometry).subspan(i * 0x320, 0x320);
            if (!create(scene.scenery_particles[i], {mesh, 1, 0, 0, 0xffff}, false)) return false;
        }
        auto& weather = scene.weather;
        switch (w.track.index) {
        case 0: weather.type = 1; break;
        case 4: weather.type = 2; break;
        case 1: weather.type = 3; break;
        default: return true;
        }
        const int views = 1 + w.settings.game_splitscreen;
        if (views < 1 || views > 2) return false;
        if (weather.type != 2) std::fill_n(weather.sound_samples.begin(), views, weather.type == 1 ? 0 : 2);
        if (weather.type == 3) return true;
        for (auto& mesh : weather.meshes)
            mesh.resize(40000);
        weather.objects.resize(views * 9);
        for (std::size_t i = 0; i < weather.objects.size(); ++i) {
            auto& d = weather.objects[i];
            d.position = scene.vehicles.front().body.position;
            if (!create(d, {weather.meshes[i / 9], 2, 200, 0, 1000})) return false;
        }
        return true;
    }

    bool cars(const RaceWorldState& w) {
        if (w.players.size() != w.racers.size() ||
            w.racers.size() < std::size_t(1 + w.settings.game_splitscreen))
            return false;
        scene.vehicles.resize(w.racers.size());
        for (std::size_t i = 0; i < w.racers.size(); ++i) {
            const auto& r = w.racers[i];
            const auto id = w.players[i].car_model_id;
            const auto& model = w.models.at(id);
            auto& car = scene.vehicles[i];
            Descriptor pose;
            pose.position = {i32(r.pos_x), i32(r.pos_y), i32(r.pos_z)};
            constexpr auto angle = 572.957795130822;
            pose.parameter = {i32(r.pitch * angle), i32(r.yaw * angle), i32(r.roll * angle)};
            car.body = pose;
            car.body_stream = scene.streams.size();
            if (!create(car.body, {own(pack(model.body)), 1, u16(100 + i), 0, 0xffff})) return false;
            for (int j = 0; j < 4; ++j) {
                car.wheels[j] = pose;
                car.wheel_streams[j] = scene.streams.size();
                if (!create(car.wheels[j], {own(pack(model.wheels[j].mesh)), 1, 210, 0, 0xffff}))
                    return false;
            }
            if (id == 7) {
                car.projection = pose;
                car.projection_stream = scene.streams.size();
                // Race_SetupVehicles reads the projection from the last race display setup.
                const int tip_width = scene.projection.width * 50;
                const int tip_height = scene.projection.height * 50;
                auto mesh = words({4,   4,   15, -10, 10, 15,     -25,    10,     15, -40, 10, 15,
                                   -55, 10,  11, 0,   1,  244,    11,     1,      2,  244, 11, 2,
                                   3,   244, 7,  3,   0,  0x7500, 0x1f00, 0x9400, 0, tip_width, tip_height});
                if (!create(car.projection, {own(std::move(mesh)), 2, 200, 0, 0xffff})) return false;
            }
            car.shadow = pose;
            car.shadow_stream = scene.streams.size();
            const auto [x0, x1, z0, z1] = model.bounds;
            auto shadow = words(
                {4, 2, x1, 0, z1, x0, 0, z1, x1, 0, z0, x0, 0, z0, 20, 0, 1, 3, 40, 20, 0, 3, 2, 40, 0});
            if (!create(car.shadow, {own(std::move(shadow)), 0, 200, 0, 0xffff})) return false;
            if (i && w.players[i].controller_kind == 2) {
                u32 fields[14];
                rd_name_mesh(fields, u32(i));
                std::vector<u8> label(sizeof fields);
                BinaryWriter writer(label);
                for (auto word : fields) writer.write_u32_le(word);
                car.name.position = pose.position;
                if (!create(car.name, {own(std::move(label)), 8, 200, 0, 100})) return false;
            }
        }
        auto arrow =
            own(words({1, 1, 0, -100, 0, 8, 0, 0x1f00, 0x7500, 0x4a00, 0x9900, 0, 0xc000, 0xb333}));
        for (int i = 0; i <= w.settings.game_splitscreen; ++i) {
            auto& d = scene.arrows.emplace_back();
            d.position = scene.vehicles[i].body.position;
            if (!create(d, {arrow, 2, 200, 0, 100}, false)) return false;
        }
        return true;
    }
};
} // namespace

void RaceScene::set_projection(int width, int height) {
    projection = rd_race_projection(width, height);
    // The Windows flare mesh ends in two live Race_InitGraphicsScene globals.
    // Update the borrowed storage in place when the resolution changes.
    if (!flare_mesh.empty()) {
        BinaryWriter out(std::span<u8>(flare_mesh).subspan(48));
        out.write_i32_le(projection.flare_width);
        out.write_i32_le(projection.flare_height);
    }
}

void RaceScene::update_attachment_size(std::size_t racer) {
    if (racer >= vehicles.size() || !vehicles[racer].projection_stream) return;
    auto& mesh = streams.at(vehicles[racer].projection_stream);
    if (mesh.size() != 35 * sizeof(i32)) return;
    // Race_ClampBodyAcceleration refreshes the model 7 sprite size.
    BinaryWriter out(std::span<u8>(mesh).subspan(33 * sizeof(i32)));
    out.write_i32_le(projection.width * 50);
    out.write_i32_le(projection.height * 50);
}

// Race_InitTrackModelGroups and Menu_AddItemGroup. Lisa borrows the MSH
// bytes, so keep byte offsets into that same stream across scene moves.
bool RaceScene::bind_texture_groups(const TrackData& track) {
    texture_groups.clear();
    const auto& objects = track.placements.objects;
    if (objects.size() != placements.size() || std::size_t(track.index) >= 7) return false;
    const std::span<const u8> bytes(track.meshes);
    if (bytes.size() > 0xffffffffu) return false;
    auto scan = [&](const formats::PlcObject& object, RdPolygonRun& run) {
        BinaryReader reader(bytes);
        u32 vertices;
        i32 polygons;
        if (std::size_t(object.submesh_offset) > bytes.size() / 4 ||
            !reader.seek(std::size_t(object.submesh_offset) * 4) ||
            !reader.read_u32_le(vertices) || !reader.read_i32_le(polygons) ||
            vertices > reader.remaining() / 12 || !reader.skip(vertices * 12)) return false;
        run.first = u32(reader.tell());
        const i32 count = rd_group_count(bytes.data(), u32(bytes.size()), run.first, polygons);
        if (count < 0) return false;
        run.count = u32(count);
        return true;
    };

    // Match the filter-zero catalog order in world_objects. Repeated
    // placements of the same mesh still contribute separate list entries.
    std::vector<RdPolygonRun> catalog;
    for (int pass = 0; pass < 2; ++pass) {
        for (std::size_t i = 0; i < objects.size(); ++i) {
            if (!placements[i].object || (objects[i].model_type >= 100) != bool(pass)) continue;
            RdPolygonRun run;
            if (!scan(objects[i], run)) return false;
            if (run.count) catalog.push_back(run);
        }
    }
    for (const auto& marker : objects) {
        if (marker.model_type != 250) continue;
        RdPolygonRun run;
        if (!scan(marker, run)) return false;
        if (!run.count) continue;
        TextureGroup group;
        group.coords.resize(2 * run.count);
        group.layers.resize(run.count);
        rd_group_cells(bytes.data(), run, group.coords.data(), group.layers.data());
        for (u32 i = 0; i < run.count; ++i) {
            if (!rd_group_duplicate(group.coords.data(), group.layers.data(), i)) {
                const auto* xy = group.coords.data() + 2 * i;
                const i32 layer = i32(group.layers[i]);
                auto pos = group.items.size();
                auto end = pos;
                for (auto mesh : catalog)
                    end += rd_group_matches(bytes.data(), mesh, xy, layer, nullptr);
                group.items.resize(end + 1);
                for (auto mesh : catalog)
                    pos += rd_group_matches(bytes.data(), mesh, xy, layer, group.items.data() + pos);
                if (pos != end) return false;
            } else {
                group.items.push_back(0);
            }
        }
        texture_groups.push_back(std::move(group));
    }
    return true;
}

void RaceScene::tick_textures(TrackData& track) {
    if (!rd_texture_tick(track.index, &texture_ticks)) return;
    for (auto& group : texture_groups)
        rd_group_update(track.meshes.data(), u32(track.meshes.size()), i32(group.layers.size()),
                        group.coords.data(), group.layers.data(), group.items.data(),
                        &group.previous, &group.current);
}

bool RaceWorldState::draw_driver_names(gfx::LisaSystem& lisa, gfx::FontSystem& fonts,
                                       const gfx::SpriteAtlas& sprites, std::span<const u8> lookup) const {
    // Race_InitGraphicsScene shares one 256-wide strip, including the local
    // and computer slots. Only remote humans have a matching scene object.
    const int id = fonts.system_fonts[6];
    if (lookup.size() != 65536 || unsigned(id) >= fonts.fonts.size()) return false;
    std::vector<u8> sheet(65536);
    gfx::Renderer2D renderer;
    if (!renderer.configure(sheet.data(), 256, 256, 10, 8) || !renderer.set_clip(0, 0, 256, 10))
        return false;
    renderer.set_render_lookup(lookup.data());
    fonts.fonts[id].alignment = 1;
    bool ok = true;
    int x = 12;
    for (const auto& player : players) {
        const auto& name = player.driver_name;
        const auto length = std::find(name.begin(), name.end(), '\0') - name.begin();
        if (fonts.draw_text(sprites, renderer, {name.data(), std::size_t(length)}, id, x, 0) != 1)
            ok = false;
        x += 24;
    }
    fonts.fonts[id].alignment = 0;
    return ok && lisa.textures.generate_mipmaps(8, sheet, 0);
}

extern "C" int rd_texture_pages(void*, const char*, int (*)(void*, const char*, u32*),
                                int (*)(void*, const char*, int, u32, u32));

bool RaceLoading::load_pages(hal::IFileSystem& fs, const std::string& track_file, std::string& error) {
    struct Request {
        hal::IFileSystem& files;
        std::string& error;
        std::array<std::vector<u8>, 8> pages;
    } request{fs, error, {}};
    auto measure = [](void* context, const char* path, u32* bytes) -> int {
        auto& r = *static_cast<Request*>(context);
        std::size_t size;
        if (!r.files.file_size(path, size) || !size || size > 0xffff0000u) {
            r.error = path;
            return 0;
        }
        *bytes = u32(size);
        return 1;
    };
    auto read = [](void* context, const char* path, int slot, u32 length, u32 capacity) -> int {
        auto& r = *static_cast<Request*>(context);
        auto& page = r.pages[slot];
        if (!r.files.read_file(path, page)) {
            r.error = path;
            return 0;
        }
        // The original reads into zeroed 64 KiB pages. Only the track
        // requests its rounded length when a file grows between passes.
        if (page.size() > length) page.resize(length);
        page.resize(capacity);
        return 1;
    };
    if (!rd_texture_pages(&request, track_file.c_str(), measure, read)) return false;
    pages = std::move(request.pages);
    return true;
}

bool RaceWorldState::setup_scene(hal::IFileSystem& fs, gfx::LisaSystem& lisa, hal::Palette256& palette,
                                 hal::IFileSystem* texture_cache) {
    Builder b;
    b.scene.projection = scene.projection;
    b.grid.init_engine_memory();
    b.grid.camera.zoom = settings.difficulty_tier < 3 ? 1 : -1;
    // Race_InitSceneAndCars uses a square visibility scan on CARIB.
    b.grid.camera.projection_mode = track.index == 2 ? 25 : 0;
    b.grid.camera.render_pass_options[8] = settings.perspective_detail;
    const auto name = std::string(track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    hal::Palette256 colors{};
    load_error = base + ".COL";
    // Standalone scene probes can also enter without the first loading stage.
    RaceLoading local;
    auto& assets = loading.pages[0].empty() ? local : loading;
    if ((assets.colors.empty() && !fs.read_file(load_error, assets.colors)) ||
        !formats::load_col_palette(assets.colors, colors))
        return false;
    if (assets.pages[0].empty() && !assets.load_pages(fs, base + ".TEX", load_error)) return false;
    auto& textures = b.grid.textures;
    if (settings.mipmapping_enabled)
        textures.load_or_create_shading_table(gfx::LisaPalette(assets.colors.data() + 8, 768), texture_cache);
    load_error = "race texture pages";
    for (u32 i = 0; i < assets.pages.size(); ++i)
        if (!textures.generate_mipmaps(i, assets.pages[i], i == 0 && settings.mipmapping_enabled ? 3 : 0))
            return false;
    std::vector<u8> bytes(65536);
    load_error = "race scene objects";
    if (!textures.generate_mipmaps(8, bytes, 0) || !b.grid.init_spatial_grid(51200, 51200, 1500) ||
        !b.world_objects(track, settings.game_mode == 0 || settings.obstacles_enabled) || !b.cars(*this) ||
        !b.effects(*this))
        return false;
    lisa = std::move(b.grid);
    b.scene.texture_ticks = scene.texture_ticks;
    scene = std::move(b.scene);
    scene.weather.clear_palette = colors;
    palette = colors;
    load_error.clear();
    return true;
}

void RaceWeather::update_bounds(u32 view, i32 section) {
    if (view >= active.size()) return;
    const auto distance = section < 0 ? 0u - u32(section) : u32(section);
    active[view] = (type == 1 && section > 45 && section < 120) ||
                   (type == 2 && distance > 28 && distance < 100) ||
                   (type == 3 && distance > 0 && distance < 30);
}

bool RaceWorldState::advance_scenery(gfx::LisaSystem& lisa, u32 now) {
    // GameState_Dispatch uses a separate 36 Hz camera/animation accumulator.
    int steps = rd_pos_ticks(now, animation_start, &animation_fraction, &animation_elapsed);
    while (steps-- > 0) {
        for (auto& t : track.animations.tracks) {
            if (t.object_index >= scene.placements.size()) return false;
            auto& d = scene.placements[t.object_index];
            if (d.runtime_state != 1) continue;
            if (t.frame_count <= 0 || std::size_t(t.frame_count) != t.frames.size() ||
                t.current_frame < 0 || t.current_frame > t.frame_count)
                return false;
            struct Move {
                gfx::LisaSystem& grid;
                gfx::LisaObjectDescriptor& descriptor;
            } move{lisa, d};
            rd_pos_step(t.frames.data(), t.frame_count, &t.current_frame, d.position.data(), d.parameter.data(),
                        &move, [](void* context) {
                            auto& m = *static_cast<Move*>(context);
                            return int(!m.grid.update_object_spatial_grid(m.descriptor));
                        }, [](const char* message) { std::fputs(message, stderr); });
        }
    }
    return true;
}
} // namespace rd
