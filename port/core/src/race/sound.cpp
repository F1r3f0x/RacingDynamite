#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
constexpr const char* directories[] = {"COOPER", "PORSCHE", "JEEP",  "COP",   "MUSTANG", "SCHOOL",
                                       "VAN",    "VW",      "TRUCK", "DODGE", "NASCAR"};

bool load_group(hal::IFileSystem& fs, const std::string& path, std::span<RaceSounds::Sample> slots) {
    std::vector<formats::SoundGroupEntry> entries;
    if (!formats::load_sample_group(fs, path, entries)) return false;
    for (auto& e : entries) {
        if (std::size_t(e.slot_index) >= slots.size()) continue;
        slots[e.slot_index] = std::make_shared<formats::SoundSampleData>(std::move(e.sample));
    }
    return std::all_of(slots.begin(), slots.end(), [](auto& sample) { return bool(sample); });
}
} // namespace

// Race_InitSound starts four looping voices per racer. The mixer selects
// the six audible slots and keeps advancing the other loops.
bool RaceWorldState::load_sounds(hal::IFileSystem& files, audio::AudioEngine& mixer) {
    sounds = {};
    load_error = "race audio";
    if (!mixer.configure(mixer.sample_rate(), 6) ||
        !mixer.set_master_volume(std::clamp(settings.sfx_volume, 0, 10) * 6550))
        return false;
    if (settings.sfx_volume <= 0) {
        load_error.clear();
        return true;
    }
    std::array<RaceSounds::Sample, 2> roll{};
    auto group = [&](std::string path, auto& slots) {
        load_error = path;
        return load_group(files, path, slots);
    };
    if (!group("GENERAL/SOUND/DIV", sounds.misc) || !group("GENERAL/SOUND/BOOST", sounds.boost) ||
        !group("GENERAL/SOUND/ROLL", roll) || !group("GENERAL/SOUND/SKID", sounds.skids))
        return false;
    if (!group("GENERAL/SOUND/COLL", sounds.collisions)) return false;
    // The course bank has sparse numbering. A missing individual sample
    // leaves its source silent (Brazil slot 8 and Japan slot 7).
    std::vector<formats::SoundGroupEntry> entries;
    load_error = "LEVELS/" + std::string(track.name) + "/SOUND";
    if (!formats::load_sample_group(files, load_error, entries)) return false;
    for (auto& entry : entries)
        if (std::size_t(entry.slot_index) < sounds.environment.size())
            sounds.environment[entry.slot_index] =
                std::make_shared<formats::SoundSampleData>(std::move(entry.sample));
    for (const auto& source : scene.doppler) {
        u32 handle = 0;
        if (source.placement >= 0) {
            const auto& sample = sounds.environment.at(source.kind);
            if (sample) handle = mixer.play(sample, {0, 11000, -1});
        }
        sounds.scenery_voices.push_back(handle);
    }
    sounds.cars.resize(racers.size());
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& car = sounds.cars[i];
        auto path = std::string("CARS/") + directories[players[i].car_model_id] + "/SOUND";
        std::array<RaceSounds::Sample, 2> samples{};
        if (!group(path, samples)) return false;
        load_error = path + "/ENGINE.INF";
        std::vector<u8> bytes;
        if (!files.read_file(load_error, bytes) || !formats::load_engine_inf(bytes, car.curves))
            return false;
        auto source = physics[i].rear_point;
        const int volume = int(65536 * attenuation(int(source[0]), int(source[1]), .8, .8));
        for (int k = 0; k < 2; ++k) {
            car.engine[k] = mixer.play(samples[k], {volume, 5000, -1});
            if (!car.engine[k]) return false;
        }
        for (int k = 0; k < 2; ++k) {
            car.road[k] = mixer.play(roll[k], {0, 5000, -1});
            if (!car.road[k]) return false;
        }
    }
    if (scene.weather.type == 1 || scene.weather.type == 3) {
        for (int i = 0; i <= settings.game_splitscreen; ++i) {
            auto& sample = sounds.environment[scene.weather.sound_samples[i]];
            sounds.weather[i] = mixer.play(sample, {0, 22000, -1});
            if (!sounds.weather[i]) return false;
        }
    }
    if (replay.opponent_pose()) {
        sounds.ghost_voice = mixer.play(sounds.misc[4], {0, 22000, -1});
        if (!sounds.ghost_voice) return false;
    }
    load_error.clear();
    return true;
}

