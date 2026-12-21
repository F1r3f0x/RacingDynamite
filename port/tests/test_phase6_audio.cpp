#include "headless_backend.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <rd/core/engine.hpp>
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
        mixer.mix_frames(pcm);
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
} // namespace

int main(int argc, char** argv) {
    if (argc == 4 && std::string_view(argv[1]) == "--ticks") {
        ticks(std::stoul(argv[2]), std::stoul(argv[3]), true);
        return 0;
    }
    CHECK(argc == 1);
    CHECK(ticks(22050, 2, false) == 2148116275u);
    CHECK(ticks(44100, 3, false) == 3504599854u);
    CHECK(ticks(48000, 8, false) == 2281770309u);
    lifecycle();
    fragmented_output();
    retail_samples();
    std::cout << "Audio mixer tests passed\n";
}
