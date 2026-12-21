#include <algorithm>
#include <cmath>
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
// Menu_Tick takes whole 36 Hz steps followed by the fractional remainder.
bool Engine::update_intro(u32 elapsed_ms) {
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
    const double delta = elapsed_ms ? std::min(10.8, elapsed_ms * .036) : .01;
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
        if (ctx_.services.audio && ctx_.menu.values[11][1]) {
            constexpr auto bank = "BALTAZAR/DATA/SOUND/0_GRP0";
            std::vector<formats::SoundGroupEntry> entries;
            if (!formats::load_sample_group(*fs, bank, entries)) return fail(bank);
            auto it = std::ranges::find(entries, 3, &formats::SoundGroupEntry::slot_index);
            if (it == entries.end()) return fail(bank);
            auto sample = std::make_shared<formats::SoundSampleData>(std::move(it->sample));
            ctx_.mixer.set_master_volume(ctx_.menu.values[11][1] * 6550);
            for (auto& handle : v.voices) {
                handle = ctx_.mixer.play(sample, {65000, 22050});
                if (!handle) return fail(bank);
            }
        }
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
    }
    if (t >= 1306.8) {
        if (t < 1335.6)
            screen.palette = formats::blend_palette(white, v.menu_palette, int((t - 1306.8) * 9.375));
        if (t >= 1335.6) {
            screen.palette = v.menu_palette;
            std::ranges::fill(screen.pixels, 0);
            v = {};
        }
    }
    return true;
}
} // namespace rd
