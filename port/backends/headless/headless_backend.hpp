#ifndef RD_BACKEND_HEADLESS_HPP
#define RD_BACKEND_HEADLESS_HPP

#include <array>
#include <deque>
#include <filesystem>
#include <memory>
#include <rd/core/context.hpp>
#include <string>
#include <vector>

namespace rd::headless {

class FixedStepClock final : public hal::IClock {
public:
    explicit FixedStepClock(u64 step_ms = 16) noexcept : step_ms_(step_ms) {}

    void advance() noexcept { now_ms_ += step_ms_; }
    void set_ms(u64 ms) noexcept { now_ms_ = ms; }

    u64 monotonic_ms() const noexcept override { return now_ms_; }
    u64 monotonic_ns() const noexcept override { return now_ms_ * 1'000'000ull; }

private:
    u64 step_ms_;
    u64 now_ms_ = 0;
};

class HeadlessVideoOutput final : public hal::IVideoOutput {
public:
    bool set_mode(u32 width, u32 height) override {
        last_width_ = width;
        last_height_ = height;
        return true;
    }

    void present(const hal::FrameView& frame) override {
        last_width_ = frame.width;
        last_height_ = frame.height;
        ++present_count_;
    }

    u32 last_width() const noexcept { return last_width_; }
    u32 last_height() const noexcept { return last_height_; }
    u64 present_count() const noexcept { return present_count_; }

private:
    u32 last_width_ = 0;
    u32 last_height_ = 0;
    u64 present_count_ = 0;
};

class HeadlessInputSource final : public hal::IInputSource {
public:
    void poll() override {}
    void push_key(hal::KeyEvent event) { events_.push_back(event); }
    bool pop_key_event(hal::KeyEvent& event) override {
        if (events_.empty()) return false;
        event = events_.front();
        events_.pop_front();
        held_[event.pc_scancode] = event.pressed;
        return true;
    }
    bool is_key_held(u8 scan) const noexcept override { return held_[scan]; }
    void set_axes(u32 device, hal::AnalogAxes axes) {
        axes.present = true;
        if (device < axes_.size()) axes_[device] = axes;
    }
    hal::AnalogAxes axes(u32 device) const noexcept override {
        return device < axes_.size() ? axes_[device] : hal::AnalogAxes{};
    }
    bool quit_requested() const noexcept override { return quit_; }

    void request_quit() noexcept { quit_ = true; }

private:
    std::deque<hal::KeyEvent> events_;
    std::array<bool, 256> held_{};
    std::array<hal::AnalogAxes, 2> axes_{};
    bool quit_ = false;
};

class PosixCaseInsensitiveVfs final : public hal::IFileSystem {
public:
    explicit PosixCaseInsensitiveVfs(std::filesystem::path data_root,
                                     std::filesystem::path user_root = {});

    bool exists(std::string_view rel_path) const override;
    bool read_file(std::string_view rel_path, std::vector<u8>& out) const override;
    bool file_size(std::string_view path, std::size_t& size) const override;
    bool write_user_file(std::string_view rel_path, std::span<const u8> data) override;
    std::vector<std::string> list_dir(std::string_view rel_dir) const override;
    std::vector<hal::DirEntry> list_dir_entries(std::string_view rel_dir) const override;

    std::filesystem::path resolve_case_insensitive(std::string_view rel_path) const;

private:
    std::filesystem::path data_root_;
    std::filesystem::path user_root_;
};

class TocCdAudio final : public hal::ICdAudio {
public:
    explicit TocCdAudio(std::filesystem::path toc = {});
    TocCdAudio(TocCdAudio&&) noexcept;
    TocCdAudio& operator=(TocCdAudio&&) noexcept;
    static TocCdAudio from_music_dir(std::filesystem::path music_dir);
    bool probe_media() override;
    ~TocCdAudio() override;
    bool load_toc_json(const std::filesystem::path& toc_json_path);
    bool load_music_dir(const std::filesystem::path& music_dir);
    void set_tracks(std::vector<hal::CdTrackInfo> tracks, i32 leadout_frame);
    void set_track_override(i32 track, std::filesystem::path path);
    void set_track_override(i32 track, std::filesystem::path pack_root, std::string relative_path);
    void clear_track_overrides();
    bool has_track_overrides() const noexcept;
    std::filesystem::path resolved_track_file(i32 track) const;

    bool media_present() const noexcept override { return media_present_; }
    i32 track_count() const noexcept override { return static_cast<i32>(tracks_.size()); }
    i32 total_length_frames() const noexcept override { return leadout_frame_; }
    bool query_track(i32 track_index_1based, hal::CdTrackInfo& out) const noexcept override;
    i32 current_frame() const noexcept override { return current_frame_; }
    i32 current_track() const noexcept override { return current_track_; }
    bool is_playing() const noexcept override { return playing_; }
    bool set_audio_enabled(bool enabled) override {
        audio_enabled_ = enabled;
        return true;
    }
    bool seek_frame(i32 frame) override;
    bool play_range(i32 first, i32 last_inclusive) override;
    bool resume() override;
    void mix_into(std::span<i16> stereo, u32 rate) override;
    void stop() override { playing_ = false; }
    bool close() override;

private:
    struct Stream;
    std::unique_ptr<Stream> stream_;
    std::filesystem::path toc_, music_;
    struct TrackOverride {
        std::filesystem::path file_path;
        std::filesystem::path pack_root;
        std::string relative_path;
        bool operator==(const TrackOverride&) const = default;
    };
    std::vector<std::filesystem::path> track_files_;
    std::vector<TrackOverride> active_overrides_;
    std::vector<bool> track_is_override_;
    std::array<TrackOverride, 100> track_overrides_{};
    i64 sample_ = 0, end_sample_ = 0;
    u32 phase_ = 0, rate_ = 0;
    bool select_track(i32 track);
    bool load_overrides_only();
    bool music_dir_mode_ = false;
    bool audio_enabled_ = true;
    bool media_present_ = false;
    bool playing_ = false;
    i32 leadout_frame_ = 0;
    i32 current_frame_ = 0;
    i32 current_track_ = 0;
    std::vector<hal::CdTrackInfo> tracks_;
};

// Linux AF_UNIX debug server compatible with tools/port_memscan.py --socket <path>.
class DebugSocketServer {
public:
    static constexpr u32 kShadowBase = 0x00470000u;
    static constexpr u32 kShadowSize = 0x001E0000u; // covers through 0x00650000

    explicit DebugSocketServer(std::filesystem::path socket_path);
    ~DebugSocketServer();

    DebugSocketServer(const DebugSocketServer&) = delete;
    DebugSocketServer& operator=(const DebugSocketServer&) = delete;

    // Enable ptrace attachment from tools/gdb on Yama-restricted Linux hosts.
    static void allow_ptrace_attach();

    bool listen();
    // Accept and serve exactly one client session until QUIT or disconnect.
    bool serve_one(const EngineContext& ctx);
    void poll(const EngineContext& ctx);
    void close();

private:
    void sync_shadow(const EngineContext& ctx);
    void write_shadow_val(u32 va, const void* src, std::size_t len);

    std::filesystem::path socket_path_;
    std::string reply(const std::string& line, const EngineContext& ctx);
    int listen_fd_ = -1, client_ = -1;
    std::string incoming_, outgoing_;
    size_t sent_ = 0;
    bool quitting_ = false;
    std::vector<u8> shadow_;
};

} // namespace rd::headless

#endif // RD_BACKEND_HEADLESS_HPP
