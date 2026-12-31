#include "headless_backend.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <rd/core/engine.hpp>
#include <rd/core/race/voices.h>
#include <rd/core/audio/menu_audio.h>
#include <rd/core/audio/cd_transport.h>
#include <sndfile.h>
#include <stdexcept>

namespace {
using namespace rd;
using namespace rd::audio;
using Sample = formats::SoundSampleData;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr)) throw std::runtime_error(#expr);                                                      \
    } while (false)

AudioEngine fixture(u32 rate, u32 limit) {
    AudioEngine mixer;
    CHECK(mixer.configure(rate, limit));
    constexpr u32 frequencies[] = {11025, 32001, 44100, 160000, 22050};
    constexpr i32 loops[] = {1, 8, 0, 65, 0};
    for (i32 i = 0; i < 5; ++i) {
        auto sample = std::make_shared<Sample>();
        sample->length = 1025;
        sample->loop_start = 23;
        sample->loop_length = 97;
        sample->chunk_reciprocal = 1u << 28;
        sample->envelope_shift = 8;
        for (int j = 0; j < 1025; ++j)
            sample->pcm.push_back(u8(j * 37 + i * 61));
        for (int j = 0; j < 64; ++j)
            sample->envelope[j] = u8(j * 19 + 113 * i);
        CHECK(mixer.play(sample, {65536 - 8192 * i, frequencies[i], loops[i], i - 2, i == 2}) ==
              ((u32(255 - i) << 16) | 1));
    }
    return mixer;
}

void pool_pressure() {
    AudioEngine mixer;
    CHECK(mixer.configure(22050, 8));
    auto sample = std::make_shared<Sample>();
    sample->length = sample->loop_length = 97;
    sample->pcm.assign(97, 17);
    sample->envelope.fill(20);
    sample->envelope_shift = 8;
    std::array<u32, 256> handles{};
    std::array<i16, 440> pcm{};
    for (int tick = 0; tick < 4; ++tick) {
        if (tick == 1)
            for (u32 slot = 0; slot < 256; slot += 3)
                CHECK(mixer.stop(handles[slot]));
        if (tick == 0 || tick == 2) {
            while (auto h = mixer.play(sample, {.loop_remaining = -1})) {
                handles[h >> 16] = h;
                std::cout << (h >> 16) << ' ';
            }
            CHECK(mixer.active_slots().size() == 256);
        }
        mixer.mix_frames(pcm);
        for (auto n : pcm)
            std::cout << n << ' ';
        for (u32 slot : mixer.active_slots()) {
            const auto* v = mixer.resolve(handles[slot]);
            CHECK(v && !v->next_active);
            std::cout << slot << ' ' << v->position_int << ' ' << v->position_frac << ' '
                      << v->frequency << ' ' << u32(v->loop_remaining) << ' ';
        }
        std::cout << '\n';
    }
}

u32 ticks(u32 rate, u32 limit, bool print) {
    auto mixer = fixture(rate, limit);
    std::vector<i16> pcm(mixer.tick_frames() * 2);
    u32 hash = 0;
    auto emit = [&](auto n) {
        hash = hash * 31 + n;
        if (print) std::cout << n << ' ';
    };
    for (int tick = 0; tick < 16; ++tick) {
        if (tick == 2) CHECK(mixer.set_master_volume(48325));
        // Match the Windows device lock split after frame 73.
        mixer.mix_frames(std::span(pcm).first(146));
        mixer.mix_frames(std::span(pcm).subspan(146));
        for (auto n : pcm)
            emit(n);
        for (u32 slot : mixer.active_slots()) {
            const auto* v = mixer.resolve((slot << 16) | 1);
            CHECK(v);
            emit(slot);
            emit(v->position_int);
            emit(v->position_frac);
            emit(v->frequency);
            emit(v->loop_remaining);
        }
        if (print) std::cout << '\n';
    }
    return hash;
}

void short_loop_overrun() {
    AudioEngine engine;
    CHECK(engine.configure(11025, 2));
    auto sample = std::make_shared<Sample>();
    sample->length = sample->loop_length = 1;
    sample->pcm = {23};
    auto handle = engine.play(sample, {.frequency = 160000, .loop_remaining = -1});
    CHECK(handle);
    std::array<i16, 220> pcm{};
    engine.mix_frames(pcm);
    CHECK(pcm.front() != 0);
    CHECK(std::ranges::all_of(pcm, [&](i16 value) { return value == pcm.front(); }));
    CHECK(engine.resolve(handle)->loop_remaining < -110);

    // The first three reads are at 0, 14 and 29. Exercise a single
    // sample, a packed pair and a pair with a tail. The last step can
    // overshoot both the final one-byte loop and the entire PCM buffer.
    constexpr u64 step = ((u64{160000} << 28) / 11025) << 4;
    for (int length : {1, 15, 30}) {
        AudioEngine finite;
        CHECK(finite.configure(11025, 2));
        auto clip = std::make_shared<Sample>();
        clip->length = length;
        clip->loop_start = length - 1;
        clip->loop_length = 1;
        clip->pcm.assign(length, 23);
        const i32 loops = length == 1 ? 0 : 2;
        const auto id = finite.play(clip, {.frequency = 160000, .loop_remaining = loops});
        CHECK(id);
        std::array<i16, 220> out{};
        finite.mix_frames(out);
        const std::size_t reads = length == 1 ? 1 : length == 15 ? 2 : 3;
        for (std::size_t i = 0; i < out.size(); ++i)
            CHECK(out[i] == (i < 2 * reads ? pcm.front() : 0));
        const auto* voice = finite.resolve(id);
        CHECK(voice && !voice->frequency && !voice->loop_remaining);
        CHECK(voice->position_int == (step * reads >> 32) - loops);
        CHECK(voice->position_frac == u32(step * reads));
    }
}

void fragmented_output() {
    auto contiguous = fixture(44100, 3);
    auto split = contiguous;
    std::vector<i16> a(12000), b(a.size());
    contiguous.mix_frames(a);
    auto remaining = std::span(b);
    for (auto n : {2, 128, 880, 882, 3142, 76}) {
        split.mix_frames(remaining.first(n));
        remaining = remaining.subspan(n);
    }
    split.mix_frames(remaining);
    CHECK(a == b);
    CHECK(std::ranges::equal(contiguous.active_slots(), split.active_slots()));
}

void lifecycle() {
    EngineContext ctx;
    Engine engine(ctx);
    CHECK(engine.init());
    auto& mixer = ctx.mixer;
    CHECK(mixer.tick_frames() == 220);
    CHECK(!mixer.configure(0, 2) && !mixer.configure(22050, 1) && !mixer.configure(22050, 257));
    CHECK(!mixer.set_master_volume(-1) && !mixer.set_master_volume(65537));
    CHECK(!mixer.play(nullptr));
    auto sample = std::make_shared<Sample>();
    sample->length = 4;
    CHECK(!mixer.play(sample));
    sample->pcm = {255, 1, 2, 3};
    CHECK(!mixer.play(sample, {.loop_remaining = 1}));
    sample->loop_length = 4;
    auto first = mixer.play(sample);
    CHECK(first && mixer.resolve(first)->frequency == 22050);
    CHECK(mixer.play(sample));
    std::array<i16, 440> pcm{};
    engine.mix_audio(pcm);
    // The two negative samples carry one into their packed neighbours.
    CHECK(pcm[0] == -254 && pcm[1] == -254 && pcm[2] == 255 && pcm[3] == 255);
    CHECK(!mixer.resolve(first)->frequency);
    engine.mix_audio(pcm);
    CHECK(!mixer.resolve(first) && mixer.active_slots().empty());
    CHECK(std::ranges::all_of(pcm, [](i16 n) { return n == 0; }));
    auto second = mixer.play(sample, {.frequency = 180000, .loop_remaining = -1});
    CHECK(second == first + 1 && !mixer.stop(first));
    CHECK(mixer.resolve(second)->frequency == 160000);
    engine.mix_audio(pcm);
    CHECK(mixer.resolve(second)->loop_remaining < -1);
    CHECK(mixer.stop(second));
    engine.mix_audio(pcm);
    for (int i = 0; i < 256; ++i)
        CHECK(mixer.play(sample));
    CHECK(!mixer.play(sample));
    engine.mix_audio(pcm);
    engine.mix_audio(pcm);
    CHECK(mixer.active_slots().empty());
    engine.shutdown();
    CHECK(!mixer.play(sample));
    // Reject non-8-bit PCM and out-of-range volumes.
    CHECK(mixer.configure(22050, 4));
    auto bad_bits = std::make_shared<Sample>(*sample);
    bad_bits->bits_per_sample = 16;
    CHECK(!mixer.play(bad_bits));
    CHECK(!mixer.play(sample, {.volume = -1}));
    CHECK(!mixer.play(sample, {.volume = 65537}));
}

