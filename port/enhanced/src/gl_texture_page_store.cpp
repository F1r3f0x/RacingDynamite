#include <rd/enhanced/gl_texture_page_store.hpp>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace rd::enhanced {
namespace {

constexpr std::size_t kMaxGpuCacheBytes = 256ull * 1024ull * 1024ull;

u64 hash_palette_and_page(const hal::Palette256& pal, std::span<const u8> retail_page) noexcept {
    u64 h = 14695981039346656037ull;
    const auto* p = reinterpret_cast<const u8*>(pal.data());
    for (std::size_t i = 0; i < 768u; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    for (u8 b : retail_page) {
        h ^= b;
        h *= 1099511628211ull;
    }
    return h;
}

void scale_rgba_nearest(const std::vector<u8>& src, int sw, int sh, std::vector<u8>& dst, int dw,
                        int dh, int dx0, int dy0, int dw_rect, int dh_rect) {
    (void)dh;
    if (sw <= 0 || sh <= 0 || dw_rect <= 0 || dh_rect <= 0) return;
    for (int y = 0; y < dh_rect; ++y) {
        const int sy = std::min(sh - 1, (y * sh) / dh_rect);
        const u8* srow = src.data() + static_cast<std::size_t>(sy) * sw * 4u;
        u8* drow = dst.data() + (static_cast<std::size_t>(dy0 + y) * dw + dx0) * 4u;
        if (sw == dw_rect) {
            std::memcpy(drow, srow, static_cast<std::size_t>(dw_rect) * 4u);
        } else {
            for (int x = 0; x < dw_rect; ++x) {
                const int sx = std::min(sw - 1, (x * sw) / dw_rect);
                const u8* sp = srow + static_cast<std::size_t>(sx) * 4u;
                u8* dp = drow + static_cast<std::size_t>(x) * 4u;
                dp[0] = sp[0];
                dp[1] = sp[1];
                dp[2] = sp[2];
                dp[3] = sp[3];
            }
        }
    }
}

constexpr std::array<std::string_view, 7> kTrackNames = {
    "canada", "usa", "carib", "brazil", "austria", "iceland", "japan",
};

constexpr std::array<std::string_view, 6> kGeneralNames = {
    "divspr", "light", "smoke", "darksmok", "boom", "exsmoke",
};

struct MenuBgBank {
    std::string_view name;
    int pages;
};

constexpr std::array<MenuBgBank, 8> kMenuBgBanks = {{
    {"canada", 16},
    {"cars", 7},
    {"divspr", 1},
    {"light", 1},
    {"smoke", 1},
    {"darksmok", 1},
    {"boom", 1},
    {"exsmoke", 1},
}};

} // namespace

void fit_weather_env_transform(const hal::Palette256& clear_pal, const hal::Palette256& live_pal,
                               std::array<f32, 3>& out_scale,
                               std::array<f32, 3>& out_bias) noexcept {
    if (std::memcmp(clear_pal.data(), live_pal.data(), sizeof(hal::Palette256)) == 0) {
        out_scale = {1.0f, 1.0f, 1.0f};
        out_bias = {0.0f, 0.0f, 0.0f};
        return;
    }
    const auto* c_raw = reinterpret_cast<const u8*>(clear_pal.data());
    const auto* l_raw = reinterpret_cast<const u8*>(live_pal.data());
    for (int ch = 0; ch < 3; ++ch) {
        f64 xm = 0.0, ym = 0.0;
        for (int i = 0; i < 256; ++i) {
            xm += c_raw[i * 3 + ch] / 255.0;
            ym += l_raw[i * 3 + ch] / 255.0;
        }
        xm /= 256.0;
        ym /= 256.0;
        f64 num = 0.0, den = 0.0;
        for (int i = 0; i < 256; ++i) {
            const f64 x = c_raw[i * 3 + ch] / 255.0 - xm;
            const f64 y = l_raw[i * 3 + ch] / 255.0 - ym;
            num += x * y;
            den += x * x;
        }
        const f64 s = (den > 1e-9) ? std::clamp(num / den, 0.0, 2.0) : 1.0;
        const f64 b = std::clamp(ym - s * xm, -1.0, 1.0);
        out_scale[ch] = static_cast<f32>(s);
        out_bias[ch] = static_cast<f32>(b);
    }
}

GlTexturePageStore::~GlTexturePageStore() {
    shutdown();
}

void GlTexturePageStore::init(const GlApi& api) noexcept {
    shutdown();
    gl_ = &api;
}

void GlTexturePageStore::clear() noexcept {
    if (gl_) {
        for (const auto& [id, entry] : gpu_cache_) {
            if (entry.tex) gl_->DeleteTextures(1, &entry.tex);
        }
    }
    gpu_cache_.clear();
    gpu_cache_bytes_ = 0;
    use_clock_ = 0;
    last_race_track_idx_ = -1;
    overrides_.clear();
}

void GlTexturePageStore::shutdown() noexcept {
    clear();
    gl_ = nullptr;
}

void GlTexturePageStore::swap(GlTexturePageStore& other) noexcept {
    std::swap(gl_, other.gl_);
    overrides_.swap(other.overrides_);
    gpu_cache_.swap(other.gpu_cache_);
    std::swap(gpu_cache_bytes_, other.gpu_cache_bytes_);
    std::swap(use_clock_, other.use_clock_);
    std::swap(last_race_track_idx_, other.last_race_track_idx_);
}

void GlTexturePageStore::evict_other_track_pages(std::string_view keep_prefix) const noexcept {
    for (auto it = gpu_cache_.begin(); it != gpu_cache_.end();) {
        if (it->first.starts_with("tex.track.") && !it->first.starts_with(keep_prefix)) {
            if (gl_ && it->second.tex) gl_->DeleteTextures(1, &it->second.tex);
            gpu_cache_bytes_ =
                (gpu_cache_bytes_ >= it->second.byte_size) ? (gpu_cache_bytes_ - it->second.byte_size) : 0;
            it = gpu_cache_.erase(it);
        } else {
            ++it;
        }
    }
}

void GlTexturePageStore::evict_to_budget(std::size_t needed_bytes, u64 pass_tick) const noexcept {
    while (gpu_cache_bytes_ + needed_bytes > kMaxGpuCacheBytes) {
        auto victim = gpu_cache_.end();
        for (auto it = gpu_cache_.begin(); it != gpu_cache_.end(); ++it) {
            if (it->second.tex == 0 || it->second.last_used >= pass_tick) continue;
            if (victim == gpu_cache_.end() || it->second.last_used < victim->second.last_used) {
                victim = it;
            }
        }
        if (victim == gpu_cache_.end()) break;
        if (gl_ && victim->second.tex) gl_->DeleteTextures(1, &victim->second.tex);
        gpu_cache_bytes_ = (gpu_cache_bytes_ >= victim->second.byte_size)
                               ? (gpu_cache_bytes_ - victim->second.byte_size)
                               : 0;
        gpu_cache_.erase(victim);
    }
}

bool GlTexturePageStore::stage_from_registry(const rd::assets::AssetRegistry& registry,
                                             std::vector<std::string>& /*diagnostics*/) {
    if (!gl_) return false;
    clear();
    for (const auto& spec : rd::assets::texture_pages()) {
        if (const auto* ov = registry.find_texture(spec.id)) {
            overrides_.emplace(std::string(spec.id), *ov);
        }
    }
    return true;
}

rd::ui::HdPageBinding GlTexturePageStore::resolve_page_gpu(
    std::string_view id, std::span<const u8> retail_page,
    const hal::Palette256& base_palette, u64 pass_tick,
    bool use_tfx, std::span<const u8> unpatched_page) const {
    if (!gl_) return {};
    const auto ov_it = overrides_.find(id);
    if (ov_it == overrides_.end()) return {};
    const auto& ov = ov_it->second;

    const bool has_tfx_file = use_tfx && ov.tfx_width > 0 && ov.tfx_height > 0;
    const bool has_tfx_cell_diff =
        use_tfx && !has_tfx_file && ov.base_width > 0 && retail_page.size() >= 65536u &&
        unpatched_page.size() >= 65536u &&
        std::memcmp(retail_page.data(), unpatched_page.data(), 65536u) != 0;

    std::string cache_key(id);
    if (has_tfx_file) {
        cache_key += "#tfx";
    } else if (has_tfx_cell_diff) {
        cache_key += "#tfx_mix";
    }

    const bool needs_retail_pal = (ov.base_width <= 0 || ov.base_height <= 0) || has_tfx_cell_diff;
    const u64 content_hash =
        needs_retail_pal ? hash_palette_and_page(base_palette, retail_page) : 0ull;

    const auto cache_it = gpu_cache_.find(cache_key);
    if (cache_it != gpu_cache_.end()) {
        cache_it->second.last_used = pass_tick;
        if (cache_it->second.failed) return {};
        if (!needs_retail_pal || cache_it->second.content_hash == content_hash) {
            return {cache_it->second.tex, cache_it->second.has_alpha};
        }
        if (cache_it->second.tex) gl_->DeleteTextures(1, &cache_it->second.tex);
        gpu_cache_bytes_ = (gpu_cache_bytes_ >= cache_it->second.byte_size)
                               ? (gpu_cache_bytes_ - cache_it->second.byte_size)
                               : 0;
        gpu_cache_.erase(cache_it);
    }

    GLint max_tex = 2048;
    gl_->GetIntegerv(GL_MAX_TEXTURE_SIZE, &max_tex);
    const int dim_cap = std::clamp<int>(max_tex, 256, 4096);

    int scale = 1;
    if (has_tfx_file) {
        scale = std::max({scale, (ov.tfx_width + 255) / 256, (ov.tfx_height + 255) / 256});
    } else if (ov.base_width > 0 && ov.base_height > 0) {
        scale = std::max({scale, (ov.base_width + 255) / 256, (ov.base_height + 255) / 256});
    }
    for (const auto& p : ov.patches) {
        if (p.w > 0 && p.h > 0) {
            scale = std::max({scale, (p.width + p.w - 1) / p.w, (p.height + p.h - 1) / p.h});
        }
    }
    const int target_dim = std::clamp(256 * scale, 256, dim_cap);
    std::vector<u8> page_rgba(static_cast<std::size_t>(target_dim) * target_dim * 4u, 255u);

    std::string err;
    if (has_tfx_file) {
        rd::assets::RgbaImage base_img;
        if (!rd::assets::decode_texture_image(ov.tfx_pack_root, ov.tfx_relative_path, base_img,
                                              &err)) {
            SDL_Log("HD 3Dfx texture decode failed for %s: %s", std::string(id).c_str(), err.c_str());
            gpu_cache_.emplace(std::move(cache_key),
                               CachedGpuPage{0, false, content_hash, true, 0, pass_tick});
            return {};
        }
        scale_rgba_nearest(base_img.pixels, base_img.width, base_img.height, page_rgba, target_dim,
                           target_dim, 0, 0, target_dim, target_dim);
    } else if (ov.base_width > 0 && ov.base_height > 0) {
        rd::assets::RgbaImage base_img;
        if (!rd::assets::decode_texture_image(ov.base_pack_root, ov.base_relative_path, base_img,
                                              &err)) {
            SDL_Log("HD texture decode failed for %s: %s", std::string(id).c_str(), err.c_str());
            gpu_cache_.emplace(std::move(cache_key),
                               CachedGpuPage{0, false, content_hash, true, 0, pass_tick});
            return {};
        }
        scale_rgba_nearest(base_img.pixels, base_img.width, base_img.height, page_rgba, target_dim,
                           target_dim, 0, 0, target_dim, target_dim);
        if (has_tfx_cell_diff) {
            std::vector<u8> cell_rgba(64u * 64u * 4u, 255u);
            for (int cy = 0; cy < 4; ++cy) {
                for (int cx = 0; cx < 4; ++cx) {
                    bool differs = false;
                    bool cell_has_zero = false;
                    for (int ry = 0; ry < 64; ++ry) {
                        const std::size_t off = static_cast<std::size_t>(cy * 64 + ry) * 256u +
                                                static_cast<std::size_t>(cx * 64);
                        if (std::memcmp(retail_page.data() + off, unpatched_page.data() + off, 64u) != 0) {
                            differs = true;
                        }
                        for (int rx = 0; rx < 64; ++rx) {
                            if (retail_page[off + static_cast<std::size_t>(rx)] == 0u) {
                                cell_has_zero = true;
                            }
                        }
                    }
                    if (!differs) continue;
                    for (int ry = 0; ry < 64; ++ry) {
                        const std::size_t off = static_cast<std::size_t>(cy * 64 + ry) * 256u +
                                                static_cast<std::size_t>(cx * 64);
                        for (int rx = 0; rx < 64; ++rx) {
                            const u8 idx = retail_page[off + static_cast<std::size_t>(rx)];
                            const auto& col = base_palette[idx];
                            const std::size_t di = static_cast<std::size_t>(ry * 64 + rx) * 4u;
                            cell_rgba[di + 0] = col.r;
                            cell_rgba[di + 1] = col.g;
                            cell_rgba[di + 2] = col.b;
                            cell_rgba[di + 3] = (cell_has_zero && idx == 0u) ? 0u : 255u;
                        }
                    }
                    const int dx0 = (cx * 64 * target_dim) / 256;
                    const int dy0 = (cy * 64 * target_dim) / 256;
                    const int dx1 = ((cx + 1) * 64 * target_dim) / 256;
                    const int dy1 = ((cy + 1) * 64 * target_dim) / 256;
                    scale_rgba_nearest(cell_rgba, 64, 64, page_rgba, target_dim, target_dim, dx0,
                                       dy0, std::max(1, dx1 - dx0), std::max(1, dy1 - dy0));
                }
            }
        }
    } else {
        // Patch-only override: nearest-upscale the retail 256x256 indexed page using base_palette.
        std::vector<u8> retail_rgba(65536u * 4u, 255u);
        for (std::size_t i = 0; i < 65536u; ++i) {
            const u8 idx = (i < retail_page.size()) ? retail_page[i] : 0u;
            const auto& col = base_palette[idx];
            retail_rgba[i * 4 + 0] = col.r;
            retail_rgba[i * 4 + 1] = col.g;
            retail_rgba[i * 4 + 2] = col.b;
            retail_rgba[i * 4 + 3] = 255u;
        }
        scale_rgba_nearest(retail_rgba, 256, 256, page_rgba, target_dim, target_dim, 0, 0,
                           target_dim, target_dim);
    }

    for (const auto& p : ov.patches) {
        rd::assets::RgbaImage patch_img;
        if (!rd::assets::decode_texture_image(p.pack_root, p.relative_path, patch_img, &err)) {
            SDL_Log("HD texture patch decode failed for %s: %s", std::string(id).c_str(),
                    err.c_str());
            continue;
        }
        const int dx0 = (p.x * target_dim) / 256;
        const int dy0 = (p.y * target_dim) / 256;
        const int dx1 = ((p.x + p.w) * target_dim) / 256;
        const int dy1 = ((p.y + p.h) * target_dim) / 256;
        scale_rgba_nearest(patch_img.pixels, patch_img.width, patch_img.height, page_rgba,
                           target_dim, target_dim, dx0, dy0, std::max(1, dx1 - dx0),
                           std::max(1, dy1 - dy0));
    }

    bool has_alpha = false;
    for (std::size_t i = 3; i < page_rgba.size(); i += 4) {
        if (page_rgba[i] < 255u) {
            has_alpha = true;
            break;
        }
    }

    const std::size_t est_gpu_bytes =
        page_rgba.size() + (ov.mipmaps ? (page_rgba.size() / 3u) : 0u);
    evict_to_budget(est_gpu_bytes, pass_tick);

    while (gl_->GetError() != GL_NO_ERROR) {}
    gl_->PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl_->ActiveTexture(GL_TEXTURE0);
    GLuint tex = 0;
    gl_->GenTextures(1, &tex);
    gl_->BindTexture(GL_TEXTURE_2D, tex);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    if (ov.mipmaps) {
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                           ov.linear_filter ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    } else {
        gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                           ov.linear_filter ? GL_LINEAR : GL_NEAREST);
    }
    gl_->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                       ov.linear_filter ? GL_LINEAR : GL_NEAREST);
    if (ov.mipmaps && ov.anisotropy > 1 && gl_->max_anisotropy > 1.0f && gl_->TexParameterf) {
        const float aniso =
            std::clamp(static_cast<float>(ov.anisotropy), 1.0f, gl_->max_anisotropy);
        gl_->TexParameterf(GL_TEXTURE_2D, 0x84FEu /* GL_TEXTURE_MAX_ANISOTROPY_EXT */, aniso);
    }
    gl_->TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, target_dim, target_dim, 0, GL_RGBA,
                    GL_UNSIGNED_BYTE, page_rgba.data());
    if (ov.mipmaps) {
        gl_->GenerateMipmap(GL_TEXTURE_2D);
    }
    gl_->BindTexture(GL_TEXTURE_2D, 0);
    if (const GLenum gl_err = gl_->GetError(); gl_err != GL_NO_ERROR) {
        SDL_Log("HD texture upload failed for %s (GL error %u)", std::string(id).c_str(), gl_err);
        gl_->DeleteTextures(1, &tex);
        gpu_cache_.emplace(std::move(cache_key),
                           CachedGpuPage{0, false, content_hash, true, 0, pass_tick});
        return {};
    }

    gpu_cache_.emplace(std::move(cache_key),
                       CachedGpuPage{tex, has_alpha, content_hash, false, est_gpu_bytes, pass_tick});
    gpu_cache_bytes_ += est_gpu_bytes;
    return {tex, has_alpha};
}

