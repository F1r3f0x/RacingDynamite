#include <rd/core/race/voices.h>
#include <algorithm>
#include <cmath>
#include <rd/core/context.hpp>

namespace rd {
namespace {
constexpr const char* directories[] = {"COOPER", "PORSCHE", "JEEP",  "COP",   "MUSTANG", "SCHOOL",
                                       "VAN",    "VW",      "TRUCK", "DODGE", "NASCAR"};

} // namespace

// Race_InitSound starts four looping voices per racer. The mixer selects
// the six audible slots and keeps advancing the other loops.
bool RaceWorldState::load_sounds(hal::IFileSystem& files, audio::AudioEngine& mixer) {
    sounds = {};
    load_error = "race audio";
    if (!mixer.configure(mixer.sample_rate(), 6, true, 10) ||
        !mixer.set_master_volume(std::clamp<i32>(settings.sfx_volume, 0, 10) * 6550))
        return false;
    if (settings.sfx_volume <= 0) {
        load_error.clear();
        return true;
    }
    auto group = [&](const std::string& path, int bank, int id, int required) {
        load_error = path;
        if (!sounds.banks.load_group(files, path, bank, id)) return false;
        for (int i = 0; i < required; ++i)
            if (!sounds.banks.get(bank, id, i)) return false;
        return true;
    };
    // Race_InitSoundSystem loads shared effects first, then the sparse
    // course group, then one group per driver in bank two.
    if (!group("GENERAL/SOUND/ROLL", 0, 0, 2) || !group("GENERAL/SOUND/SKID", 0, 1, 5) ||
        !group("GENERAL/SOUND/COLL", 0, 2, 10) || !group("GENERAL/SOUND/BOOST", 0, 3, 16) ||
        !group("GENERAL/SOUND/DIV", 0, 4, 6) ||
        !group("LEVELS/" + std::string(track.name) + "/SOUND", 1, 0, 0))
        return false;
    sounds.cars.resize(racers.size());
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& car = sounds.cars[i];
        auto path = std::string("CARS/") + directories[players[i].car_model_id] + "/SOUND";
        if (!group(path, 2, int(i), 2)) return false;
        load_error = path + "/ENGINE.INF";
        std::vector<u8> bytes;
        if (!files.read_file(load_error, bytes) || !formats::load_engine_inf(bytes, car.curves))
            return false;
    }
    for (std::size_t i = 0; i < racers.size(); ++i) {
        auto& car = sounds.cars[i];
        auto source = physics[i].rear_point;
        for (int k = 0; k < 2; ++k) {
            car.engine[k] = play_spatial(mixer, 2, int(i), k, -1, 65536, 5000, 0,
                                         int(source[0]), int(source[1]));
            if (!car.engine[k]) return false;
        }
        for (int k = 0; k < 2; ++k) {
            car.road[k] = play_spatial(mixer, 0, 0, k, -1, 0, 5000, 0, 0, 0);
            if (!car.road[k]) return false;
        }
    }
    if (replay.opponent_pose()) {
        sounds.ghost_voice = play_spatial(mixer, 0, 4, 4, -1, 0x5000, 22000, 0, 5000, 5000);
        if (!sounds.ghost_voice) return false;
    }
    load_error.clear();
    return true;
}

bool RaceWorldState::start_scenery_sounds(audio::AudioEngine& mixer) {
    if (settings.sfx_volume <= 0) return true;
    load_error = "scenery audio";
    for (const auto& source : scene.doppler) {
        u32 handle = 0;
        if (source.placement >= 0) {
            const auto& sample = sounds.environment(source.kind);
            if (sample) handle = mixer.play(sample, {0, 11000, -1});
        }
        sounds.scenery_voices.push_back(handle);
    }
    if (scene.weather.type == 1 || scene.weather.type == 3) {
        for (int i = 0; i <= settings.game_splitscreen; ++i) {
            sounds.weather[i] = play_spatial(mixer, 1, 0, scene.weather.sound_samples[i], -1, 0, 0, 0, 0, 0);
            if (!sounds.weather[i]) return false;
        }
    }
    load_error.clear();
    return true;
}

namespace {
RdListeners listeners(const RaceWorldState& w) {
    RdListeners l{};
    l.track = std::clamp<int>(w.track.index, 0, 6);
    l.camera = std::clamp<int>(w.results.angle, 0, 3);
    l.timer = w.timing.finish;
    if (w.racers.empty()) return l;
    const auto& leader = w.racers.at(w.results.leader);
    l.leader_x = leader.pos_x;
    l.leader_z = leader.pos_z;
    l.finish0 = w.racers[0].has_quit_or_finished;
    l.follow = w.racers[0].follow_finished;
    if (w.settings.game_splitscreen == 1 && w.racers.size() > 1) {
        l.split = 1;
        l.merged = w.timing.merged_view;
        l.second_x = w.racers[1].pos_x;
        l.second_z = w.racers[1].pos_z;
        l.finish1 = w.racers[1].has_quit_or_finished;
    }
    return l;
}
} // namespace

u32 RaceWorldState::play_spatial(audio::AudioEngine& mixer, int bank, int group, int sample, int loops,
                                 int volume, int frequency, int priority, float x, float z) const {
    struct Sink {
        audio::AudioEngine& mixer;
        const audio::SampleBanks& banks;
    } sink{mixer, sounds.banks};
    const auto submit = [](void* context, const RdSoundRequest* request) -> i32 {
        auto& out = *static_cast<Sink*>(context);
        return i32(out.mixer.submit(out.banks, *request));
    };
    const auto l = listeners(*this);
    const RdSoundRequest input{bank, group, sample, loops, volume, frequency, priority, 0};
    return u32(rd_spatial_sound(&l, &input, x, z, submit, &sink));
}