void retail_samples() {
    const std::filesystem::path root = "build/port-assets/data";
    if (!std::filesystem::is_directory(root)) {
        std::cout << "Skipping retail samples (assets absent)\n";
        return;
    }
    headless::PosixCaseInsensitiveVfs fs(root);
    AudioEngine mixer;
    CHECK(mixer.configure(22050, 2));
    u32 count = 0;
    auto check_group = [&](std::vector<formats::SoundGroupEntry>& group) {
        for (auto& entry : group) {
            auto sample = std::make_shared<Sample>(std::move(entry.sample));
            CHECK(mixer.play(sample, {.frequency = 22050}));
            // Unity pitch and a single voice select gain row 127 for each byte.
            std::vector<i16> pcm(((sample->length + 219) / 220) * 440);
            mixer.mix_frames(pcm);
            for (i32 i = 0; i < sample->length; ++i) {
                const i16 expected = i8(sample->pcm[i]) * 127;
                CHECK(pcm[2 * i] == expected && pcm[2 * i + 1] == expected);
            }
            ++count;
        }
    };
    for (auto dir : {"GENERAL/SOUND", "BALTAZAR/DATA/SOUND"}) {
        std::vector<formats::SoundBankGroup> bank;
        CHECK(formats::load_sample_bank(fs, dir, bank));
        for (auto& group : bank)
            check_group(group.samples);
    }
    for (auto dir : {"LEVELS", "CARS"}) {
        for (const auto& entry : fs.list_dir_entries(dir)) {
            if (!entry.is_directory) continue;
            const auto path = std::string(dir) + "/" + entry.name + "/SOUND";
            if (!fs.exists(path)) continue;
            std::vector<formats::SoundGroupEntry> group;
            CHECK(formats::load_sample_group(fs, path, group));
            check_group(group);
        }
    }
    std::cout << "Mixed " << count << " retail samples\n";
    CHECK(count == 131);
}

struct CdOutput final : hal::IAudioOutput {
    int fills = 0;
    void fill_audio(Engine&) override { ++fills; }
    int discarded = 0;
    void discard_queued_audio() override { ++discarded; }
    u32 sample_rate() const noexcept override { return 44100; }
    void submit_pcm_s16(std::span<const i16>) override {}
};

void silent_race() {
    if (!std::filesystem::is_directory("build/port-assets/data")) return;
    headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    headless::FixedStepClock clock(16);
    headless::HeadlessInputSource keys;
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.audio_device_failed = true;
    ctx.services.input = &keys;
    ctx.services.vfs = &files;
    Engine engine(ctx);
    CHECK(engine.init() && ctx.mixer.disabled());
    std::array<i16, 256> pcm{};
    for (int i = 0; i < 240 && !ctx.game.in_race; ++i) {
        if (i < 8) keys.push_key({28, !(i & 1)});
        CHECK(engine.tick());
        clock.advance();
        pcm.fill(999);
        engine.mix_audio(pcm);
        CHECK(std::ranges::all_of(pcm, [](auto sample) { return sample == 0; }));
    }
    CHECK(ctx.game.in_race && ctx.mixer.active_slots().empty());
    engine.shutdown();
    CdOutput output;
    ctx.services.audio_device_failed = false;
    ctx.services.audio = &output;
    CHECK(engine.init() && !ctx.mixer.disabled() && engine.tick());
    CHECK(ctx.mixer.tick_frames() == 441);
    engine.shutdown();
}

void menu_track_change() {
    headless::FixedStepClock clock(16);
    headless::HeadlessInputSource keys;
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.input = &keys;
    Engine engine(ctx);
    CHECK(engine.init());
    auto tick = [&] { clock.advance(); CHECK(engine.tick()); };
    tick();
    auto& menu = ctx.menu;
    menu.active_page = 11;
    menu.selected_item = 2;
    menu.values[11][2] = 8;
    ctx.cd.track_count = 5;
    tick();
    CHECK(menu.cd_track_limit == 5 && menu.values[11][2] == 8 && menu.pending_track_right);
    tick();
    CHECK(menu.values[11][2] == -1 && !menu.pending_track_right);
    menu.values[11][2] = 7;
    tick();
    keys.push_key({205, true});
    tick();
    CHECK(menu.values[11][2] == -1 && !menu.pending_track_right);
    // The frame callback still limits the track during the return fade.
    // Input remains delayed through 1312.56. The next tick releases the
    // queued Right even with several control steps left on the counter.
    ctx.intro.started = true;
    ctx.intro.elapsed = 1311.5;
    menu.control_delay = 400;
    menu.values[11][2] = 9;
    ctx.cd.track_count = 4;
    keys.push_key({205, false});
    tick();
    CHECK(menu.cd_track_limit == 4 && menu.pending_track_right && menu.control_delay > 0);
    tick();
    CHECK(ctx.intro.elapsed > 1312.56 && !menu.control_delay);
    CHECK(menu.values[11][2] == -1 && !menu.pending_track_right);
    engine.shutdown();
}

void menu_lifetime() {
    if (!std::filesystem::is_directory("build/port-assets/data")) return;
    headless::PosixCaseInsensitiveVfs files("build/port-assets/data");
    headless::FixedStepClock clock(16);
    headless::HeadlessInputSource keys;
    CdOutput output;
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.audio = &output;
    ctx.services.input = &keys;
    ctx.services.vfs = &files;
    Engine engine(ctx);
    CHECK(engine.init());
    ctx.intro.requested = true;
    CHECK(engine.tick());
    auto& banks = ctx.menu_samples;
    for (int slot = 0; slot < 4; ++slot) CHECK(banks.get(0, 0, slot));
    CHECK(!banks.load_bank(files, "BALTAZAR/DATA/SOUND", 8));
    std::weak_ptr<const Sample> intro = banks.get(0, 0, 3);
    auto tick = [&] { clock.advance(); CHECK(engine.tick()); };
    keys.push_key({28, true});
    tick();
    keys.push_key({28, false});
    for (int i = 0; i < 90 && !ctx.intro.started; ++i) tick();
    CHECK(ctx.intro.started && ctx.mixer.active_slots().size() == 2);
    for (auto handle : ctx.intro.voices) {
        auto v = ctx.mixer.resolve(handle);
        CHECK(v && v->sample == intro.lock() && v->volume == 65000 && v->frequency == 22050);
    }
    std::vector<i16> pcm(2 * ctx.mixer.tick_frames());
    ctx.menu.values[11][1] = 0;
    output.fills = 0;
    tick();
    // Preview keeps the flag captured on entry. The live update and flip
    // calls are both muted, including any intermediate decode calls.
    CHECK(output.fills == 1);
    engine.mix_audio(pcm);
    CHECK(std::ranges::all_of(pcm, [](auto sample) { return !sample; }));
    ctx.menu.values[11][1] = 10;
    output.fills = 0;
    tick();
    CHECK(output.fills >= 2);
    for (int i = 0; i < 200; ++i) {
        engine.mix_audio(pcm);
        if (std::ranges::any_of(pcm, [](auto sample) { return sample != 0; })) break;
    }
    CHECK(std::ranges::any_of(pcm, [](auto sample) { return sample != 0; }));
    engine.mix_audio(std::span(pcm).first(2));
    keys.push_key({1, true});
    tick();
    CHECK(output.discarded == 1 && !banks.get(0, 0, 3));
    engine.mix_audio(pcm);
    CHECK(std::ranges::all_of(pcm, [](auto sample) { return !sample; }));
    CHECK(intro.expired() && banks.get(0, 0, 0));
    engine.shutdown();
    CHECK(!banks.get(0, 0, 0));
    CHECK(engine.init() && engine.tick() && banks.get(0, 0, 3));
    engine.shutdown();
}

