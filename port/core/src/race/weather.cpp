#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
void fade(hal::Palette256& out, const hal::Palette256& original, int pairs) {
    auto channel = [factor = pairs * .02 * .5](int from, int target) {
        return u8(from + int((target - from) * factor));
    };
    for (std::size_t i = 0; i < out.size(); ++i) {
        auto c = original[i];
        out[i] = {channel(c.r, 34), channel(c.g, 34), channel(c.b, 49)};
    }
}
} // namespace

// Race_UpdateWeatherGeometry keeps a single mesh per view. Each of its nine
// spatial objects borrows the same storage while the vertices change.
void RaceWeather::advance(std::span<const RacerState> local, double elapsed, double finish, u32& seed,
                          hal::Palette256& palette, int projection_x, int projection_y) {
    if (!type || local.empty()) return;
    auto random = [&](int limit) {
        seed = seed * 214013u + 2531011u;
        return int((seed >> 16 & 0x3fff) * limit / 16384u);
    };
    bool ended = local.front().has_quit_or_finished && finish >= 120 && type != 3;
    bool update = tick + 2 < elapsed;
    const bool rain = type == 1;
    for (std::size_t i = 0; i < local.size(); ++i) {
        auto& view = views[i];
        view.thunder = false;
        const auto& r = local[i];
        if (type == 3) continue;
        auto* mesh = meshes[i].data();
        auto get = [&](int word) { return detail::read_le_raw<i32>(mesh + 4 * word); };
        auto set = [&](int word, i32 value) { detail::write_le_raw<i32>(mesh + 4 * word, value); };
        if (ended) {
            if (local.back().has_quit_or_finished && get(1) > 0) {
                set(1, 0);
                palette = clear_palette;
            }
            continue;
        }
        int pairs = get(1) / 2;
        const bool add = active[i] && finish < 0;
        if (update && (add ? pairs < 50 : pairs > 0)) {
            const int stride = rain ? 12 : 6;
            if (add) {
                if (rain && local.size() == 1) fade(palette, clear_palette, pairs);
                int x = random(1000), y = -random(800), z = random(1000);
                BinaryWriter writer(std::span<u8>(meshes[i]).subspan(4 * (2 + pairs * stride)));
                for (int h : {y, y - 800}) {
                    for (int v : {x, h, z})
                        writer.write_i32_le(v);
                    if (rain)
                        for (int v : {x + 4, h + 60, z})
                            writer.write_i32_le(v);
                }
                ++pairs;
            } else {
                --pairs;
                if (rain && local.size() == 1) fade(palette, clear_palette, pairs);
            }
            set(0, pairs * (rain ? 4 : 2));
            set(1, pairs * 2);
            BinaryWriter faces(std::span<u8>(meshes[i]).subspan(4 * (2 + pairs * stride)));
            for (int j = 0; j < pairs * 2; ++j) {
                // Opcode 13 resolves the active shading table at draw time.
                if (rain) {
                    for (int v : {13, 2 * j, 2 * j + 1, 0x7700, 0x7b00, 0})
                        faces.write_i32_le(v);
                } else {
                    for (int v :
                         {7, j, 0, 0x7500, 0x1f00, 0x9400, 0, projection_x * 100, projection_y * 100})
                        faces.write_i32_le(v);
                }
            }
        }
        if (rain && get(0) > 0) {
            view.x += 5;
            view.y -= 25;
            view.thunder = random(100) == 0 && finish < 0;
        } else if (!rain && get(0) > 0) {
            view.phase += .11781;
            if (view.phase > 6.2831853071796) view.phase -= 6.2831853071796;
            view.x = int(std::sin(view.phase) * 20);
            view.y -= 5;
            const double velocity = r.speed_metric * (1. / 3) + 3;
            int dx = int(-std::cos(r.motion_heading) * velocity),
                dz = int(-std::sin(r.motion_heading) * velocity);
            // The final pair also changes the first sprite's UV coordinates.
            for (int j = 0; j < pairs; ++j) {
                int base = 2 + j * 6;
                for (int offset : {3, 9}) {
                    set(base + offset, get(base) + dx);
                    set(base + offset + 2, get(base + 2) + dz);
                }
            }
        }
        if (view.y < -800) {
            view.x = 0;
            view.y += 800;
        }
        for (int j = 0; j < 9; ++j) {
            auto& d = objects[9 * i + j];
            d.position = {(int(r.pos_x * .001) + j % 3 - 1) * 1000 + view.x, int(r.pos_y - 200) + view.y,
                          (int(r.pos_z * .001) + j / 3 - 1) * 1000};
            d.parameter = {};
        }
        view.volume = int(get(0) * .01 * 65536);
    }
    if (!ended && type != 3 && update) tick = int(elapsed);
    if (type == 1 || type == 3)
        for (std::size_t i = 0; i < local.size(); ++i) {
            int& volume = views[i].volume;
            if (active[i] && volume < 30000) volume += 2500;
            if (!active[i] && volume > 0) volume = std::max(0, volume - 2500);
        }
}
} // namespace rd