std::array<double, 2> RaceWorldState::primary_listener() const {
    if (timing.finish >= 120 && racers[0].has_quit_or_finished == 1 &&
        (settings.game_splitscreen != 1 || racers[1].has_quit_or_finished == 1) &&
        results.angle >= 0 && results.angle < 3) {
        const auto& pose = flyby_pose(results.angle);
        return {pose.x, pose.z};
    }
    const auto& leader = racers[results.leader];
    return {leader.pos_x, leader.pos_z};
}

// Race_PlaySpatialSound takes single-precision source coordinates and
// suppresses the second listener while the split view is merged.
int RaceWorldState::spatial_volume(float x, float z, int volume) const {
    auto gain = [&](double lx, double lz) {
        const double dx = (x - lx) * .8, dz = (z - lz) * .8;
        return (1500. - std::sqrt(dx * dx + dz * dz)) * (1. / 1500.);
    };
    const auto [lx, lz] = primary_listener();
    auto factor = std::max(0., gain(lx, lz));
    if (settings.game_splitscreen == 1 && !timing.merged_view && racers.size() > 1)
        factor = std::max(factor, gain(racers[1].pos_x, racers[1].pos_z));
    return int(volume * factor);
}

void RaceWorldState::play_collision(audio::AudioEngine* mixer, std::size_t index,
                                    int sample, int volume) const {
    if (!mixer) return;
    const auto& r = racers[index];
    const int level = spatial_volume(int(r.pos_x), int(r.pos_z), volume);
    mixer->play(sounds.collisions[sample], {level, 22000});
}

// Race_UpdateDynamicSourceVolumes truncates per-axis distances before
// squaring. The original 32-bit products wrap, even on distant sources.
void RaceWorldState::update_scenery_volumes(audio::AudioEngine& mixer) const {
    if (sounds.scenery_voices.empty()) return;
    const bool split = settings.game_splitscreen == 1;
    const auto [x, z] = primary_listener();
    for (std::size_t i = 0; i < sounds.scenery_voices.size(); ++i) {
        const auto handle = sounds.scenery_voices[i];
        const auto* voice = mixer.resolve(handle);
        if (!voice) continue;
        const auto index = scene.doppler[i].placement;
        if (settings.game_mode != 0 && !settings.obstacles_enabled && track.animations.offsets[index] != -1)
            continue;
        const auto& pos = scene.placements[index].position;
        auto factor = [&](double listener_x, double listener_z) {
            auto distance = [](double d) {
                // Out-of-range x87 integer conversions have a zero low word.
                return std::abs(d) < 0x1p63 ? u32(i64(std::abs(d))) : 0u;
            };
            const u32 dx = distance(pos[0] - listener_x), dz = distance(pos[2] - listener_z);
            const auto squared = i32(dx * dx + dz * dz);
            return (1500. - std::sqrt(double(squared))) * (1. / 1500.);
        };
        double gain = factor(x, z);
        if (gain < 0) gain = 0;
        if (split) {
            const auto second = factor(racers[1].pos_x, racers[1].pos_z);
            if (!(gain >= second)) gain = second;
        }
        const double level = track.index == 4 && i < 2 ? gain : gain * .75;
        mixer.adjust(handle, voice->frequency, std::isfinite(level) ? i32(level * 65536) : 0);
    }
}

double RaceWorldState::attenuation(double x, double z, double primary_scale, double secondary_scale,
                                   bool engine_voice) const {
    auto gain = [&](std::size_t i, double scale) {
        const double dx = (x - racers[i].pos_x) * scale, dz = (z - racers[i].pos_z) * scale;
        const auto squared = dx * dx + dz * dz;
        return (1500 - std::sqrt(engine_voice ? std::trunc(squared) : squared)) * (1. / 1500);
    };
    auto volume = std::max(0., gain(0, primary_scale));
    if (settings.game_splitscreen && !timing.merged_view && racers.size() > 1)
        volume = std::max(volume, gain(1, secondary_scale));
    return volume;
}