constexpr auto toc = "build/port-assets/toc.json";

void compare_disc(const std::filesystem::path& path) {
    std::ifstream image(path, std::ios::binary);
    // The retail CUE's track 02 INDEX 01 is at file sector 25390. The
    // kernel TOC adds the lead-in and the synthetic data-to-audio pregap.
    CHECK(image.seekg(25390LL * 2352));
    headless::TocCdAudio cd;
    CHECK(cd.load_toc_json(toc));
    EngineContext ctx;
    CdOutput output;
    ctx.services.cd_audio = &cd;
    ctx.services.audio = &output;
    Engine engine(ctx);
    CHECK(engine.init() && engine.play_cd_range(2, 8));
    const i64 length = i64(cd.total_length_frames() - cd.current_frame()) * 588;
    std::array<i16, 8192> block{};
    std::array<char, 16384> bytes{};
    for (i64 pos = 0; pos < length;) {
        const auto frames = std::min<i64>(block.size() / 2, length - pos);
        auto pcm = std::span(block).first(2 * frames);
        CHECK(cd.is_playing());
        engine.mix_audio(pcm);
        CHECK(image.read(bytes.data(), frames * 4));
        for (std::size_t i = 0; i < pcm.size(); ++i) {
            const u16 expected = u8(bytes[2 * i]) | (u16(u8(bytes[2 * i + 1])) << 8);
            if (u16(pcm[i]) != expected)
                throw std::runtime_error("CD mismatch at stereo frame " + std::to_string(pos + i / 2));
        }
        pos += frames;
    }
    CHECK(!cd.is_playing() && !engine.resume_cd() && cd.current_track() == 8);
    CHECK(cd.current_frame() == cd.total_length_frames() - 1);
    CHECK(image.peek() == std::char_traits<char>::eof());
    std::cout << "Matched " << length << " stereo frames against the disc image\n";
}

void cd_playback() {
    {
        headless::TocCdAudio audio;
        audio.set_tracks({{1, false, {0, 2, 0}, 150, 2}, {2, false, {0, 2, 2}, 152, 2}}, 154);
        EngineContext context;
        context.services.cd_audio = &audio;
        Engine player(context);
        CHECK(player.init() && player.play_whole_cd());
        std::array<i16, 4 * 1176> pcm{};
        audio.mix_into(pcm, 44100);
        CHECK(!audio.is_playing() && audio.current_frame() == 153 && audio.current_track() == 2);
        player.shutdown();
    }
    if (!std::filesystem::exists(toc)) return;
    headless::TocCdAudio cd;
    CHECK(cd.load_toc_json(toc));
    CdOutput output;
    EngineContext ctx;
    ctx.services.cd_audio = &cd;
    ctx.services.audio = &output;
    Engine engine(ctx);
    CHECK(engine.init() && ctx.cd.track_count == 8);
    CHECK(ctx.cd.current_track == 0 && ctx.cd.position.minutes == 127 && !ctx.cd.elapsed_frames);
    CHECK(!engine.resume_cd() && !cd.seek_frame(ctx.cd.current_frame));
    CHECK(engine.seek_cd_track(1) && ctx.cd.current_frame == 150 && ctx.cd.current_track == 1);
    CHECK(engine.init_cd_tracks() && ctx.cd.track_lengths[8] == 1052);
    constexpr i32 starts[] = {150, 150, 25690, 48649, 80187, 102946, 123697, 145526, 170732, 171784};
    CHECK(std::equal(std::begin(starts), std::end(starts), ctx.cd.track_start_frames.begin()));
    if (!std::filesystem::exists("build/port-assets/music/track02.flac")) {
        CHECK(!engine.play_cd_track(2));
        std::cout << "Skipping CD playback (music absent)\n";
        return;
    }
    CHECK(!engine.seek_cd_track(0) && !engine.play_cd_track(1) && !engine.play_cd_range(2, 9));
    CHECK(!cd.seek_frame(-1) && !cd.seek_frame(cd.total_length_frames()));
    for (int t = 2; t <= 8; ++t) {
        CHECK(engine.seek_cd_track(t) && !ctx.cd.is_playing);
        const auto start = ctx.cd.track_start_frames[t];
        CHECK(ctx.cd.current_track == t && ctx.cd.position.to_frames() == start && !ctx.cd.elapsed_frames);
        CHECK(engine.play_cd_track(t));
        std::array<i16, 1176> pcm{};
        engine.mix_audio(std::span(pcm).first(214));
        engine.stop_cd();
        CHECK(!cd.is_playing() && ctx.cd.current_frame == start);
        std::array<i16, 256> silent{};
        silent.fill(1);
        engine.mix_audio(silent);
        CHECK(std::ranges::all_of(silent, [](auto x) { return !x; }));
        CHECK(engine.resume_cd());
        engine.mix_audio(std::span(pcm).subspan(214));
        CHECK(ctx.cd.current_frame == start + 1 && ctx.cd.elapsed.to_frames() == 1);
        CHECK(cd.play_range(start, start));
        std::array<i16, 1176> again{};
        engine.mix_audio(again);
        CHECK(pcm == again && !ctx.cd.is_playing && !cd.resume());
        if (t == 8) continue;
        const auto next = ctx.cd.track_start_frames[t + 1];
        CHECK(cd.play_range(next - 150, next));
        std::vector<i16> gap(150 * 1176);
        engine.mix_audio(gap);
        CHECK(std::ranges::all_of(gap, [](auto x) { return !x; }));
        CHECK(ctx.cd.current_track == t + 1 && ctx.cd.current_frame == next && ctx.cd.elapsed_frames == 0);
    }
    const auto start = ctx.cd.track_start_frames[2] + 750;
    CHECK(cd.play_range(start, start + 74));
    std::vector<i16> whole(96000), split(96000);
    cd.mix_into(whole, 48000);
    CHECK(!cd.is_playing() && std::ranges::any_of(whole, [](auto n) { return n != 0; }));
    CHECK(cd.play_range(start, start + 74));
    for (std::size_t i = 0; i < split.size(); i += 514)
        cd.mix_into(std::span(split).subspan(i, std::min<std::size_t>(514, split.size() - i)), 48000);
    CHECK(!cd.is_playing() && whole == split);
    // The drive keeps advancing across mute, including the fractional sample phase.
    CHECK(cd.play_range(start, start + 74) && cd.set_audio_enabled(false));
    std::ranges::fill(split, 123);
    cd.mix_into(std::span(split).first(31022), 48000);
    CHECK(cd.is_playing() && cd.current_frame() > start);
    CHECK(std::ranges::all_of(std::span(split).first(31022), [](auto n) { return n == 123; }));
    CHECK(cd.set_audio_enabled(true));
    std::fill(split.begin() + 31022, split.end(), 0);
    cd.mix_into(std::span(split).subspan(31022), 48000);
    CHECK(std::equal(split.begin() + 31022, split.end(), whole.begin() + 31022));
    // Music adds to the effects bus without wrapping at either signed limit.
    CHECK(cd.play_range(start, start + 74));
    auto mixed = whole;
    for (auto& n : mixed)
        n = n > 0 ? 32767 : -32768;
    cd.mix_into(mixed, 48000);
    for (std::size_t i = 0; i < mixed.size(); ++i)
        CHECK(mixed[i] == (whole[i] > 0 ? 32767 : -32768));
    headless::HeadlessInputSource input;
    ctx.services.input = &input;
    input.push_key({28, true});
    CHECK(engine.tick() && ctx.menu.active_page == 23);
    input.push_key({28, false});
    ctx.menu.values[11][2] = 2;
    CHECK(engine.tick() && ctx.cd.current_track == 2);
    CHECK(cd.play_range(start, start + 74));
    ctx.menu.values[11][0] = 0;
    CHECK(engine.tick() && cd.is_playing());
    std::ranges::fill(split, 0);
    cd.mix_into(std::span(split).first(48000), 48000);
    CHECK(std::ranges::all_of(split, [](auto n) { return !n; }));
    const auto muted_frame = cd.current_frame();
    ctx.menu.values[11][0] = 1;
    CHECK(engine.tick() && cd.current_frame() == muted_frame);
    cd.mix_into(std::span(split).subspan(48000), 48000);
    CHECK(std::equal(split.begin() + 48000, split.end(), whole.begin() + 48000));
    engine.shutdown();
}
void adjust_loop() {
    auto mixer = fixture(44100, 6);
    auto handle = (255u << 16) | 1;
    std::vector<i16> pcm(mixer.tick_frames() * 2);
    mixer.mix_frames(pcm);
    auto old = *mixer.resolve(handle);
    CHECK(!mixer.adjust(handle + 1, 30000, 1));
    CHECK(!mixer.adjust(handle, 0, 1));
    CHECK(!mixer.adjust(handle, 160001, 1));
    CHECK(!mixer.adjust(handle, 30000, 65537));
    CHECK(mixer.adjust(handle, 30000, 12000));
    auto v = mixer.resolve(handle);
    CHECK(v->position_int == old.position_int && v->position_frac == old.position_frac);
    CHECK(v->frequency == 30000 && v->volume == 12000);
    CHECK(mixer.stop(handle) && !mixer.adjust(handle, 22000, 1));
}

