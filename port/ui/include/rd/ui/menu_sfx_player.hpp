#ifndef RD_UI_MENU_SFX_PLAYER_HPP
#define RD_UI_MENU_SFX_PLAYER_HPP

#include <SDL3/SDL.h>

#include <rd/core/audio/sample_banks.hpp>
#include <rd/core/hal/vfs.hpp>
#include <rd/ui/ignition_menu.hpp>

#include <vector>

namespace rd::ui {

// Optional retail menu SFX player (BALTAZAR/DATA/SOUND bank 0: slot 0=confirm, 1=move, 2=error).
// Gracefully silent when audio hardware or retail assets are unavailable.
class MenuSfxPlayer {
  public:
    MenuSfxPlayer() = default;
    ~MenuSfxPlayer();

    MenuSfxPlayer(const MenuSfxPlayer&) = delete;
    MenuSfxPlayer& operator=(const MenuSfxPlayer&) = delete;

    bool load(hal::IFileSystem& files);
    void play(MenuSoundEvent ev);
    void shutdown();

    bool loaded() const noexcept { return loaded_; }

  private:
    bool ensure_stream();

    audio::SampleBanks banks_;
    SDL_AudioStream* stream_ = nullptr;
    bool loaded_ = false;
    bool audio_failed_ = false;
    std::vector<i16> pcm_scratch_;
};

} // namespace rd::ui

#endif // RD_UI_MENU_SFX_PLAYER_HPP
