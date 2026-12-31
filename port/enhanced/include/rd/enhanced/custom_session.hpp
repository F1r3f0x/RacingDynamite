#ifndef RD_ENHANCED_CUSTOM_SESSION_HPP
#define RD_ENHANCED_CUSTOM_SESSION_HPP

#include <rd/core/engine.hpp>
#include <rd/core/formats/persistence_formats.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/enhanced/track_overlay_vfs.hpp>

#include <array>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::enhanced {

struct MountedTrackInput {
    std::string pack_id;
    std::string content_id;
    std::string version;
    i32 slot = -1; // 0..6
    // Either overlay_dir is non-empty (disk overlay) OR all 5 compiled buffers are populated.
    std::filesystem::path overlay_dir;
    std::span<const u8> plc_bytes;
    std::span<const u8> msh_bytes;
    std::span<const u8> srf_bytes;
    std::span<const u8> tri_bytes;
    std::span<const u8> pos_bytes;
};

struct MountedCarInput {
    std::string pack_id;
    std::string content_id;
    std::string version;
    i32 slot = -1; // 0..10
    std::span<const u8> plc_bytes;
    std::span<const u8> msh_bytes;
    std::span<const u8> menucar_plc_bytes;
    std::span<const u8> menucar_msh_bytes;
};

struct CustomSessionRequest {
    std::array<const MountedTrackInput*, 7> tracks{};
    std::array<const MountedCarInput*, 11> cars{};
    bool allow_custom = true; // false during LAN multiplayer or CLI retail ghost playback
};

// Assemble merged 11-car CARS.PLC / CARS.MSH (and optional MENUCAR.PLC / MENUCAR.MSH) banks
// from read-only retail_vfs, substituting only non-null slot_overrides while preserving all
// unaffected retail car submeshes and placements verbatim.
bool assemble_custom_car_banks(hal::IFileSystem& retail_vfs,
                               const std::array<const MountedCarInput*, 11>& slot_overrides,
                               std::vector<u8>& out_cars_plc, std::vector<u8>& out_cars_msh,
                               std::vector<u8>& out_menucar_plc, std::vector<u8>& out_menucar_msh,
                               std::string* error = nullptr);

// Coordinates validated slot mounting, car bank assembly, clean Retail <-> Custom Engine
// transitions, and strict progress/best-time/ghost isolation into enhanced_save.json and
// enhanced_ghosts/ without ever modifying IGN_WIN.BTZ or GHOSTS/*.GST.
class CustomSessionManager {
  public:
    bool active() const noexcept { return !session_key_.empty(); }
    const std::string& session_key() const noexcept { return session_key_; }
    const std::string& track_key(i32 slot) const noexcept;
    const std::string& car_key(i32 slot) const noexcept;
    bool has_track_override(i32 slot) const noexcept;
    bool has_car_override(i32 slot) const noexcept;

    // Capture a clean retail baseline BtzSettings snapshot (controls, volumes, language, names)
    // before entering any custom session.
    void set_retail_baseline(const MenuState::SettingsImage& btz_image) noexcept;

    // Apply or transition between Retail and Custom sessions while on the menu (not in_race).
    // retail_load_fn is invoked when returning to Retail to reload IGN_WIN.BTZ and GHOSTS/*.GST.
    bool transition_session(Engine& engine, hal::IFileSystem& retail_vfs,
                            TrackOverlayVfs& overlay_vfs, EnhancedProfileExtension& enh_profile,
                            const CustomSessionRequest& request,
                            const std::function<void(Engine&)>& retail_load_fn,
                            hal::IFileSystem* retail_texture_cache = nullptr,
                            std::string* error = nullptr);

    // Before Time Trial race start, import any saved custom ghost matching (track_key, car_key).
    void prepare_for_race_start(Engine& engine, const formats::BtzSettings& pending_settings,
                                const EnhancedProfileExtension& enh_profile) const;

    // Persist live custom session records & unlocks into enhanced_save.json (never IGN_WIN.BTZ).
    bool save_session_state(const MenuState& menu, EnhancedProfileExtension& enh_profile,
                            i32 last_track = -1, i32 p1_car = -1,
                            std::string* error = nullptr) const;

    // Persist a new custom Time Trial ghost atomically into enhanced_ghosts/ and record metadata
    // in enhanced_save.json (never GHOSTS/*.GST).
    bool save_custom_trial(const formats::GstGhost& best, EnhancedProfileExtension& enh_profile,
                           std::string* error = nullptr) const;

    // Handle in-game Reset Records (callback 4) or Reset Records & Ghosts (callback 5) inside an
    // active custom session without touching IGN_WIN.BTZ or GHOSTS/*.GST.
    bool handle_menu_reset(bool reset_ghosts, const MenuState& menu,
                           EnhancedProfileExtension& enh_profile,
                           std::string* error = nullptr) const;

    static std::string make_ghost_key(std::string_view track_key, i32 track_slot,
                                      std::string_view car_key, i32 car_slot);
    static std::string make_ghost_filename(std::string_view ghost_key, i32 track_slot,
                                           i32 car_slot);

  private:
    void import_session_ghosts(Engine& engine, const EnhancedProfileExtension& enh_profile,
                               i32 preferred_car = -1) const;
    bool load_session_records_and_unlocks(MenuState& menu,
                                          const EnhancedProfileExtension& enh_profile) const;

    std::string session_key_;
    std::array<std::string, 7> track_keys_{};
    std::array<std::string, 11> car_keys_{};
    std::array<bool, 7> track_overridden_{};
    std::array<bool, 11> car_overridden_{};
    bool has_retail_baseline_ = false;
    MenuState::SettingsImage retail_baseline_{};
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_CUSTOM_SESSION_HPP