void scenery_voices() {
    RaceWorldState w;
    auto mixer = fixture(44100, 6);
    w.settings.game_mode = 1;
    w.racers.resize(2);
    w.scene.placements.resize(4);
    w.track.animations.offsets = {-1, 0, -1, 2};
    for (int i = 0; i < 4; ++i) {
        w.scene.doppler.push_back({i, 0});
        w.sounds.scenery_voices.push_back((u32(255 - i) << 16) | 1);
    }
    auto& a = w.racers[0];
    auto& b = w.racers[1];
    while (std::cin >> w.track.index >> w.settings.game_splitscreen >> w.settings.obstacles_enabled >>
           w.timing.finish >> w.results.angle >> w.results.leader >> a.has_quit_or_finished >>
           b.has_quit_or_finished >> a.pos_x >> a.pos_z >> b.pos_x >> b.pos_z) {
        for (auto& d : w.scene.placements) std::cin >> d.position[0] >> d.position[2];
        for (auto handle : w.sounds.scenery_voices) CHECK(mixer.adjust(handle, 11000, 12345));
        w.update_scenery_volumes(mixer);
        for (auto handle : w.sounds.scenery_voices) {
            const auto* voice = mixer.resolve(handle);
            CHECK(voice && voice->frequency == 11000);
            std::cout << voice->volume << ' ';
        }
        std::cout << '\n';
    }
}

void request_cases() {
    auto print = [](const RdSoundRequest& r) {
        std::cout << r.bank_index << ' ' << r.group_index << ' ' << r.sample_index << ' '
                  << r.loop_remaining << ' ' << r.volume << ' ' << r.frequency << ' '
                  << r.priority_bias << ' ' << r.retention_mode << ' ';
    };
    RdSoundRequest r{-1, -1, -1, -1, -1, -1, -1, -1};
    std::cout << rd_init_request(&r) << ' ';
    print(r);
    std::cout << '\n';
    int slot, old, rate, disabled;
    while (std::cin >> slot >> old >> rate >> disabled >> r.bank_index >> r.group_index >> r.sample_index
                    >> r.loop_remaining >> r.volume >> r.frequency >> r.priority_bias >> r.retention_mode) {
        i32 master = 123;
        std::cout << rd_master_volume(&master, r.volume, disabled) << ' ' << master << ' ';
        RdSoundRequest out{};
        auto capture = [](void* context, const RdSoundRequest* request) -> i32 {
            *static_cast<RdSoundRequest*>(context) = *request;
            return 98765;
        };
        RdListeners listeners{};
        std::cout << rd_spatial_sound(&listeners, &r, 0, 0, capture, &out) << ' ';
        print(out);
        std::array<i16, 256> ids{};
        ids.at(slot) = i16(old);
        const auto handle = rd_voice_start(&r, rate, slot, &ids.at(slot), &out);
        std::cout << u32(handle) << ' ' << ids[slot] << ' ' << out.volume << ' ' << out.frequency
                  << ' ' << out.loop_remaining << ' ' << out.priority_bias << ' ' << out.retention_mode;
        for (auto h : {handle, handle ^ 1, 0})
            std::cout << ' ' << rd_voice_slot(h, 1, disabled, ids.data());
        std::cout << '\n';
    }
    CHECK(std::cin.eof());
}

void listener_cases() {
    RaceWorldState w;
    w.racers.resize(3);
    w.wheel_surfaces.resize(3);
    w.sounds.cars.resize(3);
    // Keep the two listeners distinct from the source. Enable a ghost
    // simultaneously to test its separate distance and camera rules.
    w.results.leader = 2;
    w.settings.game_mode = 2;
    w.replay.parts[0].runtime_state = 1;
    w.sounds.ghost_voice = (251u << 16) | 1;
    auto& channels = w.sounds.cars[0];
    channels.engine = {(255u << 16) | 1, (254u << 16) | 1};
    channels.road = {(253u << 16) | 1, (252u << 16) | 1};
    auto mixer = fixture(44100, 6);
    for (int k = 0; k < 4; ++k)
        for (int j = 0; j < 200; ++j)
            channels.curves.curves[k][j] = (j * 3 + k * 11) % 90;
    auto& r = w.racers[0];
    auto& second = w.racers[1];
    auto& leader = w.racers[2];
    auto& ghost = w.replay.parts[0].position;
    AudioEngine fx;
    auto sample = std::make_shared<Sample>();
    sample->length = 4;
    sample->pcm.resize(4);
    CHECK(w.sounds.banks.store(0, 3, 1, sample));
    int volume;
    while (std::cin >> w.track.index >> w.results.angle >> w.timing.finish >> r.has_quit_or_finished >>
           second.has_quit_or_finished >> r.follow_finished >> w.settings.game_splitscreen >>
           w.timing.merged_view >> leader.pos_x >> leader.pos_z >> second.pos_x >> second.pos_z >>
           r.pos_x >> r.pos_z >> r.rpm >> r.speed_metric >> w.wheel_surfaces[0][2].hit.material >>
           r.wrecked >> r.rolling >> r.submerged >> r.airborne >> ghost[0] >> ghost[2] >> volume) {
        CHECK(mixer.adjust(channels.engine[0], 12345, 0));
        CHECK(mixer.adjust(channels.engine[1], 23456, 0));
        w.update_car_audio(0, mixer);
        for (int k = 0; k < 4; ++k) {
            const auto* v = mixer.resolve(k < 2 ? channels.engine[k] : channels.road[k - 2]);
            CHECK(v);
            std::cout << v->volume << ' ' << v->frequency << ' ';
        }
        const auto* opponent = mixer.resolve(w.sounds.ghost_voice);
        CHECK(opponent && opponent->frequency == 22000);
        CHECK(fx.configure(44100, 6));
        const auto handle = w.play_spatial(fx, 0, 3, 1, 0, volume, 22000, 0, r.pos_x, r.pos_z);
        const auto* effect = fx.resolve(handle);
        CHECK(effect && effect->frequency == 22000);
        std::cout << opponent->volume << ' ' << effect->volume << '\n';
    }
    CHECK(std::cin.eof());
}

