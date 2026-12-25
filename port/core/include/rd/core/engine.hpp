#ifndef RD_CORE_ENGINE_HPP
#define RD_CORE_ENGINE_HPP

#include <rd/core/context.hpp>
#include <rd/core/audio/menu_audio.h>
#include <functional>
#include <span>

namespace rd {

// Inverted, frame-stepped engine lifecycle replacing WinMain's blocking loop.
class Engine {
public:
    explicit Engine(EngineContext& ctx) noexcept : ctx_(ctx) {}

    // Called on entry before each observed routine mutates the context.
    std::function<void(std::string_view, u32)> on_entry;
    // Inspect one completed race scene before HUD drawing and the next view.
    std::function<void(std::size_t)> on_viewport;
    std::function<void(std::span<const u8>)> on_screenshot;
    std::function<void(const formats::GstGhost&)> on_best_trial;
    std::function<void()> on_menu_settings_applied;
    bool init();
    bool tick();
    std::vector<u8> export_trial() const;
    bool import_best(std::size_t track, std::span<const u8> bytes);
    const auto& best_trials() const { return best_trials_; }
    bool start_trial(std::span<const u8> bytes);
    bool start_replay(std::span<const u8> bytes, bool draw);
    void mix_audio(std::span<i16> interleaved_stereo);
    void shutdown();

    EngineContext& context() noexcept { return ctx_; }
    const EngineContext& context() const noexcept { return ctx_; }

    // Sub-steps exposed for deterministic trace alignment against IGN_WIN.EXE breakpoints.
    bool draw_hud(std::size_t index, const gfx::LisaRasterContext& frame);
    bool render_grid(int screen_size);
    bool render_race_frame(bool expand_results = false);
    bool check_cd_media_present();
    bool init_cd_tracks();
    bool seek_cd_track(i32 track);
    bool play_cd_track(i32 track) { return play_cd_range(track, track); }
    bool play_cd_range(i32 first, i32 last);
    bool play_whole_cd();
    void stop_cd();
    bool resume_cd();

private:
    std::array<formats::GstGhost, 7> best_trials_{};
    RdRaceProjection last_race_projection_{};
    int last_saved_track_ = -1;
    double menu_time_ = 0, control_time_ = 0;
    void finish_trial();
    RdMenuIO menu_io_{};
    bool menu_io_failed_ = false;
    static i32 menu_service(void*, RdMenuService, i32, i32);
    bool flip_menu();
    bool present_menu_loading();
    bool draw_menu(double delta);
    bool draw_screen_corners(std::span<const u8> lookup);
    bool prepare_menu_scene();
    void release_menu_scene();
    bool draw_menu_models(double delta);
    void silence_output();
    u32 play_menu_sound(int slot, int volume, int frequency);
    bool update_intro(double delta, double control_delta = 0);
    bool process_pause();
    bool draw_pause();
    bool leave_race(bool restart, bool advance = false);
    bool draw_results(const u8* screen_lookup = nullptr);
    bool load_retry_stage1();
    bool load_race_stage2();
    bool load_race_stage3(bool viewer);
    bool prepare_raster(bool refresh = false);
    bool reset_raster();
    bool refresh_race_display();
    void present_primary_surface();
    bool advance_replay();
    bool set_display_mode(i32 mode);
    bool prepare_menu();
    bool ensure_system_resources();
    bool process_cd_prompt();
    bool load_race_hud(RaceWorldState& world);
    bool prepare_loading(RaceWorldState& world, const std::string& base);
    void draw_loading(RaceWorldState& world, int progress);
    bool start_race(const formats::BtzSettings& settings, bool viewer = false);
    void update_cd_position();
    RdMenuMusic music_{0, -99, -99};
    void update_menu_music(int steps, bool apply);
    void select_race_music();
    void start_race_music(bool probe = false);
    bool wait_for_peers();
    void poll_race_music(u32 delta_ms);
    EngineContext& ctx_;
    bool initialized_ = false;
};

} // namespace rd

#endif // RD_CORE_ENGINE_HPP
