#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
// Menu_Tick takes whole 36 Hz steps followed by the fractional remainder.
bool Engine::update_intro(double delta) {
    constexpr const char* clips[] = {"IGN1", "IGN2", "IGN3_0", "IGN3_1", "IGN3_2", "IGN3_3"};
    constexpr double interval = 2.393103448275862;
    auto& v = ctx_.intro;
    auto& screen = ctx_.primary_surface;
    auto& fs = ctx_.services.vfs;
    auto fail = [&](const std::string& path) {
        ctx_.world.load_error = path;
        return false;
    };
    auto open = [&] {
        auto path = std::string("BALTAZAR/DATA/") + clips[v.clip] + ".CDP";
        v.decoder = {};
        if (!fs || !fs->read_file(path, v.bytes) || !v.decoder.open(v.bytes) || v.decoder.width() != 320 ||
            v.decoder.height() != 200 || v.decoder.loop_flag() || !v.decoder.frame_count())
            return fail(path);
        return true;
    };
    if (!v.elapsed) {
        v.requested = false;
        if (!open()) return false;
        std::vector<u8> col;
        constexpr auto path = "BALTAZAR/DATA/MENU.COL";
        if (!fs->read_file(path, col) || !formats::load_col_palette(col, v.menu_palette)) return fail(path);
        v.elapsed = .01;
        screen.palette = {};
        std::ranges::fill(screen.pixels, 0);
        return true;
    }
    auto& t = v.elapsed;
    hal::Palette256 white;
    white.fill({255, 255, 255});
    bool skipped = false;
    for (int scan : {1, 14, 28, 156, 200, 203, 205, 208}) {
        if (ctx_.input.consume_press(scan) && t < 1278.) {
            skipped = true;
            t = 1278.;
            screen.palette = white;
            std::ranges::fill(screen.pixels, 0);
        }
    }
    if (t + delta >= 28.8 && t < 1278. && !v.started) {
        v.started = true;
        for (auto& handle : v.voices)
            handle = play_menu_sound(3, 65000, 22050);
    }
    for (int i = 0; !skipped && i <= int(delta); ++i) {
        const double step = i == int(delta) ? delta - i : 1.;
        t += step;
        if (t <= 28.8 || t >= 1278.) continue;
        v.accumulator += step;
        if (v.accumulator >= interval) {
            v.accumulator = std::fmod(v.accumulator, interval);
            int more = v.decoder.decode_next_frame(screen.pixels);
            if (more < 0) return fail(clips[v.clip]);
            ++v.frame;
            if (v.decoder.current_frame() == 2) screen.palette = v.decoder.palette();
            if (!more && v.clip < 5) {
                ++v.clip;
                if (!open()) return false;
            } else if (!more)
                t = 1278.;
        }
    }
    if (t < 28.8)
        screen.palette = formats::blend_palette({}, white, int(t * 9.375));
    else if (t < 57.6)
        screen.palette = formats::blend_palette(white, v.decoder.palette(), int((t - 28.8) * 9.375));
    else if (t >= 1249.2 && t < 1278.)
        screen.palette = formats::blend_palette(v.decoder.palette(), white, int((t - 1249.2) * 9.375));
    if (skipped || t >= 1335.6) {
        for (auto& handle : v.voices) {
            if (handle) ctx_.mixer.stop(handle);
            handle = 0;
        }
        silence_output();
        ctx_.menu_samples.erase(0, 0, 3);
    }
    if (t >= 1306.8) {
        if (t < 1335.6)
            screen.palette = formats::blend_palette(white, v.menu_palette, int((t - 1306.8) * 9.375));
        if (t >= 1335.6) {
            screen.palette = v.menu_palette;
            std::ranges::fill(screen.pixels, 0);
            ctx_.menu.idle_time = 1079.9;
            v = {};
        }
    }
    return true;
}
} // namespace rd