void race_voices() {
    RaceWorldState w;
    w.racers.resize(2);
    w.physics.resize(2);
    w.wheel_surfaces.resize(2);
    w.sounds.cars.resize(2);
    auto mixer = fixture(44100, 6);
    auto& car = w.sounds.cars[1];
    car.engine = {(255u << 16) | 1, (254u << 16) | 1};
    int i = 0;
    for (int value : {5, 40, 2, 30})
        car.curves.curves[i++].fill(value);
    auto& r = w.racers[1];
    int split, mute;
    while (std::cin >> r.pos_x >> r.pos_z >> w.racers[0].pos_x >> w.racers[0].pos_z >> r.rpm >> split >>
           mute) {
        w.settings.game_splitscreen = split;
        r.wrecked = mute;
        w.update_car_audio(1, mixer);
        for (auto handle : car.engine) {
            auto* v = mixer.resolve(handle);
            std::cout << v->volume << ' ' << v->frequency << ' ';
        }
        std::cout << '\n';
    }
}
void bank_sequence() {
    std::vector<int> released;
    SampleBanks banks;
    int op, bank, group, slot, token;
    while (std::cin >> op >> bank >> group >> slot >> token) {
        released.clear();
        int result = 0;
        switch (op) {
        case 0: banks.clear(); result = 1; break;
        case 1: result = banks.reset_bank(bank); break;
        case 2: result = banks.reset_group(bank, group); break;
        case 3: {
            std::shared_ptr<Sample> sample(new Sample, [&](Sample* p) {
                released.push_back(p->length);
                delete p;
            });
            sample->length = token;
            result = banks.store(bank, group, slot, std::move(sample));
            break;
        }
        case 4: result = banks.erase(bank, group, slot); break;
        case 5: result = banks.erase_group(bank, group); break;
        case 6: result = banks.erase_bank(bank); break;
        case 7: result = bool(banks.get(bank, group, slot)); break;
        default: throw std::runtime_error("bank operation");
        }
        auto sample = banks.get(bank, group, slot);
        std::cout << result << ' ' << (sample ? sample->length : 0);
        for (int id : released) std::cout << ' ' << id;
        std::cout << '\n';
    }
}

void bank_lifetime() {
    SampleBanks banks;
    AudioEngine mixer;
    CHECK(mixer.configure(44100, 6));
    auto sample = std::make_shared<Sample>();
    sample->length = 128;
    sample->pcm.assign(128, 90);
    std::weak_ptr<Sample> previous = sample;
    CHECK(!banks.store(8, 0, 0, sample) && !banks.store(0, 128, 0, sample));
    CHECK(!banks.store(0, 0, 16, sample) && !banks.get(-1, 0, 0));
    CHECK(!banks.reset_bank(8) && !banks.reset_group(7, -1));
    CHECK(banks.store(7, 127, 15, std::move(sample)));
    auto handle = mixer.play(banks.get(7, 127, 15));
    CHECK(handle);
    CHECK(banks.store(7, 127, 15, std::make_shared<Sample>()));
    banks.clear();
    CHECK(!previous.expired() && mixer.resolve(handle));
    std::array<i16, 1764> pcm{};
    mixer.mix_frames(pcm);
    CHECK(std::ranges::any_of(pcm, [](auto v) { return v != 0; }));
    CHECK(previous.expired());
}