bool GlTexturePageStore::build_race_bindings(const EngineContext& ctx,
                                             const rd::ui::GlIndexedPipeline& pipeline,
                                             std::vector<rd::ui::HdPageBinding>& out_bindings,
                                             std::array<f32, 3>& out_env_scale,
                                             std::array<f32, 3>& out_env_bias) const {
    return build_race_bindings(ctx, ctx.lisa.textures, pipeline, out_bindings, out_env_scale,
                               out_env_bias);
}

bool GlTexturePageStore::build_race_bindings(const EngineContext& ctx,
                                             const gfx::LisaTextures& active_textures,
                                             const rd::ui::GlIndexedPipeline& pipeline,
                                             std::vector<rd::ui::HdPageBinding>& out_bindings,
                                             std::array<f32, 3>& out_env_scale,
                                             std::array<f32, 3>& out_env_bias,
                                             bool use_tfx) const {
    out_bindings.clear();
    out_env_scale = {1.0f, 1.0f, 1.0f};
    out_env_bias = {0.0f, 0.0f, 0.0f};
    if (!gl_ || overrides_.empty()) return false;

    const u64 pass_tick = ++use_clock_;
    const i32 trk = ctx.world.track.index;
    if (trk != last_race_track_idx_) {
        if (trk >= 0 && trk < static_cast<i32>(kTrackNames.size())) {
            const std::string keep = "tex.track." + std::string(kTrackNames[trk]) + ".page.";
            evict_other_track_pages(keep);
        } else {
            evict_other_track_pages("tex.track.__none__.");
        }
        last_race_track_idx_ = trk;
    }

    const auto& sheets = active_textures.sheets;
    i32 total_layers = 0;
    for (std::size_t s = 0; s < sheets.size(); ++s) {
        const auto span = sheets[s].mip_level(0);
        if (!span.empty()) {
            const i32 base = pipeline.sheet_base_byte(static_cast<i32>(s)) >> 16;
            const i32 count = static_cast<i32>((span.size() + 65535u) / 65536u);
            total_layers = std::max(total_layers, base + count);
        }
    }
    if (total_layers <= 0) return false;
    out_bindings.assign(static_cast<std::size_t>(total_layers), {});

    const auto& clear_pal = ctx.world.scene.weather.clear_palette;
    const auto& base_sheets = ctx.lisa.textures.sheets;
    bool any_hd = false;
    auto bind_sheet = [&](std::size_t slot, auto make_id) {
        if (slot >= sheets.size() || !pipeline.has_sheet(static_cast<i32>(slot))) return;
        const auto span = sheets[slot].mip_level(0);
        const auto unpatched_full =
            (slot < base_sheets.size()) ? base_sheets[slot].mip_level(0) : std::span<const u8>{};
        const i32 base = pipeline.sheet_base_byte(static_cast<i32>(slot)) >> 16;
        const i32 count = static_cast<i32>((span.size() + 65535u) / 65536u);
        for (i32 p = 0; p < count; ++p) {
            const std::size_t layer = static_cast<std::size_t>(base + p);
            if (layer >= out_bindings.size()) break;
            const std::string id = make_id(p);
            const std::size_t off = static_cast<std::size_t>(p) * 65536u;
            const auto page_span = (off < span.size())
                                       ? span.subspan(off, std::min<std::size_t>(65536u, span.size() - off))
                                       : std::span<const u8>{};
            const auto unpatched_span =
                (off < unpatched_full.size())
                    ? unpatched_full.subspan(off, std::min<std::size_t>(65536u, unpatched_full.size() - off))
                    : std::span<const u8>{};
            const auto b = resolve_page_gpu(id, page_span, clear_pal, pass_tick, use_tfx, unpatched_span);
            if (b.tex != 0) {
                out_bindings[layer] = b;
                any_hd = true;
            }
        }
    };

    if (trk >= 0 && trk < static_cast<i32>(kTrackNames.size())) {
        const std::string prefix = "tex.track." + std::string(kTrackNames[trk]) + ".page.";
        bind_sheet(0, [&](i32 p) { return prefix + std::to_string(p); });
    }
    bind_sheet(1, [](i32 p) { return "tex.cars.page." + std::to_string(p); });
    for (std::size_t g = 0; g < kGeneralNames.size(); ++g) {
        const std::string id = "tex.general." + std::string(kGeneralNames[g]);
        bind_sheet(2u + g, [&](i32) { return id; });
    }

    if (any_hd) {
        fit_weather_env_transform(clear_pal, ctx.primary_surface.palette, out_env_scale,
                                  out_env_bias);
    } else {
        out_bindings.clear();
    }
    return any_hd;
}

