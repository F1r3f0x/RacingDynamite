#include <algorithm>
#include <rd/core/gfx/menu_widgets.h>
#include <rd/core/engine.hpp>
#include <rd/core/formats/palette_lut.hpp>

namespace rd {
// Menu_Tick takes whole 36 Hz steps followed by the fractional remainder.
bool Engine::update_intro(double delta, double control_delta) {
    constexpr const char* clips[] = {"IGN1", "IGN2", "IGN3_0", "IGN3_1", "IGN3_2", "IGN3_3"};
    auto& v = ctx_.intro;
    ctx_.menu_graphics.invalidate_overlay_cache();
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
        if (!prepare_menu() || !present_menu_loading() || !open()) return false;
        v.menu_palette = ctx_.menu_graphics.palette;
        v.elapsed = .01;
        std::ranges::fill(screen.pixels, 0);
        if (auto* video = ctx_.services.video)
            video->present({320, 200, 320, screen.pixels, &v.menu_palette});
        screen.palette = {};
        return true;
    }
    auto& t = v.elapsed;
    hal::Palette256 white;
    white.fill({255, 255, 255});
    for (int i = 0; i <= int(delta); ++i) {
        const double step = i == int(delta) ? delta - i : 1.;
        const int flags = rd_menu_step(&t, &v.accumulator, &ctx_.menu.idle_time, step, ctx_.menu.active_page);
        if (flags & RD_MENU_REDRAW) ctx_.menu.motion.redraw = 1;
        if (flags & RD_MENU_RELEASE_CONTROLS) rd_set_view_distance(&ctx_.menu.control_delay, 0);
        if (flags & RD_MENU_DECODE) {
            rd_menu_update_audio(&menu_io_);
            int more = v.decoder.decode_next_frame(screen.pixels);
            if (more < 0) return fail(clips[v.clip]);
            ++v.frame;
            if (v.decoder.current_frame() == 2) screen.palette = v.decoder.palette();
            if (!more && v.clip < 5) {
                ++v.clip;
                if (!open()) return false;
            } else if (!more) {
                // The page callback replaces this last decoded image in the same tick.
                for (auto pixel : screen.pixels) v.final_frame_hash = v.final_frame_hash * 31 + pixel;
                t = 1278.;
            }
        }
        update_menu_music(1, false);
    }
    const auto fade = rd_menu_fade(t, !v.started);
    if (fade.from != RD_FADE_NONE) {
        const hal::Palette256 black{};
        const hal::Palette256* palettes[] = {nullptr, &black, &white, &v.decoder.palette(), &v.menu_palette};
        screen.palette = formats::blend_palette(*palettes[fade.from], *palettes[fade.to], fade.factor);
    }
    if (fade.start) {
        v.started = true;
        std::ranges::fill(screen.pixels, 0);
        for (auto& handle : v.voices)
            handle = play_menu_sound(fade.sample, fade.volume, fade.rate);
    }
    // Menu_Tick runs Menu_UpdateVehiclePreview after decoding and fading.
    // Only the first qualifying flag resets the timer. Later flags in the
    // same scan can already act on the underlying page.
    update_menu_music(0, true);
    const double before = t;
    ctx_.menu.process_controls(ctx_.input, control_delta, ctx_.services.network, &t);
    const bool skipped = t != before;
    if (skipped) {
        screen.palette = white;
        std::ranges::fill(screen.pixels, 0);
    }
    if (skipped || !t) {
        v.started = true; // An early skip cancels the pending startup on subsequent ticks.
        for (auto& handle : v.voices) {
            if (handle) ctx_.mixer.stop(handle);
            handle = 0;
        }
        silence_output();
        ctx_.menu_samples.erase(0, 0, 3);
    }
    for (auto [slot, volume] : ctx_.menu.sound_events)
        play_menu_sound(slot, volume, 22000);
    if (!t) {
        screen.palette = v.menu_palette;
        std::ranges::fill(screen.pixels, 0);
        v = {};
    }
    return true;
}
} // namespace rd
