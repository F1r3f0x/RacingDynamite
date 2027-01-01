#ifndef RD_ENHANCED_GL_TEXTURE_PAGE_STORE_HPP
#define RD_ENHANCED_GL_TEXTURE_PAGE_STORE_HPP

#include <rd/assets/asset_registry.hpp>
#include <rd/core/context.hpp>
#include <rd/core/gfx/lisa/lisa_textures.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/enhanced/gl_api.hpp>
#include <rd/ui/gl_indexed_pipeline.hpp>

#include <array>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rd::enhanced {

// Fits per-channel affine palette transform live_rgb ~= scale * clear_rgb + bias.
// Returns identity {1,1,1} / {0,0,0} when clear_pal == live_pal.
void fit_weather_env_transform(const hal::Palette256& clear_pal, const hal::Palette256& live_pal,
                               std::array<f32, 3>& out_scale,
                               std::array<f32, 3>& out_bias) noexcept;

class GlTexturePageStore {
  public:
    GlTexturePageStore() = default;
    ~GlTexturePageStore();

    GlTexturePageStore(const GlTexturePageStore&) = delete;
    GlTexturePageStore& operator=(const GlTexturePageStore&) = delete;

    void init(const GlApi& api) noexcept;
    void clear() noexcept;
    void shutdown() noexcept;
    void swap(GlTexturePageStore& other) noexcept;

    bool stage_from_registry(const rd::assets::AssetRegistry& registry,
                             std::vector<std::string>& diagnostics);

    bool empty() const noexcept { return overrides_.empty(); }
    std::size_t active_page_count() const noexcept { return overrides_.size(); }
    std::size_t cached_gpu_page_count() const noexcept { return gpu_cache_.size(); }
    std::size_t cached_gpu_bytes() const noexcept { return gpu_cache_bytes_; }
    bool has_cached_gpu_page(std::string_view id) const noexcept {
        return gpu_cache_.find(id) != gpu_cache_.end();
    }

    // Build per-layer HdPageBinding vector aligned with pipeline.sync_sheets(...) layers.
    // Returns true if at least one layer in the scene has an active HD texture override.
    bool build_race_bindings(const EngineContext& ctx, const gfx::LisaTextures& active_textures,
                             const rd::ui::GlIndexedPipeline& pipeline,
                             std::vector<rd::ui::HdPageBinding>& out_bindings,
                             std::array<f32, 3>& out_env_scale,
                             std::array<f32, 3>& out_env_bias,
                             bool use_tfx = false) const;
    bool build_race_bindings(const EngineContext& ctx, const rd::ui::GlIndexedPipeline& pipeline,
                             std::vector<rd::ui::HdPageBinding>& out_bindings,
                             std::array<f32, 3>& out_env_scale,
                             std::array<f32, 3>& out_env_bias) const;

    bool build_menucar_bindings(const gfx::LisaTextures& textures, const hal::Palette256& palette,
                                const rd::ui::GlIndexedPipeline& pipeline,
                                std::vector<rd::ui::HdPageBinding>& out_bindings) const;

    bool build_menu_bg_bindings(const gfx::LisaTextures& active_textures,
                                const gfx::LisaTextures& unpatched_textures,
                                const hal::Palette256& palette,
                                const rd::ui::GlIndexedPipeline& pipeline,
                                std::vector<rd::ui::HdPageBinding>& out_bindings) const;
    bool build_menu_bg_bindings(const gfx::LisaTextures& textures, const hal::Palette256& palette,
                                const rd::ui::GlIndexedPipeline& pipeline,
                                std::vector<rd::ui::HdPageBinding>& out_bindings) const;

  private:
    struct CachedGpuPage {
        GLuint tex = 0;
        bool has_alpha = false;
        u64 content_hash = 0;
        bool failed = false;
        std::size_t byte_size = 0;
        u64 last_used = 0;
    };

    const GlApi* gl_ = nullptr;
    std::map<std::string, rd::assets::TexturePageOverride, std::less<>> overrides_;
    mutable std::map<std::string, CachedGpuPage, std::less<>> gpu_cache_;
    mutable std::size_t gpu_cache_bytes_ = 0;
    mutable u64 use_clock_ = 0;
    mutable int last_race_track_idx_ = -1;

    void evict_other_track_pages(std::string_view keep_prefix) const noexcept;
    void evict_to_budget(std::size_t needed_bytes, u64 pass_tick) const noexcept;
    rd::ui::HdPageBinding resolve_page_gpu(std::string_view id, std::span<const u8> retail_page,
                                           const hal::Palette256& base_palette, u64 pass_tick,
                                           bool use_tfx = false,
                                           std::span<const u8> unpatched_page = {}) const;
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_GL_TEXTURE_PAGE_STORE_HPP
