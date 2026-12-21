#ifndef RD_CORE_ENGINE_HPP
#define RD_CORE_ENGINE_HPP

#include <rd/core/context.hpp>
#include <span>

namespace rd {

// Inverted, frame-stepped engine lifecycle replacing WinMain's blocking loop.
class Engine {
public:
    explicit Engine(EngineContext& ctx) noexcept : ctx_(ctx) {}

    bool init();
    bool tick();
    void mix_audio(std::span<i16> interleaved_stereo);
    void shutdown();

    EngineContext& context() noexcept { return ctx_; }
    const EngineContext& context() const noexcept { return ctx_; }

    // Sub-steps exposed for deterministic trace alignment against IGN_WIN.EXE breakpoints.
    bool check_cd_media_present();
    bool init_cd_tracks();

private:
    EngineContext& ctx_;
    bool initialized_ = false;
};

} // namespace rd

#endif // RD_CORE_ENGINE_HPP
