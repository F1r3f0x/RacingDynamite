#include <rd/ui/menu_sfx_player.hpp>

#include <algorithm>
#include <cstring>

namespace rd::ui {

MenuSfxPlayer::~MenuSfxPlayer() {
    shutdown();
}

bool MenuSfxPlayer::load(hal::IFileSystem& files) {
    banks_.clear();
    loaded_ = banks_.load_bank(files, "BALTAZAR/DATA/SOUND", 0);
    return loaded_;
}

bool MenuSfxPlayer::ensure_stream() {
    if (stream_) return true;
    if (audio_failed_) return false;
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
            audio_failed_ = true;
            return false;
        }
    }
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = 1;
    spec.freq = 22050;
    stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
    if (!stream_) {
        audio_failed_ = true;
        return false;
    }
    return true;
}

void MenuSfxPlayer::play(MenuSoundEvent ev) {
    if (!loaded_ || ev == MenuSoundEvent::none) return;
    const int slot = menu_sound_slot(ev);
    if (slot < 0) return;
    const auto sample = banks_.get(0, 0, slot);
    if (!sample || sample->length <= 0 || sample->pcm.empty()) return;
    if (!ensure_stream()) return;

    const std::size_t n = static_cast<std::size_t>(sample->length);
    pcm_scratch_.resize(n);
    if (sample->bits_per_sample == 16 && sample->pcm.size() >= n * 2u) {
        for (std::size_t i = 0; i < n; ++i) {
            i16 s = 0;
            std::memcpy(&s, sample->pcm.data() + i * 2u, 2u);
            pcm_scratch_[i] = static_cast<i16>((static_cast<i32>(s) * 6) / 10);
        }
    } else if (sample->bits_per_sample == 8 && sample->pcm.size() >= n) {
        for (std::size_t i = 0; i < n; ++i) {
            const i8 s = static_cast<i8>(sample->pcm[i]);
            pcm_scratch_[i] = static_cast<i16>((static_cast<i32>(s) * 256 * 6) / 10);
        }
    } else {
        return;
    }

    SDL_ClearAudioStream(stream_);
    SDL_PutAudioStreamData(stream_, pcm_scratch_.data(),
                           static_cast<int>(pcm_scratch_.size() * sizeof(i16)));
    SDL_ResumeAudioStreamDevice(stream_);
}

void MenuSfxPlayer::shutdown() {
    if (stream_) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    banks_.clear();
    pcm_scratch_.clear();
    loaded_ = false;
    audio_failed_ = false;
}

} // namespace rd::ui
