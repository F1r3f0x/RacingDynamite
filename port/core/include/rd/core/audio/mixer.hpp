#pragma once
#include <array>
#include <rd/core/audio/request.h>
#include <memory>
#include <rd/core/formats/audio_formats.hpp>
#include <span>
#include <vector>

namespace rd::audio {
class SampleBanks;
struct SoundRequest {
    i32 volume = 65536;
    u32 frequency = 0;
    i32 loop_remaining = 0, priority_bias = 0, retention_mode = 0;
};

struct Voice : SoundRequest {
    std::shared_ptr<const formats::SoundSampleData> sample;
    Voice* next_active = nullptr; // Valid only inside mix_tick.
    u32 position_int = 0, position_frac = 0;
};

struct MixerScratch {
    std::vector<i16> data;
    i32 frames = 0;
    std::array<i32, 3> clean{};
    void clear();
    // The caller supplies space for count frames in the selected PCM format.
    int convert(void* dst, u32 count, u32 offset, int bits = 16, int stereo = 1, int is_signed = 1) const;
};

class AudioEngine {
  public:
    AudioEngine() { state_.initialized = -1; }
    // Reconfiguration clears all voices, handles and queued PCM.
    bool configure(u32 sample_rate, u32 max_voices, bool device_available = true, i32 latency_ticks = 5);
    void shutdown();
    bool disabled() const { return state_.disabled != 0; }
    // Samples must remain immutable while playing. Zero indicates a rejected request.
    u32 play(std::shared_ptr<const formats::SoundSampleData> sample, SoundRequest request = {});
    u32 submit(const SampleBanks& banks, const RdSoundRequest& request);
    const Voice* resolve(u32 handle) const;
    bool adjust(u32 handle, u32 frequency, i32 volume);
    bool stop(u32 handle);
    bool set_master_volume(i32 volume);
    void discard_pending_frames() {
        cursor_ = buffer_.size();
        advance_accum_ = 0;
    }
    // Pull complete stereo frames. Voice changes take effect at the next mixer tick.
    void mix_frames(std::span<i16> stereo);
    // Advance voice cursors, loop counters, priority order, and retirement without software mixing.
    void advance_voices(u32 frames);
    std::span<const u8> active_slots() const { return {active_.data(), count_}; }
    const Voice& voice(u8 slot) const noexcept { return voices_[slot]; }
    i16 voice_generation(u8 slot) const noexcept { return state_.generations[slot]; }
    i32 master_volume() const noexcept { return master_; }
    u32 voice_limit() const noexcept { return limit_; }
    u32 sample_rate() const { return rate_; }
    u32 tick_frames() const { return u32(buffer_.size() / 2); }

  private:
    std::array<Voice, 256> voices_{};
    RdSoundState state_{};
    struct Service;
    static i32 service(void*, RdSoundOp);
    void render(std::span<i16> stereo);
    std::array<u8, 256> active_{}, free_{};
    u32 count_ = 0, rate_ = 0, limit_ = 0;
    i32 master_ = 65536;
    MixerScratch scratch_;
    std::vector<i16> table_, buffer_;
    std::size_t cursor_ = 0;
    u32 advance_accum_ = 0;
    void init_pool();
    void mix_tick(u32 first);
    void advance_tick_only();
    void mix_voice(Voice&, std::span<i16> mono, i32 master);
};
} // namespace rd::audio
