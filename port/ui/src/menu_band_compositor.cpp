#include <rd/ui/menu_band_compositor.hpp>

#include <rd/core/gfx/menu_panel.hpp>

#include <algorithm>

namespace rd::ui {

bool MenuBandCompositor::init(GlIndexedPipeline& pipeline) {
    if (!pipeline.gl()) return false;
    if (initialized_) shutdown(pipeline);
    pipeline.init_overlay_slot(band_slot_);
    pipeline.init_overlay_slot(logo_slot_);
    for (auto& s : corner_slots_) pipeline.init_overlay_slot(s);
    logo_uploaded_ = false;
    corners_uploaded_ = false;
    initialized_ = true;
    return true;
}

void MenuBandCompositor::shutdown(GlIndexedPipeline& pipeline) {
    if (!initialized_) return;
    logo_texture_ = 0;
    pipeline.delete_overlay_slot(band_slot_);
    pipeline.delete_overlay_slot(logo_slot_);
    for (auto& s : corner_slots_) pipeline.delete_overlay_slot(s);
    logo_uploaded_ = false;
    corners_uploaded_ = false;
    initialized_ = false;
}

void MenuBandCompositor::invalidate_asset_cache() noexcept {
    logo_uploaded_ = false;
    corners_uploaded_ = false;
}

bool MenuBandCompositor::composite_bands(GlIndexedPipeline& pipeline, const MenuAssetBundle& assets,
                                         const PixelRect& dst_rect, i32 logical_w, i32 logical_h,
                                         std::span<const MenuBandRow> rows, i32 lut_row) {
    if (!initialized_ || !assets.loaded() || rows.empty() || logical_w <= 0 || logical_w > 4096 ||
        logical_h <= 0 || dst_rect.w <= 0 || dst_rect.h <= 0) {
        return false;
    }

    const std::size_t buf_size =
        static_cast<std::size_t>(logical_w) * static_cast<std::size_t>(logical_h);
    scratch_.assign(buf_size, 0u);

    std::vector<gfx::MenuPanel> panels;
    panels.reserve(rows.size());
    for (const auto& r : rows) {
        panels.push_back(gfx::MenuPanel{r.x, r.cell, r.width, r.offset, r.alternate ? 1 : 0});
    }

    if (!gfx::draw_menu_panels(scratch_, logical_w, assets.panel_tiles(), panels)) {
        return false;
    }
    pipeline.draw_overlay_buffer(dst_rect, band_slot_, scratch_, logical_w, logical_h, lut_row);
    return true;
}

void MenuBandCompositor::composite_logo(GlIndexedPipeline& pipeline, const MenuAssetBundle& assets,
                                        const PixelRect& dst_rect, i32 lut_row) {
    if (logo_texture_ && pipeline.prepare_rgba_layers()) {
        pipeline.defer_rgba_layer(logo_texture_, dst_rect);
        return;
    }
    if (!initialized_ || !assets.loaded() || assets.logo().empty() || dst_rect.w <= 0 ||
        dst_rect.h <= 0) {
        return;
    }
    if (!logo_uploaded_) {
        pipeline.upload_overlay_slot(logo_slot_, assets.logo().pixels, assets.logo().width,
                                     assets.logo().height);
        logo_uploaded_ = true;
    }
    pipeline.draw_overlay_slot(dst_rect, logo_slot_, lut_row);
}

void MenuBandCompositor::composite_corners(GlIndexedPipeline& pipeline,
                                           const MenuAssetBundle& assets, const PixelRect& canvas,
                                           i32 scale, i32 lut_row) {
    if (!initialized_ || !assets.loaded() || canvas.w <= 0 || canvas.h <= 0) return;
    if (!corners_uploaded_) {
        for (std::size_t i = 0; i < 4; ++i) {
            const auto& sp = assets.corners()[i];
            if (!sp.empty()) {
                pipeline.upload_overlay_slot(corner_slots_[i], sp.pixels, sp.width, sp.height);
            }
        }
        corners_uploaded_ = true;
    }
    const i32 s = std::max<i32>(1, scale);
    const i32 sz = 20 * s;
    for (int i = 0; i < 4; ++i) {
        const PixelRect dst = {
            (i & 1) ? (canvas.x + canvas.w - sz) : canvas.x,
            (i & 2) ? (canvas.y + canvas.h - sz) : canvas.y,
            sz,
            sz,
        };
        pipeline.draw_overlay_slot(dst, corner_slots_[static_cast<std::size_t>(i)], lut_row);
    }
}

} // namespace rd::ui