bool GlTexturePageStore::build_menucar_bindings(const gfx::LisaTextures& textures,
                                                const hal::Palette256& palette,
                                                const rd::ui::GlIndexedPipeline& pipeline,
                                                std::vector<rd::ui::HdPageBinding>& out_bindings) const {
    out_bindings.clear();
    if (!gl_ || overrides_.empty() || textures.sheets.empty() || !pipeline.has_sheet(0)) {
        return false;
    }
    const auto span = textures.sheets[0].mip_level(0);
    if (span.empty()) return false;
    const i32 base = pipeline.sheet_base_byte(0) >> 16;
    const i32 count = static_cast<i32>((span.size() + 65535u) / 65536u);
    out_bindings.assign(static_cast<std::size_t>(base + count), {});
    const u64 pass_tick = ++use_clock_;
    bool any_hd = false;
    for (i32 p = 0; p < count; ++p) {
        const std::size_t off = static_cast<std::size_t>(p) * 65536u;
        const auto page_span = (off < span.size())
                                   ? span.subspan(off, std::min<std::size_t>(65536u, span.size() - off))
                                   : std::span<const u8>{};
        const auto b =
            resolve_page_gpu("tex.menucar.page." + std::to_string(p), page_span, palette, pass_tick);
        if (b.tex != 0) {
            out_bindings[static_cast<std::size_t>(base + p)] = b;
            any_hd = true;
        }
    }
    if (!any_hd) out_bindings.clear();
    return any_hd;
}

