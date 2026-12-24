#include <rd/core/foundation/vfs_file.hpp>
#include <rd/core/gfx/font_system.hpp>
#include <vector>

namespace rd::gfx {

namespace {
RdFontRuntime runtime(FontSystem& fonts, SpriteAtlas* atlas = nullptr) {
    return {fonts.fonts.data(), &fonts.initialized, &fonts.file_error_line, atlas,
            [](void* target, i32 width, i32 height, i32 stride, const u8* pixels) {
                SpriteDesc desc{};
                desc.width = width;
                desc.height = height;
                desc.stride = stride;
                desc.pixels = pixels;
                return static_cast<SpriteAtlas*>(target)->handle_op(&desc, 0);
            },
            [](void* target, u32 id) {
                if (id) static_cast<SpriteAtlas*>(target)->handle_op(nullptr, id);
            }};
}
} // namespace

i32 FontSystem::init() noexcept {
    auto rt = runtime(*this);
    return rd_font_init(&rt);
}

i32 FontSystem::shutdown(SpriteAtlas& atlas) {
    auto rt = runtime(*this, &atlas);
    return rd_font_shutdown(&rt);
}

i32 FontSystem::unload(SpriteAtlas& atlas, i32 font_id) {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) return 0;
    // Released slots retain their old IDs. Never free them after atlas reuse.
    if (!fonts[font_id].in_use) return 1;
    auto rt = runtime(*this, &atlas);
    return rd_font_unload(&rt, font_id);
}

i32 FontSystem::parse(SpriteAtlas& atlas, std::span<const u8> data) {
    auto rt = runtime(*this, &atlas);
    return rd_font_parse(&rt, data.data(), data.size());
}

i32 FontSystem::load(hal::IFileSystem& vfs, SpriteAtlas& atlas, std::string_view filename) {
    FileService fs(&vfs);
    std::vector<u8> bytes;
    auto rt = runtime(*this, &atlas);
    if (!fs.load_to_memory(filename, bytes)) return rd_font_load(&rt, nullptr, 0);
    if (bytes.empty()) return rd_font_parse(&rt, nullptr, 0);
    return rd_font_load(&rt, bytes.data(), bytes.size());
}

i32 FontSystem::get_text_width(std::string_view text, i32 font_id) noexcept {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) {
        file_error_line = 1040;
        return 0;
    }
    int err = file_error_line;
    const i32 width = rd_font_width(fonts.data(), font_id, text.data(), text.size(), &err);
    file_error_line = err;
    return width;
}

i32 FontSystem::draw_text(const SpriteAtlas& atlas, Renderer2D& renderer,
                          std::string_view text, i32 font_id, i32 x, i32 y) noexcept {
    if (font_id < 0 || static_cast<std::size_t>(font_id) >= kMaxFonts) return 1040;
    struct Target {
        const SpriteAtlas& atlas;
        Renderer2D& renderer;
    } target{atlas, renderer};
    return rd_font_draw(fonts.data(), font_id, text.data(), text.size(), x, y, &target,
                        [](void* ptr, u32 handle, i32 gx, i32 gy) {
                            auto& t = *static_cast<Target*>(ptr);
                            t.renderer.draw_sprite(t.atlas, handle, {gx, gy}, nullptr);
                        });
}

} // namespace rd::gfx