void RaceWorldState::play_collision(audio::AudioEngine* mixer, std::size_t index,
                                    int sample, int volume) const {
    if (!mixer) return;
    const auto& r = racers[index];
    play_spatial(*mixer, 0, 2, sample, 0, volume, 22000, 0, int(r.pos_x), int(r.pos_z));
}

// Race_UpdateDynamicSourceVolumes truncates per-axis distances before
// squaring. The original 32-bit products wrap, even on distant sources.
void RaceWorldState::update_scenery_volumes(audio::AudioEngine& mixer) const {
    if (sounds.scenery_voices.empty()) return;
    const auto l = listeners(*this);
    for (std::size_t i = 0; i < sounds.scenery_voices.size(); ++i) {
        const auto handle = sounds.scenery_voices[i];
        const auto* voice = mixer.resolve(handle);
        if (!voice) continue;
        const auto index = scene.doppler[i].placement;
        if (settings.game_mode != 0 && !settings.obstacles_enabled && track.animations.offsets[index] != -1)
            continue;
        const auto& pos = scene.placements[index].position;
        mixer.adjust(handle, voice->frequency, rd_scenery_volume(&l, pos[0], pos[2], u32(i)));
    }
}

void RaceWorldState::update_car_audio(std::size_t i, audio::AudioEngine& mixer) const {
    if (i >= sounds.cars.size()) return;
    const auto l = listeners(*this);
    const auto& r = racers[i];
    const auto& car = sounds.cars[i];
    RdCarAudio state{};
    state.x = r.pos_x;
    state.z = r.pos_z;
    state.wreck = r.wrecked;
    state.rolling = r.rolling;
    state.submerged = r.submerged;
    state.airborne = r.airborne;
    state.speed = r.speed_metric;
    state.material = wheel_surfaces[i][2].hit.material;
    state.rpm = r.rpm;
    for (int k = 0; k < 4; ++k) state.curve[k] = car.curves.curves[k].data();
    for (int k = 0; k < 2; ++k)
        if (const auto* voice = mixer.resolve(car.engine[k]))
            state.engine[k].frequency = i32(voice->frequency);
    state.ghost = sounds.ghost_voice && i == 0 && settings.game_mode == 2;
    if (state.ghost) {
        state.ghost_x = replay.parts[0].position[0];
        state.ghost_z = replay.parts[0].position[2];
    }
    rd_car_audio(&l, &state);
    auto set = [&](u32 handle, RdVoice v) {
        mixer.adjust(handle, std::clamp<i32>(v.frequency, 1, 160000), std::clamp<i32>(v.volume, 0, 65536));
    };
    for (int k = 0; k < 2; ++k) {
        set(car.engine[k], state.engine[k]);
        set(car.road[k], state.road[k]);
    }
    if (state.ghost)
        mixer.adjust(sounds.ghost_voice, 22000, replay.parts[0].runtime_state ? state.opponent.volume : 0);
}

void RaceWorldState::update_sounds(audio::AudioEngine& mixer) {
    if (sounds.cars.empty()) return;
    for (auto [x,z] : sounds.debris_sounds)
        play_spatial(mixer, 0, 2, 8, 0, 16384, 0, 0, x, z);
    sounds.debris_sounds.clear();
    auto effect = [&](std::size_t i, int group, int sample, int volume, int frequency = 22000) {
        auto source = physics[i].rear_point;
        play_spatial(mixer, 0, group, sample, 0, volume, frequency, 0, int(source[0]), int(source[1]));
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
            effect(i, 2, 5, 65536);
            racers[i].splash_sound = false;
        }
        if (r.wreck_sound) {
            effect(i, 2, 4, 0xe000);
            racers[i].wreck_sound = false;
        }
        if (r.return_sound) {
            effect(i, 4, 3, 0xe000, 0);
            racers[i].return_sound = false;
        }
        if (r.bounce_sound) {
            if (track.index == 1 && sounds.environment(8)) {
                play_spatial(mixer, 1, 0, 8, 0, 65536, 22000, 0, int(r.pos_x), int(r.pos_z));
            }
            racers[i].bounce_sound = false;
        }
        if (car.crushed != bool(r.crushed_ticks)) {
            car.crushed = bool(r.crushed_ticks);
            play_spatial(mixer, 0, 2, car.crushed ? 6 : 7, 0, 65536, 22000, 0, int(r.pos_x), int(r.pos_z));
        }
        // Wrecked drivers skip control dispatch. Silence their existing loops.
        if (r.in_wreck()) update_car_audio(i, mixer);
    }
    int phase = timing.countdown >= 150                          ? 2
                : timing.countdown >= 100                        ? 1
                : timing.countdown == -1 && timing.elapsed < 250 ? 3
                                                                 : 0;
    if (phase == sounds.beep + 1) {
        effect(0, 4, phase == 3, 65536);
        sounds.beep = phase;
    }
}

void RaceWorldState::update_weather_audio(audio::AudioEngine& mixer) const {
    for (int i = 0; i <= settings.game_splitscreen; ++i) {
        const auto& view = scene.weather.views[i];
        if (const auto* voice = mixer.resolve(sounds.weather[i]))
            mixer.adjust(sounds.weather[i], voice->frequency, std::min(view.volume, 65536));
        if (view.thunder || view.lightning) {
            const auto& rear = physics[i ? 1 : results.leader].rear_point;
            if (view.thunder) play_spatial(mixer, 1, 0, 1, 0, 65536, 0, 0, int(rear[0]), int(rear[1]));
            if (view.lightning) play_spatial(mixer, 1, 0, 2, 0, 65536, 0, 0, int(rear[0]), int(rear[1]));
        }
    }
}
} // namespace rd