bool GlTexturePageStore::build_menu_bg_bindings(const gfx::LisaTextures& textures,
                                                const hal::Palette256& palette,
                                                const rd::ui::GlIndexedPipeline& pipeline,
                                                std::vector<rd::ui::HdPageBinding>& out_bindings) const {
    return build_menu_bg_bindings(textures, textures, palette, pipeline, out_bindings);
}

bool GlTexturePageStore::build_menu_bg_bindings(const gfx::LisaTextures& textures,
                                                const gfx::LisaTextures& unpatched_textures,
                                                const hal::Palette256& palette,
                                                const rd::ui::GlIndexedPipeline& pipeline,
                                                std::vector<rd::ui::HdPageBinding>& out_bindings) const {
    out_bindings.clear();
    if (!gl_ || overrides_.empty() || textures.sheets.empty()) return false;
    i32 total_layers = 0;
    for (std::size_t s = 0; s < textures.sheets.size(); ++s) {
        const auto span = textures.sheets[s].mip_level(0);
        if (!span.empty()) {
            const i32 base = pipeline.sheet_base_byte(static_cast<i32>(s)) >> 16;
            const i32 count = static_cast<i32>((span.size() + 65535u) / 65536u);
            total_layers = std::max(total_layers, base + count);
        }
    }
    if (total_layers <= 0) return false;
    out_bindings.assign(static_cast<std::size_t>(total_layers), {});

    const bool use_tfx = (&textures != &unpatched_textures);
    const u64 pass_tick = ++use_clock_;
    bool any_hd = false;
    std::size_t slot = 0;
    for (const auto& bank : kMenuBgBanks) {
        const std::string prefix = "tex.menu_bg." + std::string(bank.name) + ".page.";
        for (int p = 0; p < bank.pages && slot < textures.sheets.size(); ++p, ++slot) {
            if (!pipeline.has_sheet(static_cast<i32>(slot))) continue;
            const i32 layer = pipeline.sheet_base_byte(static_cast<i32>(slot)) >> 16;
            if (layer < 0 || static_cast<std::size_t>(layer) >= out_bindings.size()) continue;
            const auto span = textures.sheets[slot].mip_level(0);
            const auto unpatched_span = (slot < unpatched_textures.sheets.size())
                                            ? unpatched_textures.sheets[slot].mip_level(0)
                                            : std::span<const u8>{};
            const auto b = resolve_page_gpu(prefix + std::to_string(p), span, palette, pass_tick,
                                            use_tfx, unpatched_span);
            if (b.tex != 0) {
                out_bindings[static_cast<std::size_t>(layer)] = b;
                any_hd = true;
            }
        }
    }
    if (!any_hd) out_bindings.clear();
    return any_hd;
}

} // namespace rd::enhanced
