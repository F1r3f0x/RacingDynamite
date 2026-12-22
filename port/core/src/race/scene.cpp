#include <algorithm>
#include <rd/core/hal/vehicle_pose.h>
#include <rd/core/context.hpp>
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
                // Race_InitGraphicsScene uses the full display size for both split views.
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
    // Model 7 stores the projection at words 33 and 34 after the lean
    // vertices. This stream always follows the body and four wheel meshes.
    for (const auto& car : vehicles) {
        if (!car.projection_stream) continue;
        auto& mesh = streams.at(car.projection_stream);
        if (mesh.size() != 35 * sizeof(i32)) continue;
        BinaryWriter out(std::span<u8>(mesh).subspan(33 * sizeof(i32)));
        out.write_i32_le(projection.width * 50);
        out.write_i32_le(projection.height * 50);
    }
    // The Windows flare mesh ends in two live Race_InitGraphicsScene globals.
    // Update the borrowed storage in place when the resolution changes.
    if (!flare_mesh.empty()) {
        BinaryWriter out(std::span<u8>(flare_mesh).subspan(48));
        out.write_i32_le(projection.flare_width);
        out.write_i32_le(projection.flare_height);
    }
}

// Race_InitTrackModelGroups and Menu_AddItemGroup. Lisa borrows the MSH
// bytes, so keep byte offsets into that same stream across scene moves.
bool RaceScene::bind_texture_groups(const TrackData& track) {
    texture_groups.clear();
    texture_ticks = 0;
    const auto& objects = track.placements.objects;
    if (objects.size() != placements.size() || std::size_t(track.index) >= 7) return false;
    const std::span<const u8> bytes(track.meshes);
    auto scan = [&](const formats::PlcObject& object, auto visit) {
        BinaryReader reader(bytes);
        u32 vertices, polygons;
        if (!reader.seek(std::size_t(object.submesh_offset) * 4) ||
            !reader.read_u32_le(vertices) || !reader.read_u32_le(polygons) ||
            vertices > reader.remaining() / 12 || !reader.skip(vertices * 12)) return false;
        for (u32 i = 0; i < polygons; ++i) {
            const auto pos = reader.tell();
            if (!reader.remaining()) return false;
            if (bytes[pos] < 17 || bytes[pos] == 20) break;
            if (!reader.skip(44)) return false;
            visit(pos);
        }
        return true;
    };
    auto word = [&](std::size_t at) { return detail::read_le_raw<u32>(bytes.data() + at); };
    for (const auto& marker : objects) {
        if (marker.model_type != 250) continue;
        TextureGroup group;
        if (!scan(marker, [&](std::size_t at) {
            group.frames.push_back({word(at + 16) & 0xffffc000u, word(at + 20) & 0xffffc000u,
                                    word(at + 40) & 0xffff0000u, {}});
        })) return false;
        if (group.frames.empty()) continue;
        for (auto it = group.frames.begin(); it != group.frames.end(); ++it) {
            auto& frame = *it;
            // Duplicate cells still take a turn in the cycle. Only the first
            // occurrence owns a list of triangles.
            const auto same = [&](const TextureFrame& other) {
                return frame.layer == other.layer && frame.x == other.x && frame.y == other.y;
            };
            if (std::any_of(group.frames.begin(), it, same)) continue;
            auto inside = [](u32 value, u32 origin) {
                return i32(value) >= i32(origin) && i32(value) <= i32(origin + 0x4000u);
            };
            auto collect = [&](std::size_t at) {
                if (word(at + 40) != frame.layer) return;
                for (int v = 0; v < 3; ++v)
                    if (!inside(word(at + 16 + 8 * v), frame.x) ||
                        !inside(word(at + 20 + 8 * v), frame.y)) return;
                frame.triangles.push_back(at);
            };
            for (std::size_t i = 0; i < objects.size(); ++i)
                if (placements[i].object && !scan(objects[i], collect)) return false;
        }
        texture_groups.push_back(std::move(group));
    }
    return true;
}

