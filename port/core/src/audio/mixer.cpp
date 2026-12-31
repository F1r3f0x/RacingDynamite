#include <rd/core/audio/sample_banks.hpp>
#include <rd/core/audio/mixer.hpp>

#include <algorithm>

namespace rd::audio {
struct AudioEngine::Service {
    AudioEngine& engine;
    bool device = true;
    std::span<i16> output{};
};

i32 AudioEngine::service(void* context, RdSoundOp op) {
    auto& call = *static_cast<Service*>(context);
    auto& m = call.engine;
    switch (op) {
    case RD_DEVICE_OPEN: return call.device;
    case RD_BUFFERS_INIT:
        m.limit_ = m.state_.voices;
        m.table_.resize(128 * 256);
        rd_volume_table(m.table_.data(), 0x20000 / m.limit_);
        m.scratch_.frames = m.state_.tick;
        m.scratch_.data.resize(3 * m.state_.tick);
        m.scratch_.clean = {};
        m.buffer_.resize(2 * m.state_.tick);
        m.cursor_ = m.buffer_.size();
        m.advance_accum_ = 0;
        break;
    case RD_POOL_INIT:
        m.init_pool();
        break;
    case RD_BUFFERS_FREE:
        m.scratch_ = {};
        m.table_.clear();
        m.buffer_.clear();
        m.cursor_ = 0;
        m.advance_accum_ = 0;
        break;
    case RD_BANKS_FREE:
        // The menu and race own the banks. Drop the mixer's sample references.
        m.voices_ = {};
        m.count_ = 0;
        m.advance_accum_ = 0;
        break;
    case RD_BANKS_INIT:
    case RD_DEVICE_CLOSE:
        // The caller owns both the bank storage and the persistent SDL stream.
        break;
    case RD_OUTPUT_LOCK: return !call.output.empty();
    case RD_OUTPUT_MIX: m.render(call.output); break;
    case RD_OUTPUT_UNLOCK: call.output = {}; break;
    }
    return 1;
}

bool AudioEngine::configure(u32 rate, u32 limit, bool device_available, i32 latency_ticks) {
    if (rate < 100 || rate > 0x7fffff || limit < 2 || limit > 256) return false;
    shutdown();
    rate_ = rate;
    Service call{*this, device_available};
    const RdSoundConfig cfg{latency_ticks, 100, i16(limit)};
    return rd_sound_init(&state_, &cfg, rate, service, &call) == 1;
}

void AudioEngine::shutdown() {
    Service call{*this};
    rd_sound_shutdown(&state_, service, &call);
    rate_ = 0;
}

u32 AudioEngine::play(std::shared_ptr<const formats::SoundSampleData> sample, SoundRequest request) {
    if (!rate_ || disabled() || !sample || count_ == 256 || sample->length <= 0 ||
        sample->bits_per_sample != 8 || u32(sample->length) > sample->pcm.size() ||
        request.volume < 0 || request.volume > 65536)
        return 0;
    if (request.loop_remaining && (sample->loop_start < 0 || sample->loop_length <= 0 ||
                                   i64(sample->loop_start) + sample->loop_length > sample->length))
        return 0;
    const u32 slot = free_[255 - count_];
    const RdSoundRequest input{0, 0, 0, request.loop_remaining, request.volume, i32(request.frequency),
                               request.priority_bias, request.retention_mode};
    RdSoundRequest output{};
    // Publish the generation only after validating the host mixer stride.
    auto generation = state_.generations[slot];
    const auto handle = rd_voice_start(&input, sample->sample_rate, slot, &generation, &output);
    if (output.frequency <= 0 || u32(output.frequency) / rate_ >= 16) return 0;
    request = {output.volume, u32(output.frequency), output.loop_remaining, output.priority_bias,
               output.retention_mode};
    state_.generations[slot] = generation;
    voices_[slot] = {request, std::move(sample)};
    std::move_backward(active_.begin(), active_.begin() + count_, active_.begin() + count_ + 1);
    active_[0] = u8(slot);
    ++count_;
    return u32(handle);
}

u32 AudioEngine::submit(const SampleBanks& banks, const RdSoundRequest& r) {
    return play(banks.get(r.bank_index, r.group_index, r.sample_index),
                {r.volume, u32(r.frequency), r.loop_remaining, r.priority_bias, r.retention_mode});
}

const Voice* AudioEngine::resolve(u32 handle) const {
    const auto slot = rd_voice_slot(i32(handle), state_.initialized, state_.disabled, state_.generations);
    return slot >= 0 && voices_[slot].sample ? &voices_[slot] : nullptr;
}

bool AudioEngine::adjust(u32 handle, u32 frequency, i32 volume) {
    if (!resolve(handle) || !frequency || frequency > 160000 || frequency / rate_ >= 16 ||
        volume < 0 || volume > 65536) return false;
    auto& v = voices_[handle >> 16];
    if (!v.frequency) return false;
    v.frequency = frequency;
    v.volume = volume;
    return true;
}

bool AudioEngine::stop(u32 handle) {
    if (!resolve(handle)) return false;
    auto& voice = voices_[handle >> 16];
    voice.frequency = 0;
    voice.retention_mode = 0;
    return true;
}

bool AudioEngine::set_master_volume(i32 volume) {
    return rd_master_volume(&master_, volume, state_.disabled) != 0;
}

void AudioEngine::mix_frames(std::span<i16> stereo) {
    if (!rate_ || disabled() || stereo.size() % 2) {
        std::fill(stereo.begin(), stereo.end(), 0);
        return;
    }
    Service call{*this, true, stereo};
    rd_sound_mix(&state_, service, &call);
}

void AudioEngine::advance_voices(u32 frames) {
    if (!rate_ || disabled() || tick_frames() == 0) return;
    advance_accum_ += frames;
    while (advance_accum_ >= tick_frames()) {
        advance_tick_only();
        advance_accum_ -= tick_frames();
    }
}

void AudioEngine::render(std::span<i16> stereo) {
    while (!stereo.empty()) {
        if (cursor_ == buffer_.size()) mix_tick(u32(std::min(stereo.size(), buffer_.size()) / 2));
        const auto n = std::min(stereo.size(), buffer_.size() - cursor_);
        std::copy_n(buffer_.begin() + cursor_, n, stereo.begin());
        cursor_ += n;
        stereo = stereo.subspan(n);
    }
}
} // namespace rd::audio