void RaceWorldState::update_sounds(audio::AudioEngine& mixer) {
    if (sounds.cars.empty()) return;
    for (auto [x,z] : sounds.debris_sounds)
        mixer.play(sounds.collisions[8], {int(16384 * attenuation(x,z,.8,.8)), 22000});
    sounds.debris_sounds.clear();
    auto effect = [&](std::size_t i, const RaceSounds::Sample& sample, int volume) {
        auto source = physics[i].rear_point;
        double gain = attenuation(int(source[0]), int(source[1]), .8, .8);
        mixer.play(sample, {int(volume * gain), 22000});
    };
    for (std::size_t i = 0; i < racers.size(); ++i) {
        const auto& r = racers[i];
        auto& car = sounds.cars[i];
        if (car.skid && (r.in_wreck() || r.has_quit_or_finished || r.reset_to_road || r.rolling ||
                         !physics[i].trails[0].active)) {
            mixer.stop(car.skid);
            car.skid = 0;
        }
        if (r.splash_sound) {
            effect(i, sounds.collisions[5], 65536);
            racers[i].splash_sound = false;
        }
        if (r.wreck_sound) {
            effect(i, sounds.collisions[4], 0xe000);
            racers[i].wreck_sound = false;
        }
        if (r.return_sound) {
            effect(i, sounds.misc[3], 0xe000);
            racers[i].return_sound = false;
        }
        if (r.bounce_sound) {
            if (track.index == 1 && sounds.environment[8]) {
                const auto gain = attenuation(int(r.pos_x), int(r.pos_z), .8, .8);
                mixer.play(sounds.environment[8], {int(65536 * gain), 22000});
            }
            racers[i].bounce_sound = false;
        }
        if (car.crushed != bool(r.crushed_ticks)) {
            car.crushed = bool(r.crushed_ticks);
            double gain = attenuation(int(r.pos_x), int(r.pos_z), .8, .8);
            mixer.play(sounds.collisions[car.crushed ? 6 : 7], {int(65536 * gain), 22000});
        }
        bool mute = r.in_wreck();
        double gain = mute ? 0 : attenuation(r.pos_x, r.pos_z, .8, 1., true);
        auto v = formats::evaluate_engine_voice(car.curves, r.rpm);
        auto engine = [&](int slot, int frequency, int amplitude) {
            if (mute) {
                if (auto* voice = mixer.resolve(car.engine[slot]))
                    mixer.adjust(car.engine[slot], voice->frequency, 0);
                return;
            }
            mixer.adjust(car.engine[slot], std::clamp(frequency, 1, 160000),
                         std::clamp(int(amplitude * gain * 650), 0, 65536));
        };
        engine(0, v.frequency0_hz, v.amp0);
        engine(1, v.frequency1_hz, v.amp1);

        // Race_UpdateSurfaceVoice truncates the distance factor to an integer.
        // The split-screen listener compares the second player's X twice.
        auto& first = racers[0];
        bool near = int(std::abs(first.pos_x - r.pos_x)) < 2 && int(std::abs(first.pos_z - r.pos_z)) < 2;
        if (settings.game_splitscreen && !timing.merged_view && racers.size() > 1)
            near |= int(std::abs(racers[1].pos_x - r.pos_x)) == 0;
        int material = wheel_surfaces[i][2].hit.material % 10;
        constexpr int rates[] = {16384, 24576, 0, 24576, 0, 0, 0, 16384, 0, 0};
        int rate = material >= 0 ? rates[material] : 0;
        int frequency = mute || r.airborne ? 1000 : std::max(1, int(rate + r.speed_metric * 100));
        int volume = near && !mute && !r.airborne ? std::min(65536, int(rate * r.speed_metric * .01)) : 0;
        for (int k = 0; k < 2; ++k)
            mixer.adjust(car.road[k], frequency, k == material ? volume : 0);
        if (r.turbo_active && !car.last_turbo) {
            bool launch = r.turbo_active == 2;
            effect(i, sounds.boost[launch ? 15 : 0], launch ? 65536 : 40960);
        }
        car.last_turbo = r.turbo_active;
    }
    for (int i = 0; i <= settings.game_splitscreen; ++i) {
        const auto& view = scene.weather.views[i];
        if (sounds.weather[i]) mixer.adjust(sounds.weather[i], 22000, std::min(view.volume, 65536));
        if (view.thunder || view.lightning) {
            const auto& rear = physics[i ? 1 : results.leader].rear_point;
            const int level = spatial_volume(int(rear[0]), int(rear[1]), 65536);
            if (view.thunder) mixer.play(sounds.environment[1], {level});
            if (view.lightning) mixer.play(sounds.environment[2], {level});
        }
    }
    if (pursuit.play_sound) {
        mixer.play(sounds.collisions[4], {49152, 22000});
        pursuit.play_sound = false;
    }
    if (sounds.ghost_voice) {
        const auto& ghost = replay.parts[0];
        int volume = ghost.runtime_state
                         ? int(35000 * attenuation(ghost.position[0], ghost.position[2], 1, 1, true))
                         : 0;
        mixer.adjust(sounds.ghost_voice, 22000, volume);
    }
    int phase = timing.countdown >= 150                          ? 2
                : timing.countdown >= 100                        ? 1
                : timing.countdown == -1 && timing.elapsed < 250 ? 3
                                                                 : 0;
    if (phase == sounds.beep + 1) {
        effect(0, sounds.misc[phase == 3], 65536);
        sounds.beep = phase;
    }
}
} // namespace rd