// Menu_UpdateItemGroups applies a relative delta to each live triangle.
// Preserve unsigned wrap and any earlier changes to overlapping groups.
void RaceScene::tick_textures(TrackData& track) {
    constexpr int periods[] = {6, 20, 2, 4, 12, 9, 12};
    if (texture_groups.empty() || ++texture_ticks < periods[track.index]) return;
    texture_ticks = 0;
    auto add = [&](std::size_t at, u32 delta) {
        auto* p = track.meshes.data() + at;
        detail::write_le_raw(p, detail::read_le_raw<u32>(p) + delta);
    };
    for (auto& group : texture_groups) {
        const auto n = group.frames.size();
        for (std::size_t j = 0; j < n; ++j) {
            const auto& from = group.frames[(group.current + j) % n];
            const auto& to = group.frames[(group.current + j + 1) % n];
            for (const auto at : group.frames[j].triangles) {
                add(at + 40, to.layer - from.layer);
                for (int v = 0; v < 3; ++v) {
                    add(at + 16 + v * 8, to.x - from.x);
                    add(at + 20 + v * 8, to.y - from.y);
                }
            }
        }
        group.current = (group.current + 1) % n;
    }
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

bool RaceWorldState::setup_scene(hal::IFileSystem& fs, gfx::LisaSystem& lisa, hal::Palette256& palette) {
    Builder b;
    b.grid.init_engine_memory();
    b.grid.camera.zoom = settings.difficulty_tier < 3 ? 1 : -1;
    b.grid.camera.render_pass_options[8] = settings.perspective_detail;
    const auto name = std::string(track.name);
    const auto base = "LEVELS/" + name + "/" + name;
    std::vector<u8> bytes;
    hal::Palette256 colors{};
    load_error = base + ".COL";
    if (!fs.read_file(load_error, bytes) || !formats::load_col_palette(bytes, colors)) return false;
    auto& textures = b.grid.textures;
    if (settings.mipmapping_enabled)
        textures.load_or_create_shading_table(gfx::LisaPalette(bytes.data() + 8, 768));
    const std::string files[] = {base + ".TEX",       "CARS/CARS.TEX",      "GENERAL/DIVSPR.TEX",
                                 "GENERAL/LIGHT.TEX", "GENERAL/SMOKE.TEX",  "GENERAL/DARKSMOK.TEX",
                                 "GENERAL/BOOM.TEX",  "GENERAL/EXSMOKE.TEX"};
    for (u32 i = 0; i < 8; ++i) {
        load_error = files[i];
        if (!fs.read_file(load_error, bytes) ||
            !textures.generate_mipmaps(i, bytes, i == 0 && settings.mipmapping_enabled ? 3 : 0))
            return false;
    }
    bytes.assign(65536, 0);
    load_error = "race scene objects";
    if (!textures.generate_mipmaps(8, bytes, 0) || !b.grid.init_spatial_grid(51200, 51200, 1500) ||
        !b.world_objects(track, settings.game_mode == 0 || settings.obstacles_enabled) || !b.cars(*this) ||
        !b.effects(*this))
        return false;
    load_error = "track texture groups";
    if (!b.scene.bind_texture_groups(track)) return false;
    if (!replay.opponent.records.empty()) {
        load_error = "ghost scene objects";
        if (!replay.setup_opponent(b.grid, models.at(replay.opponent.car))) return false;
        b.scene.object_count += replay.parts.size();
    }
    lisa = std::move(b.grid);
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
    const double elapsed = i32(now - animation_start) * 0.036;
    animation_fraction += elapsed - animation_elapsed;
    animation_elapsed = elapsed;
    while (animation_fraction >= 1) {
        for (auto& t : track.animations.tracks) {
            if (t.object_index >= scene.placements.size()) return false;
            auto& d = scene.placements[t.object_index];
            if (d.runtime_state != 1) continue;
            if (t.current_frame == t.frame_count) t.current_frame = 0;
            if (std::size_t(t.current_frame) >= t.frames.size()) return false;
            const auto& f = t.frames[t.current_frame++];
            auto angle = [](i32 a) { return a >= 3600 ? a - 3600 : a; };
            d.position = {i32(u32(d.position[0]) - u32(f.pos_x)), i32(u32(d.position[1]) - u32(f.pos_y)),
                          i32(u32(d.position[2]) - u32(f.pos_z))};
            d.parameter = {angle(f.rot_x), angle(f.rot_y), angle(f.rot_z)};
            if (!lisa.update_object_spatial_grid(d)) return false;
        }
        animation_fraction -= 1;
    }
    return true;
}
} // namespace rd
