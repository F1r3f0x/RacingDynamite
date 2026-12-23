#ifndef RD_CORE_HAL_AUDIO_HPP
#define RD_CORE_HAL_AUDIO_HPP

#include <rd/core/types.hpp>
#include <span>

namespace rd { class Engine; }

namespace rd::hal {

struct CdMsf {
    u8 minutes = 0;
    u8 seconds = 0;
    u8 frames = 0;

    static constexpr CdMsf from_frames(i32 n) noexcept {
        return {u8(n / 4500), u8(n / 75 % 60), u8(n % 75)};
    }

    constexpr i32 to_frames() const noexcept {
        return (static_cast<i32>(minutes) * 60 + static_cast<i32>(seconds)) * 75 +
               static_cast<i32>(frames);
    }
};

struct CdTrackInfo {
    i32 track = 0;
    bool is_data = false;
    CdMsf start_msf{};
    i32 start_frame = 0;
    i32 length_frames = 0;
};

class IAudioOutput {
public:
    virtual ~IAudioOutput() = default;

    virtual u32 sample_rate() const noexcept = 0;
    // Device outputs may refill on the game thread. Offline sinks advance
    // only when their caller explicitly requests samples.
    virtual void fill_audio(Engine&) {}
    // File sinks have no pending device queue.
    virtual void discard_queued_audio() {}
    virtual void submit_pcm_s16(std::span<const i16> interleaved_stereo) = 0;
};

class ICdAudio {
public:
    virtual ~ICdAudio() = default;

    // Refresh only on a device status query, never from the PCM mixer.
    virtual bool probe_media() { return media_present(); }
    virtual bool media_present() const noexcept = 0;
    virtual i32 track_count() const noexcept = 0;
    virtual i32 total_length_frames() const noexcept = 0;
    virtual bool query_track(i32 track_index_1based, CdTrackInfo& out) const noexcept = 0;
    virtual i32 current_frame() const noexcept = 0;
    virtual i32 current_track() const noexcept = 0;
    virtual bool is_playing() const noexcept = 0;
    virtual bool set_audio_enabled(bool enabled) = 0;
    virtual bool seek_frame(i32 frame) = 0;
    virtual bool play_range(i32 first, i32 last_inclusive) = 0;
    bool play_from_frame(i32 frame) { return play_range(frame, total_length_frames() - 1); }
    virtual bool resume() = 0;
    // Add CD audio to signed stereo output and advance only by the requested frames.
    virtual void mix_into(std::span<i16> stereo, u32 rate) = 0;
    virtual void stop() = 0;
    virtual bool close() {
        stop();
        return true;
    }
};

} // namespace rd::hal

#endif // RD_CORE_HAL_AUDIO_HPP