void music_dir_and_multiformat() {
    namespace fs = std::filesystem;
    const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
    const fs::path root =
        (scratch && *scratch ? fs::path(scratch) : fs::temp_directory_path()) /
        "rd_music_dir_multiformat_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(p, e);
        }
    } cleanup{root};

    auto write_tone = [](const fs::path& path, int format, int rate, int channels, int frames) {
        SF_INFO info{};
        info.samplerate = rate;
        info.channels = channels;
        info.format = format;
        SNDFILE* sf = sf_open(path.c_str(), SFM_WRITE, &info);
        CHECK(sf != nullptr);
        std::vector<i16> samples(std::size_t(frames) * std::size_t(channels));
        for (int i = 0; i < frames; ++i) {
            const i16 val = i16(((i % 64) < 32) ? 6000 : -6000);
            for (int c = 0; c < channels; ++c)
                samples[std::size_t(i) * std::size_t(channels) + std::size_t(c)] = val;
        }
        CHECK(sf_writef_short(sf, samples.data(), frames) == frames);
        CHECK(sf_close(sf) == 0);
    };

    // Track 2: 44.1 kHz stereo WAV, Track 3: 44.1 kHz stereo OGG Vorbis,
    // Track 4: 44.1 kHz stereo FLAC, Track 5: 48 kHz mono WAV (resampling + mono upmix).
    write_tone(root / "track02.wav", SF_FORMAT_WAV | SF_FORMAT_PCM_16, 44100, 2, 4410);
    write_tone(root / "Track_03.ogg", SF_FORMAT_OGG | SF_FORMAT_VORBIS, 44100, 2, 4410);
    write_tone(root / "04.flac", SF_FORMAT_FLAC | SF_FORMAT_PCM_16, 44100, 2, 4410);
    write_tone(root / "ignition05.wav", SF_FORMAT_WAV | SF_FORMAT_PCM_16, 48000, 1, 4800);

    headless::TocCdAudio cd = headless::TocCdAudio::from_music_dir(root);
    CHECK(cd.probe_media());
    CHECK(cd.track_count() == 5);
    hal::CdTrackInfo t1{};
    CHECK(cd.query_track(1, t1) && t1.is_data);

    std::array<i16, 1024> buf{};
    for (i32 track = 2; track <= 5; ++track) {
        hal::CdTrackInfo info{};
        CHECK(cd.query_track(track, info) && !info.is_data && info.length_frames > 0);
        CHECK(cd.play_range(info.start_frame, info.start_frame + info.length_frames - 1));
        CHECK(cd.probe_media() && cd.is_playing() && cd.current_track() == track);
        std::ranges::fill(buf, 0);
        cd.mix_into(buf, 44100);
        CHECK(std::ranges::any_of(buf, [](i16 s) { return s != 0; }));
        if (track == 5) {
            for (std::size_t i = 0; i < buf.size(); i += 2) CHECK(buf[i] == buf[i + 1]);
        }
        CHECK(cd.close());
    }

    // Also verify toc.json mode resolves non-FLAC formats (.ogg / .wav) cleanly.
    const fs::path toc_dir = root / "with_toc";
    fs::create_directories(toc_dir / "music");
    write_tone(toc_dir / "music" / "track02.ogg", SF_FORMAT_OGG | SF_FORMAT_VORBIS, 44100, 2, 4410);
    {
        std::ofstream out(toc_dir / "toc.json");
        out << R"({"kernel_toc":{"leadout_frame":310,"tracks":[{"track":1,"frame":150,"type":"data"},{"track":2,"frame":300,"type":"audio"}]}})";
    }
    headless::TocCdAudio cd_toc(toc_dir / "toc.json");
    CHECK(cd_toc.probe_media() && cd_toc.track_count() == 2);
    CHECK(cd_toc.play_range(300, 309));
    std::ranges::fill(buf, 0);
    cd_toc.mix_into(buf, 44100);
    CHECK(std::ranges::any_of(buf, [](i16 s) { return s != 0; }));
    CHECK(cd_toc.close());

    // Emptying the music directory clears media_present() on the next probe.
    for (const auto& entry : fs::directory_iterator(root)) fs::remove_all(entry.path());
    CHECK(!cd.probe_media() && !cd.media_present() && cd.track_count() == 0);
}
void advance_voices_parity() {
    auto make_sample = [](i32 len, i32 loop_start, i32 loop_len, i32 rate) {
        auto s = std::make_shared<formats::SoundSampleData>();
        s->bits_per_sample = 8;
        s->sample_rate = rate;
        s->length = len;
        s->loop_start = loop_start;
        s->loop_length = loop_len;
        s->pcm.assign(std::size_t(len), 64u);
        formats::build_sample_envelope(*s);
        return s;
    };
    const auto loop_s = make_sample(4096, 512, 2048, 22050);
    const auto short_s = make_sample(1024, 0, 1024, 22050);

    AudioEngine ref, adv;
    CHECK(ref.configure(22050, 2, true, 5));
    CHECK(adv.configure(22050, 2, true, 5));
    CHECK(ref.tick_frames() == adv.tick_frames());
    CHECK(adv.voice_limit() == 2u);
    CHECK(adv.master_volume() == ref.master_volume());

    // Queue 3 voices (> limit 2) to verify priority sort, looping, and one-shot retirement.
    for (AudioEngine* m : {&ref, &adv}) {
        CHECK(m->play(loop_s, {50000, 22050, -1, 100, 0}) != 0);
        CHECK(m->play(short_s, {40000, 22050, 0, 50, 0}) != 0);
        CHECK(m->play(loop_s, {20000, 22050, 1, 10, 0}) != 0);
    }

    const u32 frames = ref.tick_frames();
    std::vector<i16> pcm(frames * 2u);
    for (int t = 0; t < 10; ++t) {
        ref.mix_frames(pcm);
        adv.advance_voices(frames);
        const auto ra = ref.active_slots();
        const auto aa = adv.active_slots();
        CHECK(ra.size() == aa.size());
        for (std::size_t i = 0; i < ra.size(); ++i) {
            CHECK(ra[i] == aa[i]);
            CHECK(ref.voice_generation(ra[i]) == adv.voice_generation(aa[i]));
            const auto& vr = ref.voice(ra[i]);
            const auto& va = adv.voice(aa[i]);
            CHECK(vr.frequency == va.frequency);
            CHECK(vr.loop_remaining == va.loop_remaining);
            if (vr.frequency != 0) {
                const i64 diff = i64(vr.position_int) - i64(va.position_int);
                CHECK(diff >= -16 && diff <= 16);
            }
        }
    }
    CHECK(adv.active_slots().size() < 3u); // Short one-shot retired.
    CHECK(adv.set_master_volume(32768));
    CHECK(adv.master_volume() == 32768);

    // Fragmented advance_voices() and discard_pending_frames() accumulator clearing.
    AudioEngine ref_frag, adv_frag;
    CHECK(ref_frag.configure(22050, 2, true, 5));
    CHECK(adv_frag.configure(22050, 2, true, 5));
    for (AudioEngine* m : {&ref_frag, &adv_frag}) {
        CHECK(m->play(loop_s, {50000, 22050, -1, 100, 0}) != 0);
        CHECK(m->play(short_s, {40000, 22050, 0, 50, 0}) != 0);
        CHECK(m->play(loop_s, {20000, 22050, 1, 10, 0}) != 0);
    }
    for (int t = 0; t < 4; ++t) ref_frag.mix_frames(pcm);
    const u32 total = 4u * frames;
    const u32 chunks[] = {frames / 3u, frames / 5u, frames / 7u};
    u32 fed = 0u;
    std::size_t ci = 0u;
    while (fed < total) {
        const u32 step = std::min(chunks[ci % std::size(chunks)], total - fed);
        adv_frag.advance_voices(step);
        fed += step;
        ++ci;
    }
    const auto rf = ref_frag.active_slots();
    const auto af = adv_frag.active_slots();
    CHECK(rf.size() == af.size() && !af.empty());
    for (std::size_t i = 0; i < rf.size(); ++i) {
        CHECK(rf[i] == af[i]);
        CHECK(ref_frag.voice_generation(rf[i]) == adv_frag.voice_generation(af[i]));
        const auto& vr = ref_frag.voice(rf[i]);
        const auto& va = adv_frag.voice(af[i]);
        CHECK(vr.frequency == va.frequency);
        CHECK(vr.loop_remaining == va.loop_remaining);
        if (vr.frequency != 0) {
            const i64 diff = i64(vr.position_int) - i64(va.position_int);
            CHECK(diff >= -16 && diff <= 16);
        }
    }
    const u8 slot = af[0];
    const u32 pos_before = adv_frag.voice(slot).position_int;
    adv_frag.advance_voices(frames - 1u);
    CHECK(adv_frag.voice(slot).position_int == pos_before);
    adv_frag.discard_pending_frames();
    adv_frag.advance_voices(1u);
    CHECK(adv_frag.voice(slot).position_int == pos_before);
    adv_frag.advance_voices(frames - 1u);
    CHECK(adv_frag.voice(slot).position_int != pos_before);
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--menu-music") {
        RdMenuMusic state{};
        i32 steps, language, enabled, mode;
        double intro;
        struct Drive { i32 playing, media; } drive;
        while (std::cin >> state.poll >> state.level >> state.mode >> steps >> language >> intro
                        >> enabled >> mode >> drive.playing >> drive.media) {
            rd_menu_music(&state, steps, 1, language, intro, enabled, mode,
                          [](void* context, RdMusicOp op, i32 arg) -> i32 {
                auto& cd = *static_cast<Drive*>(context);
                std::cout << int(op) << ' ' << arg << ' ';
                switch (op) {
                case RD_MUSIC_PLAYING: return cd.playing;
                case RD_MUSIC_MEDIA: return cd.media;
                case RD_MUSIC_INIT: return 5;
                case RD_MUSIC_RANDOM: return 16384;
                default: return 0;
                }
            }, &drive);
            std::cout << state.poll << ' ' << state.level << ' ' << state.mode << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--track-limit") {
        i32 tracks, selected, maximum;
        while (std::cin >> tracks >> selected >> maximum) {
            auto right = rd_menu_track_limit(tracks, selected, &maximum);
            std::cout << maximum << ' ' << right << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--cd-commands") {
        i32 starts[10] = {0, 150, 25690, 48649, 80187, 102946, 123697, 145526, 170732};
        i32 lengths[10] = {171784};
        RdCdTable table{8, starts, lengths};
        rd_cd_finish_table(table);
        for (auto n : starts) std::cout << n << ' ';
        for (auto n : lengths) std::cout << n << ' ';
        std::cout << '\n';
        // A shorter track distinguishes stored lengths from adjacent starts.
        lengths[4] -= 150;
        std::string op;
        i32 a, b;
        while (std::cin >> op >> a >> b) {
            if (op == "length") {
                i32 changed = -1;
                rd_cd_check_length(a, &b, &changed);
                std::cout << b << ' ' << changed << '\n';
            } else if (op == "parse") {
                std::string text;
                std::cin >> text;
                std::cout << rd_cd_parse_frames(text.c_str()) << ' ' << rd_cd_parse_packed(text.c_str()) << '\n';
            } else if (op == "format") {
                char text[] = "00/00/00!";
                std::cout << rd_cd_format(a, text) << ' ';
                std::cout.write(text, 9) << '\n';
            } else if (op == "enable") {
                struct Device { i32 value, success; } device{-1, !b};
                auto apply = [](void* result, i32 on) -> i32 {
                    auto& cd = *static_cast<Device*>(result);
                    cd.value = on;
                    return cd.success;
                };
                std::cout << rd_cd_set_audio(a, &device, apply) << ' ' << device.value << '\n';
            } else {
                RdCdRequest r{};
                i32 ok;
                if (op == "seek") ok = rd_cd_seek(table, &r, a);
                else if (op == "play") ok = rd_cd_track(table, &r, a);
                else if (op == "range") ok = rd_cd_range(table, &r, a, b);
                else if (op == "whole") ok = rd_cd_whole(table, &r);
                else return 1;
                std::cout << ok << ' ' << r.first << ' ' << r.last << ' ' << r.command << '\n';
            }
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-io") {
        struct Trace { int init, mix; };
        Trace trace{};
        RdMenuIO io{};
        io.context = &trace;
        io.call = [](void* p, RdMenuService op, i32 a, i32 b) -> i32 {
            auto& values = *static_cast<Trace*>(p);
            std::cout << op << ' ' << a << ' ' << b << ' ';
            if (op == RD_MENU_AUDIO_INIT) return values.init;
            if (op == RD_MENU_MIX) return values.mix;
            return 1;
        };
        while (std::cin >> io.mode >> io.skip >> io.enabled >> io.preview_audio >> trace.init >> trace.mix) {
            io.initialized = io.volume = -1;
            rd_menu_init_display(&io);
            rd_menu_flip(&io);
            const int update = rd_menu_update_audio(&io);
            const int poll = rd_menu_poll_audio(&io);
            rd_menu_init_audio(&io);
            std::cout << update << ' ' << poll << ' ' << io.skip << ' ' << io.width << ' ' << io.height
                      << ' ' << io.depth << ' ' << io.buffers << ' ' << io.center << ' ' << io.zoom
                      << ' ' << io.sound.latency_ticks << ' ' << io.sound.channels << ' ' << io.sound.max_voices
                      << ' ' << io.initialized << ' ' << io.enabled << ' ' << io.volume << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--menu-audio") {
        auto submit = [](void*, const RdMenuRequest* r) -> i32 {
            std::cout << r->bank_index << ' ' << r->group_index << ' ' << r->sample_index << ' '
                      << r->loop_remaining << ' ' << r->volume << ' ' << r->frequency << ' '
                      << r->priority_bias << ' ' << r->retention_mode << ' ';
            return 0x123456;
        };
        int enabled, group, slot, volume, frequency;
        while (std::cin >> enabled >> group >> slot >> volume >> frequency)
            std::cout << rd_menu_play_sound(enabled, group, slot, volume, frequency, submit, nullptr) << '\n';
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--banks") {
        bank_sequence();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--channels") {
        int mask, bits, stereo, sign, count, offset;
        while (std::cin >> mask >> bits >> stereo >> sign >> count >> offset) {
            MixerScratch scratch;
            scratch.frames = 19;
            for (int i = 0; i < 57; ++i) scratch.data.push_back(i16(i * 9719 + 32768));
            for (int i = 0; i < 3; ++i) scratch.clean[i] = (mask >> i) & 1;
            std::array<u8, 80> dst;
            dst.fill(0xa5);
            std::cout << scratch.convert(dst.data() + 1, count, offset, bits, stereo, sign);
            scratch.clear();
            for (auto byte : dst) std::cout << ' ' << int(byte);
            for (auto flag : scratch.clean) std::cout << ' ' << flag;
            for (auto sample : scratch.data) std::cout << ' ' << sample;
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--kernel") {
        u32 rate, frequency;
        i32 volume, master, start, length, loops;
        while (std::cin >> rate >> frequency >> volume >> master >> start >> length >> loops) {
            AudioEngine engine;
            CHECK(engine.configure(rate, 2) && engine.set_master_volume(master));
            auto sample = std::make_shared<Sample>();
            sample->length = 613;
            sample->loop_start = start;
            sample->loop_length = length;
            for (int i = 0; i < 613; ++i) sample->pcm.push_back(u8(i * 73 + 203));
            auto handle = engine.play(sample, {volume, frequency, loops});
            std::vector<i16> pcm(engine.tick_frames() * 2);
            engine.mix_frames(pcm);
            const auto* v = engine.resolve(handle);
            CHECK(v);
            std::cout << v->position_int << ' ' << v->position_frac << ' ' << v->frequency << ' '
                      << u32(v->loop_remaining);
            for (u32 i = 0; i < pcm.size(); i += 2) {
                CHECK(pcm[i] == pcm[i + 1]);
                std::cout << ' ' << pcm[i];
            }
            std::cout << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--pool-pressure") {
        pool_pressure();
        return 0;
    }
    if (argc == 4 && std::string_view(argv[1]) == "--ticks") {
        ticks(std::stoul(argv[2]), std::stoul(argv[3]), true);
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--disc-image") {
        compare_disc(argv[2]);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--scenery-voices") {
        scenery_voices();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--listeners") {
        listener_cases();
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--sound-system") {
        struct Driver { int fail, locks; } driver{};
        auto service = [](void* ctx, RdSoundOp op) -> i32 {
            auto& d = *static_cast<Driver*>(ctx);
            std::cout << int(op) << ' ';
            if (op == RD_OUTPUT_LOCK) return d.locks-- > 0;
            return d.fail != op;
        };
        int initial, disabled, rate;
        RdSoundConfig config{};
        while (std::cin >> initial >> disabled >> driver.fail >> driver.locks >> rate >>
               config.latency_ticks >> config.channels >> config.max_voices) {
            RdSoundState state{};
            state.initialized = initial;
            state.disabled = disabled;
            std::ranges::fill(state.generations, -13);
            auto start = rd_sound_init(&state, &config, rate, service, &driver);
            auto mix = rd_sound_mix(&state, service, &driver);
            auto initialized = state.initialized;
            auto stop = rd_sound_shutdown(&state, service, &driver);
            std::cout << start << ' ' << mix << ' ' << initialized << ' ' << stop << ' '
                      << state.initialized << ' ' << state.disabled << ' ' << state.latency << ' '
                      << state.channels << ' ' << state.voices << ' ' << state.mixer_channels << ' '
                      << state.rate << ' ' << state.bits << ' ' << state.flags << ' ' << state.tick << ' '
                      << state.output << ' ' << std::ranges::count(state.generations, 0) << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--voice-cursor") {
        u32 frequency, pos, frac, divisor, alias;
        while (std::cin >> frequency >> pos >> frac >> divisor >> alias) {
            auto high = rd_audio_mul_high(pos, frac);
            auto step = rd_voice_cursor(frequency, &pos, alias ? &pos : &frac, divisor);
            std::cout << high << ' ' << step << ' ' << pos << ' ' << frac << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--volume-table") {
        std::array<i16, 128 * 256> table{};
        i32 step;
        while (std::cin >> step) {
            rd_volume_table(table.data(), step);
            std::cout.write(reinterpret_cast<const char*>(table.data()), sizeof(table));
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--device") {
        int resume, initialized, disabled;
        while (std::cin >> resume >> initialized >> disabled) {
            int calls = 0;
            auto action = [](void* p) { ++*static_cast<int*>(p); };
            auto fn = resume ? rd_resume_sound : rd_suspend_sound;
            const int result = fn(&initialized, disabled, action, &calls);
            std::cout << result << ' ' << initialized << ' ' << calls << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--requests") {
        request_cases();
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--retail-mix") {
        // Play 5 retail samples (WAV, PAT, XI) at 22050 Hz and 44100 Hz (limit=8) for 20 ticks,
        // changing master volume on tick 5 and stopping voice 2 on tick 10.
        headless::PosixCaseInsensitiveVfs vfs(std::filesystem::path(argv[2]) / "data");
        struct Spec {
            const char* path;
            char kind;
            i32 volume, freq, loops, prio, retain;
        };
        const Spec specs[] = {
            {"BALTAZAR/DATA/SOUND/0_GRP0/0_SEL.WAV", 'W', 65536, 22050, 0, 0, 0},
            {"CARS/COOPER/SOUND/00_A.WAV", 'W', 57344, 18500, -1, 1, 0},
            {"CARS/COP/SOUND/00_A.PAT", 'P', 49152, 24000, 3, -1, 0},
            {"GENERAL/SOUND/BOOST/03_SIREN.PAT", 'P', 40960, 22050, 2, 0, 1},
            {"GENERAL/SOUND/SKID/00_S_ASF.XI", 'X', 32768, 22050, -1, 0, 0},
        };
        std::vector<std::shared_ptr<Sample>> loaded;
        for (const auto& sp : specs) {
            std::vector<u8> raw;
            CHECK(vfs.read_file(sp.path, raw));
            auto s = std::make_shared<Sample>();
            bool ok = sp.kind == 'W' ? formats::decode_wav_sample(raw, *s)
                    : sp.kind == 'P' ? formats::decode_pat_sample(raw, *s)
                                     : formats::decode_xi_sample(raw, *s);
            CHECK(ok);
            loaded.push_back(std::move(s));
        }
        for (u32 rate : {22050u, 44100u}) {
            AudioEngine mixer;
            CHECK(mixer.configure(rate, 8));
            std::array<u32, 5> handles{};
            for (std::size_t i = 0; i < 5; ++i) {
                handles[i] = mixer.play(loaded[i], {specs[i].volume, u32(specs[i].freq), specs[i].loops,
                                                    specs[i].prio, specs[i].retain != 0});
                CHECK(handles[i] != 0);
            }
            const std::size_t frames = rate / 100u;
            std::vector<i16> pcm(frames * 2u);
            for (int tick = 0; tick < 20; ++tick) {
                if (tick == 5) CHECK(mixer.set_master_volume(48325));
                if (tick == 10) CHECK(mixer.stop(handles[2]));
                mixer.mix_frames(pcm);
                std::cout.write(reinterpret_cast<const char*>(pcm.data()), std::streamsize(pcm.size() * 2u));
            }
        }
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--cdda-check") {
        const std::filesystem::path assets(argv[2]);
        headless::TocCdAudio cd(assets / "toc.json");
        CHECK(cd.probe_media());
        CHECK(cd.track_count() == 8);
        std::array<i16, 2048> mixed{}, direct{};
        for (i32 track = 2; track <= 8; ++track) {
            hal::CdTrackInfo info{};
            CHECK(cd.query_track(track, info) && !info.is_data);
            const auto flac = assets / "music" / ((track < 10 ? "track0" : "track") + std::to_string(track) + ".flac");
            const i32 offset_frames = std::min(info.length_frames / 2, 75 * 5);
            const i64 offset_samples = i64(offset_frames) * (44100 / 75);
            SF_INFO sfinfo{};
            SNDFILE* sf = sf_open(flac.c_str(), SFM_READ, &sfinfo);
            CHECK(sf != nullptr && sfinfo.channels == 2 && sfinfo.samplerate == 44100);
            CHECK(sf_seek(sf, offset_samples, SEEK_SET) == offset_samples);
            CHECK(sf_readf_short(sf, direct.data(), 1024) == 1024);
            sf_close(sf);

            CHECK(cd.play_range(info.start_frame + offset_frames, info.start_frame + info.length_frames - 1));
            std::ranges::fill(mixed, 0);
            cd.mix_into(mixed, 44100);
            CHECK(mixed == direct);
            CHECK(std::ranges::any_of(mixed, [](i16 s) { return s != 0; }));

            // Also verify resampling into 22050 Hz output stays non-zero and advances frame cursor.
            std::ranges::fill(mixed, 0);
            cd.mix_into(mixed, 22050);
            CHECK(std::ranges::any_of(mixed, [](i16 s) { return s != 0; }));
            CHECK(cd.current_track() == track && cd.is_playing());
            CHECK(cd.close() && !cd.is_playing() && cd.current_track() == 0);
        }
        std::cout << "Verified all 7 CD-DA FLAC tracks (tracks 2-8) bit-exact at 44100 Hz and resampled at 22050 Hz\n";
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--race-voices") {
        race_voices();
        return 0;
    }
    CHECK(argc == 1);
    bank_lifetime();
    silent_race();
    menu_track_change();
    menu_lifetime();
    adjust_loop();
    cd_playback();
    CHECK(ticks(22050, 2, false) == 2148116275u);
    CHECK(ticks(44100, 3, false) == 3504599854u);
    CHECK(ticks(48000, 8, false) == 2281770309u);
    lifecycle();
    short_loop_overrun();
    fragmented_output();
    retail_samples();
    music_dir_and_multiformat();
    advance_voices_parity();
    {
        headless::TocCdAudio cd;
        cd.set_tracks({{1, true, hal::CdMsf::from_frames(150), 150, 100},
                       {2, false, hal::CdMsf::from_frames(250), 250, 100}},
                      350);
        CHECK(cd.play_range(250, 349));
        CHECK(cd.is_playing());
        CHECK(cd.close());
        CHECK(!cd.is_playing());
        CHECK(cd.current_track() == 0);
        struct SpyCd final : hal::ICdAudio {
            bool closed = false;
            bool media_present() const noexcept override { return false; }
            i32 track_count() const noexcept override { return 0; }
            i32 total_length_frames() const noexcept override { return 0; }
            bool query_track(i32, hal::CdTrackInfo&) const noexcept override { return false; }
            i32 current_frame() const noexcept override { return 0; }
            i32 current_track() const noexcept override { return 0; }
            bool is_playing() const noexcept override { return false; }
            bool set_audio_enabled(bool) override { return true; }
            bool seek_frame(i32) override { return false; }
            bool play_range(i32, i32) override { return false; }
            bool resume() override { return false; }
            void mix_into(std::span<i16>, u32) override {}
            void stop() override {}
            bool close() override { closed = true; return true; }
        } spy;
        EngineContext ctx;
        ctx.services.cd_audio = &spy;
        Engine engine(ctx);
        bool saw_close = false;
        engine.on_entry = [&](std::string_view name, u32) {
            if (name == "Audio_CloseCD") saw_close = true;
        };
        engine.shutdown();
        CHECK(spy.closed && saw_close);
    }
    std::cout << "Audio mixer tests passed\n";
}
