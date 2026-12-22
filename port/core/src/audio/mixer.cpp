#include <rd/core/audio/sample_banks.hpp>
#include <rd/core/audio/mixer.hpp>

#include <algorithm>
#include <numeric>

namespace rd::audio {
namespace {
u64 step(u32 frequency, u32 rate) { return ((u64(frequency) << 32) / rate) & ~u64(15); }

i32 priority(const Voice& v) {
    const auto& s = *v.sample;
    const auto index = rd_audio_mul_high(v.position_int, s.chunk_reciprocal);
    // Near the end of a partial envelope chunk Windows reads the next
    // descriptor fields as bytes. Stop at the end of the descriptor.
    u32 energy = 0;
    if (index < 64)
        energy = s.envelope[index];
    else if (index < 80) {
        const u32 fields[] = {u32(s.bits_per_sample), u32(s.sample_rate), s.chunk_reciprocal,
                              u32(s.envelope_shift)};
        energy = u8(fields[(index - 64) / 4] >> ((index % 4) * 8));
    }
    const i32 scaled = i32(energy * v.frequency) >> (s.envelope_shift & 31);
    const i32 gain = i32(u32(scaled) * (v.volume >> 10)) >> 8;
    return i32(u32(gain) * (u32(v.priority_bias) + 128));
}

void advance_virtual(Voice& v, u32 divisor) {
    const auto& s = *v.sample;
    rd_voice_cursor(v.frequency, &v.position_int, &v.position_frac, divisor);
    if (v.loop_remaining && v.position_int >= u32(s.loop_start + s.loop_length)) {
        const u32 wraps =
            std::min(u32(v.loop_remaining), (v.position_int - s.loop_start) / u32(s.loop_length));
        v.position_int -= wraps * s.loop_length;
        v.loop_remaining = i32(u32(v.loop_remaining) - wraps);
    }
    if (v.position_int >= u32(s.length)) v.frequency = 0;
}
} // namespace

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
        m.buffer_.resize(2 * m.state_.tick);
        m.cursor_ = m.buffer_.size();
        break;
    case RD_POOL_INIT:
        std::iota(m.free_.begin(), m.free_.end(), 0);
        m.count_ = 0;
        m.master_ = 65536;
        break;
    case RD_BUFFERS_FREE:
        m.table_.clear();
        m.buffer_.clear();
        m.cursor_ = 0;
        break;
    case RD_BANKS_FREE:
        // The menu and race own the banks. Drop the mixer's sample references.
        m.voices_ = {};
        m.count_ = 0;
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
        u32(sample->length) > sample->pcm.size())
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

void AudioEngine::mix_voice(Voice& v, std::span<i16> mono) {
    const auto& s = *v.sample;
    const u64 stride = step(v.frequency, rate_);
    const u32 row = (u32(std::min(v.volume, 65535)) * master_) >> 25;
    const auto* gain = table_.data() + row * 256;
    u64 pos = (u64(v.position_int) << 32) | v.position_frac;
    while (!mono.empty()) {
        const u32 end = v.loop_remaining ? s.loop_start + s.loop_length : s.length;
        const u64 boundary = u64(end) << 32;
        // Round the distance up to a whole number of output samples. Pairing
        // restarts at every loop boundary, including odd-length chunks.
        const auto distance = pos < boundary ? boundary - pos : 0;
        const auto count = std::min<u64>(mono.size(), distance / stride + (distance % stride != 0));
        auto next = [&] {
            const auto value = gain[s.pcm[pos >> 32]];
            pos += stride;
            return u16(value);
        };
        std::size_t i = 0;
        for (; i + 1 < count; i += 2) {
            // A single packed addition carries from the low word to the high word.
            const u32 low = u32(u16(mono[i])) + next();
            mono[i] = i16(low);
            mono[i + 1] = i16(u32(u16(mono[i + 1])) + next() + (low >> 16));
        }
        if (i < count) mono[i] = i16(u16(mono[i]) + next());
        mono = mono.subspan(count);
        if (pos < boundary) break;
        if (!v.loop_remaining) {
            v.frequency = 0;
            break;
        }
        pos -= u64(s.loop_length) << 32;
        v.loop_remaining = i32(u32(v.loop_remaining) - 1);
    }
    v.position_int = u32(pos >> 32);
    v.position_frac = u32(pos);
}

void AudioEngine::mix_tick() {
    const u32 old_count = count_;
    u32 kept = 0;
    for (u32 i = 0; i < old_count; ++i) {
        const auto slot = active_[i];
        auto& v = voices_[slot];
        if (!v.frequency && v.retention_mode != 1) {
            free_[256 - count_] = slot;
            --count_;
            v = {};
        } else
            active_[kept++] = slot;
    }
    if (count_ > limit_) {
        std::array<i32, 256> scores{};
        for (u32 i = 0; i < count_; ++i)
            scores[i] = priority(voices_[active_[i]]);
        // Only exchange across the audible boundary. A full sort changes the
        // tie order and the order of packed additions.
        for (;;) {
            const auto first = scores.begin(), mid = first + limit_;
            const auto low = std::min_element(first, mid), high = std::max_element(mid, first + count_);
            if (*high <= *low) break;
            std::swap(active_[low - first], active_[high - first]);
            std::iter_swap(low, high);
        }
    }
    auto mono = std::span(buffer_).first(tick_frames());
    std::fill(mono.begin(), mono.end(), 0);
    for (u32 i = 0; i < count_; ++i) {
        auto& v = voices_[active_[i]];
        if (i >= limit_)
            advance_virtual(v, (rate_ << 8) / tick_frames());
        else if (v.frequency && v.position_int < u32(v.sample->length))
            mix_voice(v, mono);
    }
    // ProcessVoiceList writes only the common channel. Expand backwards in place.
    for (auto i = tick_frames(); i > 0; --i) {
        const auto value = mono[i - 1];
        buffer_[2 * i - 2] = buffer_[2 * i - 1] = value;
    }
    cursor_ = 0;
}

void AudioEngine::mix_frames(std::span<i16> stereo) {
    if (!rate_ || disabled() || stereo.size() % 2) {
        std::fill(stereo.begin(), stereo.end(), 0);
        return;
    }
    Service call{*this, true, stereo};
    rd_sound_mix(&state_, service, &call);
}

void AudioEngine::render(std::span<i16> stereo) {
    while (!stereo.empty()) {
        if (cursor_ == buffer_.size()) mix_tick();
        const auto n = std::min(stereo.size(), buffer_.size() - cursor_);
        std::copy_n(buffer_.begin() + cursor_, n, stereo.begin());
        cursor_ += n;
        stereo = stereo.subspan(n);
    }
}
} // namespace rd::audio
