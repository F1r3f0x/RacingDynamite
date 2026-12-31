#ifndef RD_ASSETS_INTRO_CLIP_SOURCE_HPP
#define RD_ASSETS_INTRO_CLIP_SOURCE_HPP

#include <rd/assets/asset_registry.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace rd::assets {

struct IntroFrameCoord {
    int clip_index = -1;
    int clip_frame = -1;
};

struct IntroFadeState {
    bool draw_movie = false;
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float mix_t = 0.0f;
};

// Maps EngineContext::intro.frame (1-based decoded count across all 6 clips)
// to a zero-based (clip_index, clip_frame) coordinate. Returns {-1, -1} for <= 0 or > 522.
IntroFrameCoord map_intro_frame(int decoded_frame_count) noexcept;

// Evaluates the active rd_menu_fade() window for an RGBA intro frame.
IntroFadeState evaluate_intro_fade(double elapsed, int decoded_frame_count) noexcept;

// Codec-agnostic seam for HD intro clip replacements (Phase 5 PNG sequence default).
class IIntroClipSource {
  public:
    virtual ~IIntroClipSource() = default;
    virtual bool has_clip(int clip_index) const noexcept = 0;
    virtual const RgbaImage* get_frame(int clip_index, int clip_frame,
                                       std::uint64_t* out_cache_key = nullptr) = 0;
    virtual void clear() = 0;
};

// Reads numbered RGBA8 PNG sequences safely from validated pack directories
// with a bounded 4-slot ring buffer cache.
class PngSequenceIntroSource final : public IIntroClipSource {
  public:
    void configure_from_registry(const AssetRegistry& registry);
    bool has_clip(int clip_index) const noexcept override;
    const RgbaImage* get_frame(int clip_index, int clip_frame,
                               std::uint64_t* out_cache_key = nullptr) override;
    void clear() override;

  private:
    static constexpr std::size_t kClipCount = 6;
    static constexpr std::size_t kRingSize = 4;

    struct CacheSlot {
        int clip_index = -1;
        int clip_frame = -1;
        std::uint64_t generation = 0;
        std::uint64_t cache_key = 0;
        RgbaImage image;
    };

    std::array<std::optional<IntroVideoOverride>, kClipCount> clips_{};
    std::array<CacheSlot, kRingSize> cache_{};
    std::size_t next_slot_ = 0;
    std::uint64_t generation_ = 1;
    std::uint64_t next_cache_key_ = 1;
};

} // namespace rd::assets

#endif // RD_ASSETS_INTRO_CLIP_SOURCE_HPP
