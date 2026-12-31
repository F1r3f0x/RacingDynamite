#ifndef RD_MOD_TOOLS_PROP_PREVIEW_CACHE_HPP
#define RD_MOD_TOOLS_PROP_PREVIEW_CACHE_HPP

#include <rd/core/context.hpp>
#include <rd/core/formats/track_formats.hpp>
#include <rd/core/hal/video.hpp>
#include <rd/core/types.hpp>
#include <rd/mod_tools/editable_track.hpp>
#include <rd/ui/gl_api.hpp>

#include <span>
#include <string>
#include <vector>

namespace rd::mod_tools {

enum class PropCategory : u8 {
    obstacle = 0,     // 150..199 knockable props
    scenery = 1,      // 200 static scenery
    anim_surface = 2, // 250 animated UV surfaces
    hazard = 3,       // 300..349 moving/trigger hazards
    emitter = 4,      // 350..359 particle/flare emitters
    sound = 5,        // 400..499 3D ambient sound emitters
};

struct PropPaletteItem {
    i32 representative_plc_index = -1;
    i32 submesh_index = -1;
    i32 archetype_id = 200;
    PropCategory category = PropCategory::scenery;
    std::string short_label;
    std::string detail_label;
    i32 instance_count = 1;
    i32 max_local_y = 0; // bottom offset: pos_y = cursor_y + max_local_y rests base on cursor
    i32 dim_x = 0;
    i32 dim_y = 0;
    i32 dim_z = 0;
    std::size_t poly_count = 0;
    GLuint texture = 0;
};

PropCategory archetype_category(i32 tag) noexcept;
std::string archetype_label(i32 tag);

// Pure CPU 3D textured thumbnail rasterizer (80x80 RGBA8 by default).
void render_submesh_thumbnail_rgba(const formats::MshSubmesh& sub,
                                   std::span<const u8> tex_sheet0,
                                   const hal::Palette256& pal,
                                   i32 archetype_id,
                                   int size,
                                   std::vector<u8>& out_rgba);

class PropPreviewCache {
  public:
    PropPreviewCache() = default;
    ~PropPreviewCache();

    PropPreviewCache(const PropPreviewCache&) = delete;
    PropPreviewCache& operator=(const PropPreviewCache&) = delete;

    void init(const rd::ui::GlApi& gl);
    void shutdown();
    void rebuild(const EditableTrackDocument& theme_doc, const EngineContext& ctx);

    const std::vector<PropPaletteItem>& items() const noexcept { return items_; }

  private:
    void clear_textures();

    const rd::ui::GlApi* gl_ = nullptr;
    std::vector<PropPaletteItem> items_;
};

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_PROP_PREVIEW_CACHE_HPP
